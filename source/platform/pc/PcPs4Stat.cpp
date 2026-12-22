// PS4 (OpenOrbis): stat/fstat/lstat that match what the PS4 kernel writes.
//
// OpenOrbis v0.5.4's <sys/stat.h> declares mode_t as 4 bytes, but the PS4 kernel (FreeBSD 9)
// fills in a struct with a 2-byte st_mode. Every field after st_mode lands 8 bytes off, so the
// header's st_size reads the kernel's st_blocks (a 3.4 MB file "is" 6707 bytes). These versions
// ask the kernel through sceKernelStat/sceKernelFstat with its own layout and copy the fields
// into the header's struct stat. Defined in the executable, they take the place of libkernel's
// stat, fstat and lstat for every caller in the game and its libraries.
#ifdef PC_PS4

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include <orbis/libkernel.h>

namespace
{
// struct stat as the PS4 kernel (FreeBSD 9, amd64) lays it out.
struct KernelStat
{
    uint32_t dev;
    uint32_t ino;
    uint16_t mode;
    uint16_t nlink;
    uint32_t uid;
    uint32_t gid;
    uint32_t rdev;
    struct timespec atim;
    struct timespec mtim;
    struct timespec ctim;
    int64_t size;
    int64_t blocks;
    uint32_t blksize;
    uint32_t flags;
    uint32_t gen;
    int32_t lspare;
    struct timespec birthtim;
};
static_assert(offsetof(KernelStat, size) == 72, "PS4 kernel struct stat layout");
static_assert(sizeof(KernelStat) == 120, "PS4 kernel struct stat layout");

// Room for whatever the kernel writes, even if it is the larger header struct.
union KernelStatBuffer
{
    KernelStat kernel;
    struct stat header;
    unsigned char bytes[256];
};

void CopyToHeader(const KernelStat& from, struct stat* to)
{
    memset(to, 0, sizeof(*to));
    to->st_dev = from.dev;
    to->st_ino = from.ino;
    to->st_mode = from.mode;
    to->st_nlink = from.nlink;
    to->st_uid = from.uid;
    to->st_gid = from.gid;
    to->st_rdev = from.rdev;
    to->st_atim = from.atim;
    to->st_mtim = from.mtim;
    to->st_ctim = from.ctim;
    to->st_size = from.size;
    to->st_blocks = from.blocks;
    to->st_blksize = from.blksize;
}

// libkernel's sce* calls return 0x8002xxxx, where xxxx is the errno value.
int Finish(int32_t result, const KernelStatBuffer& buffer, struct stat* out)
{
    if (result < 0)
    {
        errno = (int)((uint32_t)result & 0xFFFF);
        return -1;
    }
    CopyToHeader(buffer.kernel, out);
    return 0;
}
} // namespace

extern "C" int fstat(int fd, struct stat* out)
{
    KernelStatBuffer buffer;
    memset(&buffer, 0, sizeof(buffer));
    const int32_t result = sceKernelFstat(fd, reinterpret_cast<OrbisKernelStat*>(&buffer));
    return Finish(result, buffer, out);
}

extern "C" int stat(const char* path, struct stat* out)
{
    KernelStatBuffer buffer;
    memset(&buffer, 0, sizeof(buffer));
    const int32_t result = sceKernelStat(path, reinterpret_cast<OrbisKernelStat*>(&buffer));
    return Finish(result, buffer, out);
}

// The PS4 sandbox has no symbolic links, so lstat is stat.
extern "C" int lstat(const char* path, struct stat* out)
{
    return stat(path, out);
}

#endif // PC_PS4
