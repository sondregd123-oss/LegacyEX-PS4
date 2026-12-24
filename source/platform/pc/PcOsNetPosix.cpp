#ifndef _WIN32

#include "platform/pc/PcOs.hpp"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <netdb.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#ifdef PC_PS4
#include "platform/pc/PcPs4.hpp"
#endif
#ifdef PC_PS4
#include <signal.h>
#include <stdint.h>
#include <orbis/Net.h>
#include <orbis/NetCtl.h>
#endif

namespace
{
const int LISTEN_BACKLOG = 8;

#ifdef PC_PS4
// Linux's MSG_NOSIGNAL value means something else to the PS4's FreeBSD kernel, so sends use no
// flags there and SIGPIPE is ignored for the whole program instead.
const int SEND_FLAGS = 0;
int s_netPool = -1;
bool s_netReady = false;

// The PS4's network settings give one address and netmask as text.
bool NetCtlAddress(int code, unsigned int* out)
{
    OrbisNetCtlInfo info;
    memset(&info, 0, sizeof(info));
    if (sceNetCtlGetInfo(code, &info) < 0)
        return false;
    in_addr a;
    if (inet_pton(AF_INET, code == ORBIS_NET_CTL_INFO_NETMASK ? info.netmask : info.ip_address, &a) != 1)
        return false;
    *out = ntohl(a.s_addr);
    return *out != 0;
}

// Logs a failed socket call with its error, at most a few hundred times so a retry loop cannot
// fill the log.
#include <errno.h>
void NetLogFail(const char* what, unsigned int addr, unsigned short port)
{
    static int s_logged = 0;
    if (s_logged >= 300)
        return;
    ++s_logged;
    const int e = errno;
    printf("[ps4] net: %s %u.%u.%u.%u:%u failed, errno %d (%s)\n", what, addr >> 24, (addr >> 16) & 0xFF,
           (addr >> 8) & 0xFF, addr & 0xFF, port, e, strerror(e));
    fflush(stdout);
}
#define NET_FAIL(what, addr, port) NetLogFail(what, addr, port)

// Waits for data by peeking with a receive timeout instead of poll(): shadPS4 has no poll at all
// (it always reports "nothing to read"), and this works the same on the console. The timeout is
// put back to "none" afterwards so later reads block as before. 1 = readable (or closed),
// 0 = nothing in time, -1 = error.
void SetReceiveTimeout(int sock, unsigned int ms)
{
    timeval tv;
    tv.tv_sec = static_cast<long>(ms / 1000);
    tv.tv_usec = static_cast<long>(ms % 1000 * 1000);
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
}

bool NoDataYet(int e)
{
    return e == EAGAIN || e == EWOULDBLOCK || e == ETIMEDOUT || e == EINTR;
}

int WaitByPeek(int sock, unsigned int ms)
{
    SetReceiveTimeout(sock, ms == 0 ? 1 : ms);
    char byte;
    ssize_t n = recv(sock, &byte, 1, MSG_PEEK);
    const int e = errno;
    SetReceiveTimeout(sock, 0);
    if (n >= 0)
        return 1;
    return NoDataYet(e) ? 0 : -1;
}
#else
const int SEND_FLAGS = MSG_NOSIGNAL;
#define NET_FAIL(what, addr, port) ((void)0)
#endif

sockaddr_in MakeAddress(unsigned int addr, unsigned short port)
{
    sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = htonl(addr);
    sa.sin_port = htons(port);
    return sa;
}

void EnableOption(int sock, int level, int option)
{
    int on = 1;
    setsockopt(sock, level, option, &on, sizeof(on));
}

// Every new socket: a send after the other side closed must fail, not end the app with SIGPIPE.
void NoSignalOnClosed(int sock)
{
#ifdef PC_PS4
    const int kSoNoSigPipe = 0x0800; // FreeBSD's SO_NOSIGPIPE
    EnableOption(sock, SOL_SOCKET, kSoNoSigPipe);
#else
    (void)sock;
#endif
}
}

