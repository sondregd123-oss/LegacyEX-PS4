// PS4 (OpenOrbis) pieces of the platform layer that the Windows build gets from PcHeap.cpp,
// vendor/dlmalloc.cpp and PcCrashHandler.cpp. Everything else comes from PcOs*Posix.cpp.
#ifdef PC_PS4

#include "platform/pc/PcPs4.hpp"

#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <ios>
#include <locale>
#include <string>

#include <orbis/libkernel.h>

extern "C" int pthread_getname_np(pthread_t thread, char* name, size_t size);

// On-screen notification (the PS4 has no console). Also copied to the log once it is open.
// Seconds since the process started, for timing start-up in the log.
extern "C" double PcPs4Seconds()
{
    return sceKernelGetProcessTime() / 1e6;
}

extern "C" void PcPs4Notify(const char* format, ...)
{
    static OrbisNotificationRequest request;
    memset(&request, 0, sizeof(request));
    va_list args;
    va_start(args, format);
    vsnprintf(request.message, sizeof(request.message), format, args);
    va_end(args);
    request.type = NotificationRequest;
    request.targetId = -1;
    request.useIconImageUri = 1;
    strcpy(request.iconUri, "cxml://psnotification/tex_icon_system");
    sceKernelSendNotificationRequest(0, &request, sizeof(request), 0);
    printf("[ps4] notify: %s (%.2f s)\n", request.message, PcPs4Seconds());
    fflush(stdout);
}

extern "C" void PcPs4Step(const char* format, ...)
{
    char message[256];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    printf("[ps4] step: %s (%.2f s)\n", message, PcPs4Seconds());
    fflush(stdout);
}

int main(int argc, char** argv);

// The PS4 C++ library (libc++ on musl) writes numbers into wide streams with one or two garbage
// characters after them: wostringstream << -1 gives "-1" plus junk. The game builds file names
// that way (region files are "r.<x>.<z>.mcr"), so prebuilt worlds such as the mash-up packs
// could never find their land. This facet formats wide numbers with snprintf instead, and is
// installed in the global locale before any game code makes a stream.
namespace
{
class Ps4WideNumPut : public std::num_put<wchar_t>
{
public:
    explicit Ps4WideNumPut(size_t refs = 0) : std::num_put<wchar_t>(refs) {}

protected:
    typedef std::ostreambuf_iterator<wchar_t> Iter;

    static Iter Emit(Iter out, std::ios_base& stream, wchar_t fill, const char* text)
    {
        const size_t length = strlen(text);
        const std::streamsize width = stream.width();
        stream.width(0);
        size_t padding = width > 0 && static_cast<size_t>(width) > length ? static_cast<size_t>(width) - length : 0;
        const std::ios_base::fmtflags adjust = stream.flags() & std::ios_base::adjustfield;
        size_t start = 0;
        if (padding != 0 && adjust == std::ios_base::internal && length > 0
            && (text[0] == '-' || text[0] == '+'))
        {
            *out++ = static_cast<wchar_t>(text[0]);
            start = 1;
        }
        if (padding != 0 && adjust != std::ios_base::left)
            for (; padding != 0; --padding)
                *out++ = fill;
        for (size_t i = start; i < length; ++i)
            *out++ = static_cast<wchar_t>(static_cast<unsigned char>(text[i]));
        for (; padding != 0; --padding)
            *out++ = fill;
        return out;
    }

    static void IntFormat(std::ios_base& stream, char* format, bool isSigned, const char* lengthModifier)
    {
        const std::ios_base::fmtflags flags = stream.flags();
        char* f = format;
        *f++ = '%';
        if ((flags & std::ios_base::showpos) && isSigned)
            *f++ = '+';
        const std::ios_base::fmtflags base = flags & std::ios_base::basefield;
        if ((flags & std::ios_base::showbase) && base != std::ios_base::dec && base != 0)
            *f++ = '#';
        for (const char* m = lengthModifier; *m != 0; ++m)
            *f++ = *m;
        if (base == std::ios_base::hex)
            *f++ = (flags & std::ios_base::uppercase) ? 'X' : 'x';
        else if (base == std::ios_base::oct)
            *f++ = 'o';
        else
            *f++ = isSigned ? 'd' : 'u';
        *f = 0;
    }

