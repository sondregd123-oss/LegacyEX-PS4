// PS4 (OpenOrbis): make musl's malloc and stdio safe to use from several threads.
//
// OpenOrbis' libc is musl 1.1.x without musl's own pthread_create: threads come from libkernel.
// musl only turns on its locks once its pthread_create has run (__libc.threads_minus_1 and
// __libc.threaded), so with libkernel threads malloc and stdio never lock, and two threads
// allocating at once corrupt the heap. musl's stdio lock also identifies threads by a field of
// musl's own thread struct, which libkernel threads do not have.
//
// PcPs4EnableLibcThreading(), called before the game starts any thread, switches musl's locks on.
// __wait replaces musl's empty version (its futex call is stripped) so a waiting thread yields
// instead of spinning flat out, and __lockfile/__unlockfile take musl's FILE lock word with thread
// ids numbered here.
#ifdef PC_PS4

#include <sched.h>
#include <stdio.h>
#include <string.h>

#include "platform/pc/PcPs4.hpp"

namespace
{
// Offset of FILE::lock in OpenOrbis' musl (read from its __lockfile).
const size_t kFileLockOffset = 0x8c;
const int kMaybeWaiters = 0x40000000;

volatile int* FileLock(FILE* file)
{
    return reinterpret_cast<volatile int*>(reinterpret_cast<char*>(file) + kFileLockOffset);
}

// musl's stdio lock word holds the owner's thread id. musl reads that id from its own thread
// struct, which libkernel threads lack, so number the threads here instead (1, 2, ...; never
// MAYBE_WAITERS-1, which musl's putc/getc use for an anonymous owner).
volatile int s_nextThreadId = 0;
__thread int t_threadId = 0;

int CurrentThreadId()
{
    if (t_threadId == 0)
        t_threadId = __atomic_add_fetch(&s_nextThreadId, 1, __ATOMIC_RELAXED);
    return t_threadId;
}

void Pause(int spins)
{
    if (spins < 64)
        __builtin_ia32_pause();
    else
        sched_yield();
}
} // namespace

// musl 1.1.x: struct __libc { int can_do_threads; int threaded; int secure;
// volatile int threads_minus_1; ... }. malloc and __lock test threads_minus_1 (__libc+12).
extern "C" struct MuslLibc
{
    int canDoThreads;
    int threaded;
    int secure;
    volatile int threadsMinus1;
} __libc;

extern "C" void __wait(volatile int* address, volatile int*, int value, int)
{
    for (int spins = 0; *address == value; ++spins)
        Pause(spins);
}

// Same contract as musl's: returns 0 when the thread already holds the lock, 1 once it took it.
extern "C" int __lockfile(FILE* file)
{
    volatile int* lock = FileLock(file);
    const int self = CurrentThreadId();
    if ((*lock & ~kMaybeWaiters) == self)
        return 0;
    for (int spins = 0;; ++spins)
    {
        int expected = 0;
        if (__atomic_compare_exchange_n(lock, &expected, self, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
            return 1;
        Pause(spins);
    }
}

extern "C" void __unlockfile(FILE* file)
{
    __atomic_store_n(FileLock(file), 0, __ATOMIC_RELEASE);
}

void PcPs4EnableLibcThreading()
{
    __libc.threaded = 1;      // files opened from now on lock (musl's __fdopen checks this)
    __libc.threadsMinus1 = 1; // malloc and __lock lock
    // The standard streams start with lock = -1 (never lock); 0 means unlocked.
    *FileLock(stdin) = 0;
    *FileLock(stdout) = 0;
    *FileLock(stderr) = 0;
}

#endif // PC_PS4
