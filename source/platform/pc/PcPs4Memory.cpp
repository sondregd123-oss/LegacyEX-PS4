#ifdef PC_PS4
// Anonymous mmap from direct memory.
//
// On the PS4 an ordinary anonymous mmap comes out of "flexible memory", about 448 MiB per
// application, which the game outgrows while it loads a world (malloc then throws bad_alloc).
// Most of the console's memory is "direct memory". This file defines mmap and munmap, which the
// C library's malloc calls (and which win over libkernel's at link time), so that anonymous
// private mappings come from direct memory instead; anything else goes to the kernel unchanged.
#include "platform/pc/PcOs.hpp"

#include <orbis/libkernel.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/types.h>

namespace
{
const size_t kPage = 0x4000; // the PS4's 16 KiB page
const int kMaxMappings = 16384;

struct Mapping
{
    char* address;
    size_t size;
    off_t physical;
    bool writable; // plain read-write memory, which may be kept as a spare
};

Mapping s_mappings[kMaxMappings];
int s_mappingCount = 0;
volatile int s_lock = 0;

void Lock()
{
    while (__sync_lock_test_and_set(&s_lock, 1))
    {
        while (s_lock)
        {
        }
    }
}

void Unlock()
{
    __sync_lock_release(&s_lock);
}

// Building chunk graphics allocates and frees a few big blocks for every chunk, and each time costs
// four system calls. Freed blocks of those sizes wait here to be handed out again.
struct Spare
{
    char* address;
    size_t size;
    off_t physical;
};

const size_t kSpareMinimum = 0x10000;
const size_t kSpareMaximum = 0x400000;
const size_t kSpareTotal = 0x2000000;
const int kMaxSpares = 32;

Spare s_spares[kMaxSpares];
int s_spareCount = 0;
size_t s_spareBytes = 0;

// Both are called with the lock held.
bool KeepSpare(char* address, size_t size, off_t physical)
{
    if (size < kSpareMinimum || size > kSpareMaximum || s_spareCount == kMaxSpares || s_spareBytes + size > kSpareTotal)
        return false;
    s_spares[s_spareCount++] = {address, size, physical};
    s_spareBytes += size;
    return true;
}

bool TakeSpare(size_t size, Spare* out)
{
    for (int i = s_spareCount - 1; i >= 0; --i)
    {
        if (s_spares[i].size != size)
            continue;
        *out = s_spares[i];
        s_spares[i] = s_spares[--s_spareCount];
        s_spareBytes -= size;
        return true;
    }
    return false;
}

void* KernelMmap(void* address, size_t length, int prot, int flags, int fd, off_t offset)
{
    void* out = 0;
    return sceKernelMmap(address, length, prot, flags, fd, offset, &out) == 0 ? out : MAP_FAILED;
}

void* DirectMmap(void* hint, size_t length, int prot)
{
    const size_t size = (length + kPage - 1) & ~(kPage - 1);
    if (prot == (PROT_READ | PROT_WRITE) && size >= kSpareMinimum && size <= kSpareMaximum)
    {
        Spare spare;
        Lock();
        const bool found = s_mappingCount < kMaxMappings && TakeSpare(size, &spare);
        if (found)
            s_mappings[s_mappingCount++] = {spare.address, size, spare.physical, true};
        Unlock();
        if (found)
        {
            memset(spare.address, 0, size);
            return spare.address;
        }
    }
    off_t physical = 0;
    if (sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), size, kPage, 0 /* WB_ONION */,
                                      &physical) != 0)
        return 0;
    void* out = hint;
    if (sceKernelMapDirectMemory(&out, size, prot, 0, physical, kPage) != 0)
    {
        sceKernelReleaseDirectMemory(physical, size);
        return 0;
    }
    Lock();
    if (s_mappingCount == kMaxMappings)
    {
        Unlock();
        sceKernelMunmap(out, size);
        sceKernelReleaseDirectMemory(physical, size);
        return 0;
    }
    s_mappings[s_mappingCount++] = {static_cast<char*>(out), size, physical, prot == (PROT_READ | PROT_WRITE)};
    Unlock();
    memset(out, 0, size); // anonymous mappings start zeroed; reused direct memory need not be
    return out;
}
} // namespace