    template <typename T>
    Iter PutInt(Iter out, std::ios_base& stream, wchar_t fill, T value, bool isSigned) const
    {
        char format[16];
        char text[64];
        IntFormat(stream, format, isSigned, "ll");
        const std::ios_base::fmtflags base = stream.flags() & std::ios_base::basefield;
        if (isSigned && base != std::ios_base::hex && base != std::ios_base::oct)
            snprintf(text, sizeof(text), format, static_cast<long long>(value));
        else
            snprintf(text, sizeof(text), format, static_cast<unsigned long long>(value));
        return Emit(out, stream, fill, text);
    }

    template <typename T>
    Iter PutFloat(Iter out, std::ios_base& stream, wchar_t fill, T value) const
    {
        const std::ios_base::fmtflags flags = stream.flags();
        char format[16];
        char* f = format;
        *f++ = '%';
        if (flags & std::ios_base::showpos)
            *f++ = '+';
        if (flags & std::ios_base::showpoint)
            *f++ = '#';
        *f++ = '.';
        *f++ = '*';
        *f++ = 'L';
        const std::ios_base::fmtflags field = flags & std::ios_base::floatfield;
        const bool upper = (flags & std::ios_base::uppercase) != 0;
        if (field == std::ios_base::fixed)
            *f++ = upper ? 'F' : 'f';
        else if (field == std::ios_base::scientific)
            *f++ = upper ? 'E' : 'e';
        else if (field == (std::ios_base::fixed | std::ios_base::scientific))
            *f++ = upper ? 'A' : 'a';
        else
            *f++ = upper ? 'G' : 'g';
        *f = 0;
        std::streamsize precision = stream.precision();
        if (precision < 0)
            precision = 6;
        char text[512];
        snprintf(text, sizeof(text), format, static_cast<int>(precision), static_cast<long double>(value));
        return Emit(out, stream, fill, text);
    }

    Iter do_put(Iter out, std::ios_base& stream, wchar_t fill, bool value) const override
    {
        if ((stream.flags() & std::ios_base::boolalpha) == 0)
            return PutInt(out, stream, fill, value ? 1L : 0L, true);
        return Emit(out, stream, fill, value ? "true" : "false");
    }
    Iter do_put(Iter out, std::ios_base& stream, wchar_t fill, long value) const override
    {
        return PutInt(out, stream, fill, value, true);
    }
    Iter do_put(Iter out, std::ios_base& stream, wchar_t fill, long long value) const override
    {
        return PutInt(out, stream, fill, value, true);
    }
    Iter do_put(Iter out, std::ios_base& stream, wchar_t fill, unsigned long value) const override
    {
        return PutInt(out, stream, fill, value, false);
    }
    Iter do_put(Iter out, std::ios_base& stream, wchar_t fill, unsigned long long value) const override
    {
        return PutInt(out, stream, fill, value, false);
    }
    Iter do_put(Iter out, std::ios_base& stream, wchar_t fill, double value) const override
    {
        return PutFloat(out, stream, fill, value);
    }
    Iter do_put(Iter out, std::ios_base& stream, wchar_t fill, long double value) const override
    {
        return PutFloat(out, stream, fill, value);
    }
    Iter do_put(Iter out, std::ios_base& stream, wchar_t fill, const void* value) const override
    {
        char text[32];
        snprintf(text, sizeof(text), "%p", value);
        return Emit(out, stream, fill, text);
    }
};

struct Ps4WideNumPutInstaller
{
    Ps4WideNumPutInstaller()
    {
        std::locale::global(std::locale(std::locale(), new Ps4WideNumPut()));
    }
};

Ps4WideNumPutInstaller s_ps4WideNumPutInstaller __attribute__((init_priority(101)));
}

