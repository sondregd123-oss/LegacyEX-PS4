#ifndef PLATFORM_PC_PCPS4_HPP
#define PLATFORM_PC_PCPS4_HPP

#ifdef PC_PS4

#include <string>

// Shows a system notification on the PS4 screen and copies it to the log.
extern "C" void PcPs4Notify(const char* format, ...) __attribute__((format(printf, 1, 2)));
// A start-up step: written to the log only, no popup on the screen.
extern "C" void PcPs4Step(const char* format, ...) __attribute__((format(printf, 1, 2)));

// First of /data, /user/data, /download0 and /temp0 (each + /LegacyEX) the app can write in;
// empty when none is writable (a notification then lists each folder's errno).
const std::string& PcPs4DataRoot();

// Switches on musl's malloc and stdio locks, which stay off with libkernel threads. Call once,
// before any other thread starts (PcPs4.cpp does it in its first static constructor).
void PcPs4EnableLibcThreading();

// Keeps a send on a closed connection from ending the app (SIGPIPE). Returns 0 when it took effect.
int PcPs4IgnoreClosedSockets();

// Gives the calling thread its own stack for crash reports, so running out of stack is logged too.
// The memory must last as long as the thread.
void PcPs4UseCrashStack(void* base, size_t size);

// --test-crash memory|stack: crashes a new thread, to check that crashes reach the log.
void PcPs4TestCrash(const char* kind);

#endif

#endif
