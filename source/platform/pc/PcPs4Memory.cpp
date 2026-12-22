#ifdef PC_PS4
// Anonymous mmap from direct memory.
//
// On the PS4 an ordinary anonymous mmap comes out of "flexible memory", about 448 MiB per
// application, which the game outgrows while it loads a world (malloc then throws bad_alloc).
// Most of the console's memory is "direct memory". This file defines mmap and munmap, which the
// C library's malloc calls (and which win over libkernel's at link time), so that anonymous
// private mappings come from direct memory instead; anything else goes to the kernel unchanged.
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

void* KernelMmap(void* address, size_t length, int prot, int flags, int fd, off_t offset)
{
    void* out = 0;
    return sceKernelMmap(address, length, prot, flags, fd, offset, &out) == 0 ? out : MAP_FAILED;
}

void* DirectMmap(void* hint, size_t length, int prot)
{
    const size_t size = (length + kPage - 1) & ~(kPage - 1);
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
    s_mappings[s_mappingCount++] = {static_cast<char*>(out), size, physical};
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
    for (int i = 0; i < s_mappingCount; ++i)
    {
        Mapping& m = s_mappings[i];
        if (begin < m.address || end > m.address + m.size)
            continue;
        const off_t physical = m.physical + (begin - m.address);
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
#endif