namespace
{
std::string s_dataRoot;
bool s_dataRootChecked = false;

bool CanWriteIn(const std::string& folder, int* error)
{
    if (mkdir(folder.c_str(), 0777) != 0 && errno != EEXIST)
    {
        *error = errno;
        return false;
    }
    const std::string probe = folder + "/.write-test";
    FILE* file = fopen(probe.c_str(), "w");
    if (file == 0)
    {
        *error = errno;
        return false;
    }
    fclose(file);
    unlink(probe.c_str());
    return true;
}

// The kernel is FreeBSD, but OpenOrbis' signal.h carries Linux's numbers and flags. These are the
// values and layouts the kernel really uses.
const int kSigIll = 4, kSigAbort = 6, kSigFpe = 8, kSigBus = 10, kSigSegv = 11, kSigSys = 12, kSigPipe = 13;
const int kSaOnStack = 0x1, kSaSigInfo = 0x40;

struct KernelSigaction
{
    void* handler;
    int flags;
    unsigned int mask[4];
};

struct KernelStack
{
    void* base;
    size_t size;
    int flags;
};

int SetSignal(int signal, void* handler, int flags)
{
    KernelSigaction action;
    memset(&action, 0, sizeof(action));
    action.handler = handler;
    action.flags = flags;
    return sigaction(signal, reinterpret_cast<const struct sigaction*>(&action), 0);
}

bool NearMain(uintptr_t address)
{
    const uintptr_t mainAt = reinterpret_cast<uintptr_t>(&main);
    return address > mainAt - 0x4000000 && address < mainAt + 0x4000000;
}

// Written straight to the log's descriptor: the crashed thread may hold stdio's locks.
void CrashLine(const char* format, ...)
{
    char line[256];
    va_list args;
    va_start(args, format);
    int length = vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    if (length > static_cast<int>(sizeof(line)) - 1)
        length = sizeof(line) - 1;
    if (length > 0)
        write(fileno(stdout), line, static_cast<size_t>(length));
}

volatile int s_crashing = 0;

void CrashSignal(int signal, void*, void* context)
{
    if (__atomic_exchange_n(&s_crashing, 1, __ATOMIC_SEQ_CST) != 0)
    {
        // Another thread is already reporting, or the report itself crashed.
        sceKernelUsleep(4000000);
        _exit(128 + signal);
    }
    const uintptr_t mainAt = reinterpret_cast<uintptr_t>(&main);
    CrashLine("\n[ps4] crash: signal %d, main at %p\n", signal, reinterpret_cast<void*>(mainAt));
    if (context != 0)
    {
        // The PS4 keeps 48 more bytes than FreeBSD between the signal mask and the registers.
        const unsigned char* registers = static_cast<const unsigned char*>(context) + 64;
        if (!NearMain(*reinterpret_cast<const uintptr_t*>(registers + 160))
            && NearMain(*reinterpret_cast<const uintptr_t*>(registers - 48 + 160)))
            registers -= 48;
        const uintptr_t rip = *reinterpret_cast<const uintptr_t*>(registers + 160);
        const uintptr_t rsp = *reinterpret_cast<const uintptr_t*>(registers + 184);
        uintptr_t frame = *reinterpret_cast<const uintptr_t*>(registers + 72);
        const uintptr_t address = *reinterpret_cast<const uintptr_t*>(registers + 128);
        CrashLine("[ps4] crash: at %p (main%+lld), address %p, stack %p\n", reinterpret_cast<void*>(rip),
                  static_cast<long long>(rip - mainAt), reinterpret_cast<void*>(address), reinterpret_cast<void*>(rsp));
        // The game is built with frame pointers: follow them to the callers.
        uintptr_t previous = rsp;
        for (int depth = 0; depth < 24; ++depth)
        {
            if ((frame & 7) != 0 || frame < previous || frame - previous > 0x100000)
                break;
            const uintptr_t caller = reinterpret_cast<const uintptr_t*>(frame)[1];
            CrashLine("[ps4] crash: called from %p (main%+lld)\n", reinterpret_cast<void*>(caller),
                      static_cast<long long>(caller - mainAt));
            previous = frame + 8;
            frame = reinterpret_cast<const uintptr_t*>(frame)[0];
        }
    }
    char name[32] = "";
    pthread_getname_np(pthread_self(), name, sizeof(name));
    CrashLine("[ps4] crash: thread %s\n", name);
    fsync(fileno(stdout));
    PcPs4Notify("LegacyEX crashed: signal %d", signal);
    sceKernelUsleep(3000000); // let the notification show before the process dies
    _exit(128 + signal);
}

// Runs with the other static constructors, before main(): if this note never shows,
// the program died while loading or in an earlier constructor.
struct EarlyStart
{
    EarlyStart()
    {
        PcPs4EnableLibcThreading();
        // Sending on a connection the other side has closed raises SIGPIPE, which ends the app.
        PcPs4IgnoreClosedSockets();
        const int signals[] = {kSigSegv, kSigBus, kSigIll, kSigFpe, kSigAbort, kSigSys};
        // LEGACYEX_NO_CRASH_HANDLER=1 leaves crashes to the host: an emulator such as shadPS4 then
        // reports the faulting address itself, and passes a siginfo this handler cannot read.
        // The file /app0/no-crash-handler does the same, for hosts that do not pass the environment.
        const char* noHandler = getenv("LEGACYEX_NO_CRASH_HANDLER");
        struct stat marker;
        const bool skip = (noHandler != 0 && noHandler[0] != '\0' && noHandler[0] != '0') ||
                          stat("/app0/no-crash-handler", &marker) == 0;
        if (!skip)
        {
            for (size_t i = 0; i < sizeof(signals) / sizeof(signals[0]); ++i)
                SetSignal(signals[i], reinterpret_cast<void*>(CrashSignal), kSaSigInfo | kSaOnStack);
            static char s_mainCrashStack[32768];
            PcPs4UseCrashStack(s_mainCrashStack, sizeof(s_mainCrashStack));
        }
        PcPs4Step("1/5: loading");
    }
} s_earlyStart;
}