bool PcOsNetInitialise()
{
#ifdef PC_PS4
    if (s_netReady)
        return true;
    const int ignored = PcPs4IgnoreClosedSockets();
    printf("[ps4] net: ignoring closed connections %s\n", ignored == 0 ? "ok" : "FAILED");
    int r = sceNetInit();
    if (r < 0)
        printf("[ps4] net: sceNetInit failed (0x%08x)\n", static_cast<unsigned int>(r));
    r = sceNetCtlInit();
    if (r < 0)
        printf("[ps4] net: sceNetCtlInit failed (0x%08x)\n", static_cast<unsigned int>(r));
    s_netPool = sceNetPoolCreate("LegacyEXNet", 64 * 1024, 0);
    if (s_netPool < 0)
        printf("[ps4] net: sceNetPoolCreate failed (0x%08x)\n", static_cast<unsigned int>(s_netPool));
    unsigned int ip = 0;
    char text[16] = "none";
    if (NetCtlAddress(ORBIS_NET_CTL_INFO_IP_ADDRESS, &ip))
        PcOsFormatIPv4(ip, text, sizeof(text));
    printf("[ps4] net: ready, console address %s\n", text);
    fflush(stdout);
    s_netReady = true;
#endif
    return true;
}

size_t PcOsListIPv4Broadcasts(unsigned int* out, size_t cap)
{
#ifdef PC_PS4
    unsigned int ip = 0, mask = 0;
    if (cap == 0 || !NetCtlAddress(ORBIS_NET_CTL_INFO_IP_ADDRESS, &ip)
        || !NetCtlAddress(ORBIS_NET_CTL_INFO_NETMASK, &mask))
        return 0;
    out[0] = ip | ~mask;
    return 1;
#endif
    ifaddrs* ifs = 0;
    if (getifaddrs(&ifs) != 0)
        return 0;
    size_t n = 0;
    for (ifaddrs* e = ifs; e != 0 && n < cap; e = e->ifa_next)
    {
        if (e->ifa_addr == 0 || e->ifa_netmask == 0 || e->ifa_addr->sa_family != AF_INET
            || (e->ifa_flags & IFF_UP) == 0 || (e->ifa_flags & IFF_LOOPBACK) != 0
            || (e->ifa_flags & IFF_BROADCAST) == 0)
            continue;
        unsigned int addr = ntohl(reinterpret_cast<sockaddr_in*>(e->ifa_addr)->sin_addr.s_addr);
        unsigned int mask = ntohl(reinterpret_cast<sockaddr_in*>(e->ifa_netmask)->sin_addr.s_addr);
        out[n++] = addr | ~mask;
    }
    freeifaddrs(ifs);
    return n;
}

size_t PcOsListIPv4Addresses(unsigned int* out, size_t cap)
{
#ifdef PC_PS4
    if (cap == 0 || !NetCtlAddress(ORBIS_NET_CTL_INFO_IP_ADDRESS, out))
        return 0;
    return 1;
#endif
    ifaddrs* ifs = 0;
    if (getifaddrs(&ifs) != 0)
        return 0;
    size_t n = 0;
    for (ifaddrs* e = ifs; e != 0 && n < cap; e = e->ifa_next)
    {
        if (e->ifa_addr == 0 || e->ifa_addr->sa_family != AF_INET || (e->ifa_flags & IFF_UP) == 0
            || (e->ifa_flags & IFF_LOOPBACK) != 0)
            continue;
        out[n++] = ntohl(reinterpret_cast<sockaddr_in*>(e->ifa_addr)->sin_addr.s_addr);
    }
    freeifaddrs(ifs);
    return n;
}

bool PcOsParseIPv4(const char* s, unsigned int* out)
{
    in_addr a;
    if (inet_pton(AF_INET, s, &a) != 1)
        return false;
    *out = ntohl(a.s_addr);
    return true;
}

bool PcOsResolveIPv4(const char* host, unsigned int* out)
{
    if (PcOsParseIPv4(host, out))
        return true;
#ifdef PC_PS4
    // The C library's resolver reads Linux files the PS4 does not have; the system resolver uses
    // the console's own DNS settings.
    PcOsNetInitialise();
    if (s_netPool < 0)
        return false;
    OrbisNetId rid = sceNetResolverCreate("LegacyEXDns", s_netPool, 0);
    if (rid < 0)
    {
        printf("[ps4] net: resolver create failed (0x%08x)\n", static_cast<unsigned int>(rid));
        fflush(stdout);
        return false;
    }
    OrbisNetInAddr addr;
    memset(&addr, 0, sizeof(addr));
    int r = sceNetResolverStartNtoa(rid, host, &addr, 0, 0, 0);
    sceNetResolverDestroy(rid);
    unsigned int raw = 0;
    memcpy(&raw, &addr, sizeof(raw));
    if (r < 0 || raw == 0)
    {
        printf("[ps4] net: could not look up %s (0x%08x)\n", host, static_cast<unsigned int>(r));
        fflush(stdout);
        return false;
    }
    *out = ntohl(raw);
    return true;
#endif
    addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* res = 0;
    if (getaddrinfo(host, 0, &hints, &res) != 0 || res == 0)
        return false;
    *out = ntohl(reinterpret_cast<sockaddr_in*>(res->ai_addr)->sin_addr.s_addr);
    freeaddrinfo(res);
    return true;
}