extern "C" void* mmap(void* address, size_t length, int prot, int flags, int fd, off_t offset)
{
    if ((flags & MAP_ANON) != 0 && (flags & MAP_FIXED) == 0 && (flags & MAP_SHARED) == 0 && length != 0 &&
        (prot & PROT_EXEC) == 0)
    {
        if (void* out = DirectMmap(address, length, prot))
            return out;
    }
    return KernelMmap(address, length, prot, flags, fd, offset);
}

extern "C" int munmap(void* address, size_t length)
{
    char* begin = static_cast<char*>(address);
    char* end = begin + ((length + kPage - 1) & ~(kPage - 1));
    Lock();
    for (int i = s_mappingCount - 1; i >= 0; --i)
    {
        Mapping& m = s_mappings[i];
        if (begin < m.address || end > m.address + m.size)
            continue;
        const off_t physical = m.physical + (begin - m.address);
        if (begin == m.address && end == m.address + m.size && m.writable && KeepSpare(begin, m.size, m.physical))
        {
            s_mappings[i] = s_mappings[--s_mappingCount];
            Unlock();
            return 0;
        }
        if (begin == m.address && end == m.address + m.size)
            s_mappings[i] = s_mappings[--s_mappingCount];
        else if (begin == m.address)
        {
            // Trim the front; a piece cut from the middle or the end stays listed (its memory is
            // still returned, the entry just keeps covering the hole).
            m.physical += end - begin;
            m.size -= end - begin;
            m.address = end;
        }
        Unlock();
        sceKernelMunmap(begin, end - begin);
        sceKernelReleaseDirectMemory(physical, end - begin);
        return 0;
    }
    Unlock();
    return sceKernelMunmap(address, length) == 0 ? 0 : -1;
}

// A reserved range is only addresses; PcOsCommitPages puts memory into it from the front as it grows.
// The save buffers (PcSaveBuffer.cpp) reserve up to 1 GB each, which must not cost real memory.
namespace
{
struct ReservedRange
{
    char* address;
    size_t size;
    size_t committed;
};

const int kMaxReserved = 8;
const size_t kCommitStep = 4u * 1024 * 1024;
const int kMapFixed = 0x10;
ReservedRange s_reserved[kMaxReserved];
int s_reservedCount = 0;
} // namespace

void* PcOsReservePages(size_t size)
{
    void* out = 0;
    if (size % kCommitStep != 0 || sceKernelReserveVirtualRange(&out, size, 0, 0x200000) != 0)
        return 0;
    Lock();
    const bool room = s_reservedCount < kMaxReserved;
    if (room)
        s_reserved[s_reservedCount++] = {static_cast<char*>(out), size, 0};
    Unlock();
    if (!room)
    {
        sceKernelMunmap(out, size);
        return 0;
    }
    return out;
}

bool PcOsCommitPages(void* address, size_t size)
{
    Lock();
    ReservedRange* range = 0;
    for (int i = 0; i < s_reservedCount; ++i)
    {
        if (s_reserved[i].address == address)
            range = &s_reserved[i];
    }
    bool done = range != 0 && size <= range->size;
    while (done && range->committed < size)
    {
        off_t physical = 0;
        void* out = range->address + range->committed;
        void* const wanted = out;
        if (sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), kCommitStep, kPage, 0, &physical) != 0)
        {
            done = false;
            break;
        }
        if (sceKernelMapDirectMemory(&out, kCommitStep, PROT_READ | PROT_WRITE, kMapFixed, physical, kPage) != 0
            || out != wanted)
        {
            sceKernelReleaseDirectMemory(physical, kCommitStep);
            done = false;
            break;
        }
        memset(out, 0, kCommitStep);
        range->committed += kCommitStep;
    }
    Unlock();
    return done;
}
#endif