int PcPs4IgnoreClosedSockets()
{
    return SetSignal(kSigPipe, reinterpret_cast<void*>(1), 0);
}

void PcPs4UseCrashStack(void* base, size_t size)
{
    KernelStack stack;
    memset(&stack, 0, sizeof(stack));
    stack.base = base;
    stack.size = size;
    sigaltstack(reinterpret_cast<const stack_t*>(&stack), 0);
}

static int Overflow(volatile char* above, int depth)
{
    volatile char block[4096];
    block[0] = above[0];
    return Overflow(block, depth + 1) + block[depth & 4095];
}

static void* CrashOnThread(void* kind)
{
    char crashStack[32768];
    PcPs4UseCrashStack(crashStack, sizeof(crashStack));
    printf("[ps4] test: crashing on purpose (%s)\n", static_cast<const char*>(kind));
    fflush(stdout);
    if (strcmp(static_cast<const char*>(kind), "stack") == 0)
    {
        volatile char start = 1;
        return reinterpret_cast<void*>(static_cast<intptr_t>(Overflow(&start, 0)));
    }
    *reinterpret_cast<volatile int*>(static_cast<uintptr_t>(0x18)) = 1;
    return 0;
}

void PcPs4TestCrash(const char* kind)
{
    pthread_t thread;
    pthread_create(&thread, 0, CrashOnThread, const_cast<char*>(kind));
}

// First folder the app can write in. A normal PS4 app is sandboxed and may not reach /data,
// so try the usual homebrew locations and report what happened.
const std::string& PcPs4DataRoot()
{
    if (s_dataRootChecked)
        return s_dataRoot;
    s_dataRootChecked = true;
    static const char* const candidates[] = {"/data/LegacyEX", "/user/data/LegacyEX", "/download0/LegacyEX",
                                             "/temp0/LegacyEX"};
    std::string failures;
    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); ++i)
    {
        int error = 0;
        if (CanWriteIn(candidates[i], &error))
        {
            s_dataRoot = candidates[i];
            return s_dataRoot;
        }
        char line[96];
        snprintf(line, sizeof(line), "%s%s errno %d", failures.empty() ? "" : ", ", candidates[i], error);
        failures += line;
    }
    PcPs4Notify("LegacyEX: no writable folder (%s)", failures.c_str());
    return s_dataRoot;
}