void PcOsFormatIPv4(unsigned int addr, char* buf, size_t len)
{
    snprintf(buf, len, "%u.%u.%u.%u", addr >> 24, (addr >> 16) & 0xFF, (addr >> 8) & 0xFF,
             addr & 0xFF);
}

PcOsSocket PcOsTcpListen(unsigned short port)
{
    int s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s < 0)
        return kPcOsInvalidSocket;
    EnableOption(s, SOL_SOCKET, SO_REUSEADDR);
    sockaddr_in sa = MakeAddress(INADDR_ANY, port);
    if (bind(s, reinterpret_cast<sockaddr*>(&sa), sizeof(sa)) != 0
        || listen(s, LISTEN_BACKLOG) != 0)
    {
        NET_FAIL("tcp listen on", 0, port);
        close(s);
        return kPcOsInvalidSocket;
    }
    return s;
}

PcOsSocket PcOsTcpAccept(PcOsSocket listener, unsigned int* addr)
{
    sockaddr_in peer;
    socklen_t len = sizeof(peer);
    int s = accept(static_cast<int>(listener), reinterpret_cast<sockaddr*>(&peer), &len);
    if (s < 0)
        return kPcOsInvalidSocket;
    EnableOption(s, IPPROTO_TCP, TCP_NODELAY);
    NoSignalOnClosed(s);
    if (addr != 0)
        *addr = ntohl(peer.sin_addr.s_addr);
    return s;
}

PcOsSocket PcOsTcpConnect(unsigned int addr, unsigned short port)
{
#ifdef PC_PS4
    PcOsNetInitialise();
#endif
    int s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s < 0)
    {
        NET_FAIL("tcp socket for", addr, port);
        return kPcOsInvalidSocket;
    }
    NoSignalOnClosed(s);
    sockaddr_in sa = MakeAddress(addr, port);
    if (connect(s, reinterpret_cast<sockaddr*>(&sa), sizeof(sa)) != 0)
    {
        NET_FAIL("tcp connect to", addr, port);
        close(s);
        return kPcOsInvalidSocket;
    }
#ifdef PC_PS4
    printf("[ps4] net: connected to %u.%u.%u.%u:%u\n", addr >> 24, (addr >> 16) & 0xFF, (addr >> 8) & 0xFF,
           addr & 0xFF, port);
    fflush(stdout);
#endif
    EnableOption(s, IPPROTO_TCP, TCP_NODELAY);
    return s;
}

bool PcOsSocketSendAll(PcOsSocket sock, const void* data, size_t len)
{
    const char* p = static_cast<const char*>(data);
    while (len > 0)
    {
        ssize_t n = send(static_cast<int>(sock), p, len, SEND_FLAGS);
        if (n <= 0)
        {
            NET_FAIL("send on socket", static_cast<unsigned int>(sock), 0);
            return false;
        }
        p += n;
        len -= static_cast<size_t>(n);
    }
    return true;
}

int PcOsSocketReceive(PcOsSocket sock, void* buf, size_t len)
{
    ssize_t n = recv(static_cast<int>(sock), buf, len, 0);
    return n < 0 ? -1 : static_cast<int>(n);
}

int PcOsSocketPeek(PcOsSocket sock, void* buf, size_t len)
{
    ssize_t n = recv(static_cast<int>(sock), buf, len, MSG_PEEK);
    return n < 0 ? -1 : static_cast<int>(n);
}

int PcOsSocketWaitReadable(PcOsSocket sock, unsigned int ms)
{
#ifdef PC_PS4
    return WaitByPeek(static_cast<int>(sock), ms);
#endif
    pollfd pfd;
    pfd.fd = static_cast<int>(sock);
    pfd.events = POLLIN;
    pfd.revents = 0;
    int n = poll(&pfd, 1, static_cast<int>(ms));
    if (n < 0)
        NET_FAIL("poll on socket", static_cast<unsigned int>(sock), 0);
    return n < 0 ? -1 : n;
}

