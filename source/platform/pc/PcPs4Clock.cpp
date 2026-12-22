// PS4 (OpenOrbis): clock_gettime/clock_getres with the clock ids the game's headers use.
//
// OpenOrbis' <time.h> gives the Linux clock ids (CLOCK_MONOTONIC = 1), but clock_gettime comes
// straight from libkernel, which follows FreeBSD (1 is CLOCK_VIRTUAL, CLOCK_MONOTONIC is 4).
// These versions, defined in the executable, translate the id and ask the kernel. They also serve
// libc++'s steady_clock, which was built against the same headers.
#ifdef PC_PS4

#include <errno.h>
#include <stdint.h>
#include <time.h>

// Not taken from <orbis/libkernel.h>, which declares these without parameters.
extern "C" int32_t sceKernelClockGettime(int32_t clockId, struct timespec* time);
extern "C" int32_t sceKernelClockGetres(int32_t clockId, struct timespec* resolution);

namespace
{
int32_t KernelClock(clockid_t clock)
{
    switch (clock)
    {
    case 0: // CLOCK_REALTIME
        return 0;
    case 1: // CLOCK_MONOTONIC
    case 4: // CLOCK_MONOTONIC_RAW
        return 4;
    case 2: // CLOCK_PROCESS_CPUTIME_ID
        return 15;
    case 3: // CLOCK_THREAD_CPUTIME_ID
        return 14;
    case 5: // CLOCK_REALTIME_COARSE -> CLOCK_REALTIME_FAST
        return 10;
    case 6: // CLOCK_MONOTONIC_COARSE -> CLOCK_MONOTONIC_FAST
        return 12;
    case 7: // CLOCK_BOOTTIME -> CLOCK_UPTIME
        return 5;
    default:
        return (int32_t)clock;
    }
}

int Finish(int32_t result)
{
    if (result < 0)
    {
        errno = (int)((uint32_t)result & 0xFFFF); // 0x8002xxxx: xxxx is the errno value
        return -1;
    }
    return 0;
}
} // namespace

extern "C" int clock_gettime(clockid_t clock, struct timespec* time)
{
    return Finish(sceKernelClockGettime(KernelClock(clock), time));
}

extern "C" int clock_getres(clockid_t clock, struct timespec* resolution)
{
    return Finish(sceKernelClockGetres(KernelClock(clock), resolution));
}

#endif // PC_PS4