// The Miles audio code keeps some pointers in 32-bit handles, so on Windows its memory comes
// from a heap reserved below 4 GB. Here the same: a 256 MB pool of direct memory mapped below
// 4 GB, with a small first-fit allocator (boundary tags, free list, coalescing) on top.
namespace
{
const size_t kLowPoolSize = 256u << 20;
const size_t kLowHeader = 64; // keeps every block 64-byte aligned (Miles asks for 0x40)
const size_t kLowMinBlock = 2 * kLowHeader;

struct LowBlock
{
    size_t size;     // whole block, header included; 0 marks the end sentinel
    size_t prevSize; // size of the block just before, for coalescing
    LowBlock* nextFree;
    LowBlock* prevFree;
    int free;
};

char* s_lowStart = 0;
char* s_lowEnd = 0;
LowBlock* s_lowFree = 0;
pthread_mutex_t s_lowLock = PTHREAD_MUTEX_INITIALIZER;
size_t s_lowUsed = 0;

LowBlock* NextBlock(LowBlock* b)
{
    return reinterpret_cast<LowBlock*>(reinterpret_cast<char*>(b) + b->size);
}

void Unlink(LowBlock* b)
{
    if (b->prevFree)
        b->prevFree->nextFree = b->nextFree;
    else
        s_lowFree = b->nextFree;
    if (b->nextFree)
        b->nextFree->prevFree = b->prevFree;
    b->free = 0;
}

void Link(LowBlock* b)
{
    b->free = 1;
    b->prevFree = 0;
    b->nextFree = s_lowFree;
    if (s_lowFree)
        s_lowFree->prevFree = b;
    s_lowFree = b;
}

bool CreateLowPool()
{
    off_t physical = 0;
    if (sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), kLowPoolSize, 0x200000, 0, &physical) != 0)
    {
        printf("[ps4] audio: no direct memory for the sound pool\n");
        return false;
    }
    // A mapping address is a hint: the kernel takes the first free range at or above it. Try
    // hints from 256 MB upwards until a range ends below 4 GB.
    for (uintptr_t hint = 0x10000000u; hint + kLowPoolSize <= 0x100000000ull; hint += 0x10000000u)
    {
        void* address = reinterpret_cast<void*>(hint);
        if (sceKernelMapDirectMemory(&address, kLowPoolSize, 3, 0, physical, 0x200000) != 0)
            continue;
        if (reinterpret_cast<uintptr_t>(address) + kLowPoolSize <= 0x100000000ull)
        {
            s_lowStart = static_cast<char*>(address);
            s_lowEnd = s_lowStart + kLowPoolSize;
            LowBlock* first = reinterpret_cast<LowBlock*>(s_lowStart);
            first->size = kLowPoolSize - kLowHeader;
            first->prevSize = 0;
            Link(first);
            LowBlock* sentinel = NextBlock(first);
            sentinel->size = 0;
            sentinel->prevSize = first->size;
            sentinel->free = 0;
            printf("[ps4] audio: 256 MB sound pool at %p (below 4 GB)\n", address);
            fflush(stdout);
            return true;
        }
        sceKernelMunmap(address, kLowPoolSize);
    }
    sceKernelReleaseDirectMemory(physical, kLowPoolSize);
    printf("[ps4] audio: could not map the sound pool below 4 GB\n");
    fflush(stdout);
    return false;
}
}

// True once the pool exists (made on the first call). Without it Miles stays off.
extern "C" bool PcLowHeapReady()
{
    static int state = 0; // 0 untried, 1 ready, 2 failed
    pthread_mutex_lock(&s_lowLock);
    if (state == 0)
        state = CreateLowPool() ? 1 : 2;
    pthread_mutex_unlock(&s_lowLock);
    return state == 1;
}

extern "C" void* PcLowHeapAlloc(size_t size, size_t alignment)
{
    (void)alignment; // every block is 64-byte aligned, which covers what Miles asks for
    if (s_lowStart == 0 && !PcLowHeapReady())
        return 0;
    const size_t need = ((size + kLowHeader - 1) & ~(kLowHeader - 1)) + kLowHeader;
    pthread_mutex_lock(&s_lowLock);
    LowBlock* b = s_lowFree;
    while (b != 0 && b->size < need)
        b = b->nextFree;
    if (b == 0)
    {
        pthread_mutex_unlock(&s_lowLock);
        printf("[ps4] audio: sound pool full (%zu bytes asked, %zu MB in use)\n", size, s_lowUsed >> 20);
        fflush(stdout);
        return 0;
    }
    Unlink(b);
    if (b->size - need >= kLowMinBlock)
    {
        LowBlock* rest = reinterpret_cast<LowBlock*>(reinterpret_cast<char*>(b) + need);
        rest->size = b->size - need;
        rest->prevSize = need;
        NextBlock(rest)->prevSize = rest->size;
        b->size = need;
        Link(rest);
    }
    s_lowUsed += b->size;
    pthread_mutex_unlock(&s_lowLock);
    return reinterpret_cast<char*>(b) + kLowHeader;
}

extern "C" bool PcLowHeapContains(const void* block)
{
    return static_cast<const char*>(block) >= s_lowStart && static_cast<const char*>(block) < s_lowEnd;
}

extern "C" void PcLowHeapFree(void* block)
{
    if (block == 0)
        return;
    if (!PcLowHeapContains(block))
    {
        free(block);
        return;
    }
    pthread_mutex_lock(&s_lowLock);
    LowBlock* b = reinterpret_cast<LowBlock*>(static_cast<char*>(block) - kLowHeader);
    s_lowUsed -= b->size;
    LowBlock* next = NextBlock(b);
    if (next->free)
    {
        Unlink(next);
        b->size += next->size;
    }
    if (b->prevSize != 0)
    {
        LowBlock* prev = reinterpret_cast<LowBlock*>(reinterpret_cast<char*>(b) - b->prevSize);
        if (prev->free)
        {
            Unlink(prev);
            prev->size += b->size;
            b = prev;
        }
    }
    NextBlock(b)->prevSize = b->size;
    Link(b);
    pthread_mutex_unlock(&s_lowLock);
}

#endif