void PcOsSocketSetSendTimeout(PcOsSocket sock, unsigned int ms)
{
    timeval tv;
    tv.tv_sec = static_cast<long>(ms / 1000);
    tv.tv_usec = static_cast<long>(ms % 1000 * 1000);
    setsockopt(static_cast<int>(sock), SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
}

void PcOsSocketShutdown(PcOsSocket sock)
{
    shutdown(static_cast<int>(sock), SHUT_RDWR);
}

void PcOsSocketClose(PcOsSocket sock)
{
    close(static_cast<int>(sock));
}

PcOsSocket PcOsUdpOpen(unsigned short port)
{
    int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s < 0)
        return kPcOsInvalidSocket;
    EnableOption(s, SOL_SOCKET, SO_REUSEADDR);
    EnableOption(s, SOL_SOCKET, SO_BROADCAST);
    sockaddr_in sa = MakeAddress(INADDR_ANY, port);
    if (bind(s, reinterpret_cast<sockaddr*>(&sa), sizeof(sa)) != 0)
    {
        close(s);
        return kPcOsInvalidSocket;
    }
    return s;
}

bool PcOsUdpSendTo(PcOsSocket sock, unsigned int addr, unsigned short port, const void* data, size_t len)
{
    sockaddr_in sa = MakeAddress(addr, port);
    return sendto(static_cast<int>(sock), data, len, 0, reinterpret_cast<sockaddr*>(&sa), sizeof(sa))
           == static_cast<ssize_t>(len);
}

int PcOsUdpReceiveFrom(PcOsSocket sock, void* buf, size_t len, unsigned int* addr,
                       unsigned int ms)
{
#ifdef PC_PS4
    if (WaitByPeek(static_cast<int>(sock), ms) <= 0)
        return -1;
#else
    pollfd fds;
    fds.fd = static_cast<int>(sock);
    fds.events = POLLIN;
    fds.revents = 0;
    if (poll(&fds, 1, static_cast<int>(ms)) <= 0)
        return -1;
#endif
    sockaddr_in peer;
    socklen_t salen = sizeof(peer);
    ssize_t n = recvfrom(static_cast<int>(sock), buf, len, 0, reinterpret_cast<sockaddr*>(&peer),
                                &salen);
    if (n < 0)
        return -1;
    if (addr != 0)
        *addr = ntohl(peer.sin_addr.s_addr);
    return static_cast<int>(n);
}

#endif

#if defined(PC_PS4) && defined(PS4_NET_SELFTEST)
#include <pthread.h>
namespace
{
void* NetSelfTest(void*)
{
    sleep(5);
    PcOsNetInitialise();
    unsigned int ip = 0;
    bool ok = PcOsResolveIPv4("mclegacy.space", &ip);
    char text[16] = "-";
    if (ok)
        PcOsFormatIPv4(ip, text, sizeof(text));
    printf("[ps4] net selftest: resolve %s -> %s\n", ok ? "ok" : "FAILED", text);
    fflush(stdout);
    if (ok)
    {
        PcOsSocket s = PcOsTcpConnect(ip, 25565);
        printf("[ps4] net selftest: tcp connect %s\n", s != kPcOsInvalidSocket ? "ok" : "FAILED");
        fflush(stdout);
        if (s != kPcOsInvalidSocket)
            PcOsSocketClose(s);
    }
    unsigned int b[4];
    size_t n = PcOsListIPv4Broadcasts(b, 4);
    if (n > 0)
        PcOsFormatIPv4(b[0], text, sizeof(text));
    printf("[ps4] net selftest: %u broadcast address(es) %s\n", static_cast<unsigned int>(n), n > 0 ? text : "");
    PcOsSocket u = PcOsUdpOpen(0);
    printf("[ps4] net selftest: udp open %s\n", u != kPcOsInvalidSocket ? "ok" : "FAILED");
    fflush(stdout);
    return 0;
}
struct StartSelfTest
{
    StartSelfTest()
    {
        pthread_t t;
        pthread_create(&t, 0, NetSelfTest, 0);
    }
} s_startSelfTest;
}
#endif
