#if !defined(_WIN32) && !defined(PC_SDL)

#include "platform/pc/PcOs.hpp"

#ifdef PC_PS4
// PS4: no window system. The "window" is the TV output, drawn through PS4GL_GNM (vendor/ps4gl),
// an OpenGL ES-style driver on GNM. Functions it lacks come from PcPs4Gl.cpp.
#include "platform/pc/PcDebugOverlay.hpp"
#include <ps4gl.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <orbis/libkernel.h>

void* PcPs4GlShim(const char* name);

namespace
{
bool s_ps4glStarted = false;

void Ps4glLogToStdout(const char* text)
{
    printf("%s\n", text);
}
} // namespace

bool PcOsWindowCreate(int, int, const char*, bool, bool)
{
    if (s_ps4glStarted)
        return true;
    ps4glSetLogCallback(Ps4glLogToStdout);
    s_ps4glStarted = ps4glInit(0) != 0;
    if (!s_ps4glStarted)
        printf("[ps4] gl: ps4glInit failed\n");
    return s_ps4glStarted;
}

bool PcOsWindowPollEvent(PcOsWindowEvent*)
{
    return false;
}

void PcPs4GetStats(PcPs4Stats* stats)
{
    memset(stats, 0, sizeof(*stats));
    ps4glGetFrameStats(&stats->draws, &stats->cpuMs, &stats->waitMs);
    size_t systemFree = 0, used = 0, peak = 0, largestFree = 0, pending = 0, live = 0, created = 0;
    reinterpret_cast<int32_t (*)(size_t*)>(&sceKernelAvailableFlexibleMemorySize)(&systemFree);
    ps4glGetVideoMemory(&used, &peak, &largestFree, &pending);
    ps4glGetBufferCounts(&live, &created);
    stats->systemFreeMb = static_cast<unsigned int>(systemFree >> 20);
    stats->videoUsedMb = static_cast<unsigned int>(used >> 20);
    stats->videoPeakMb = static_cast<unsigned int>(peak >> 20);
    stats->buffers = static_cast<unsigned int>(live);
}

void PcOsWindowSwapBuffers()
{
    if (!s_ps4glStarted)
        return;
    ps4glSwapBuffers();
    // Frame rate in the log every 5 seconds.
    static unsigned s_frames = 0;
    static double s_since = -1.0;
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    const double t = now.tv_sec + now.tv_nsec * 1e-9;
    if (s_since < 0.0)
        s_since = t;
    ++s_frames;
    if (t - s_since >= 5.0)
    {
        // The OpenOrbis header declares this with a size_t argument; the system writes the free
        // size through a pointer.
        size_t freeFlexible = 0;
        reinterpret_cast<int32_t (*)(size_t*)>(&sceKernelAvailableFlexibleMemorySize)(&freeFlexible);
        size_t videoUsed = 0, videoPeak = 0, videoLargestFree = 0, videoPending = 0;
        ps4glGetVideoMemory(&videoUsed, &videoPeak, &videoLargestFree, &videoPending);
        size_t buffersLive = 0, buffersCreated = 0;
        ps4glGetBufferCounts(&buffersLive, &buffersCreated);
        printf("[ps4] gl: %.1f fps, %zu MB system memory free, video memory %zu MB used (peak %zu, largest free block %zu MB, "
               "%zu MB waiting to be freed), %zu buffers (%zu made so far)\n",
               s_frames / (t - s_since), freeFlexible >> 20, videoUsed >> 20, videoPeak >> 20, videoLargestFree >> 20,
               videoPending >> 20, buffersLive, buffersCreated);
        fflush(stdout);
        s_frames = 0;
        s_since = t;
    }
}

void PcOsWindowGetClientSize(int* width, int* height)
{
    *width = s_ps4glStarted ? 1920 : 0;
    *height = s_ps4glStarted ? 1080 : 0;
}

void* PcOsGlGetProcAddress(const char* name)
{
    if (void* shim = PcPs4GlShim(name))
        return shim;
    return ps4glGetProcAddress(name);
}

#else

bool PcOsWindowCreate(int, int, const char*, bool, bool)
{
    return false;
}

bool PcOsWindowPollEvent(PcOsWindowEvent*)
{
    return false;
}

void PcOsWindowSwapBuffers()
{
}

void PcOsWindowGetClientSize(int* width, int* height)
{
    *width = 0;
    *height = 0;
}

void* PcOsGlGetProcAddress(const char*)
{
    return 0;
}

#endif // PC_PS4

void PcOsWindowSetMouseCaptured(bool)
{
}

void PcOsWindowSetFullscreen(bool)
{
}

void PcOsWindowSetCursorHidden(bool)
{
}

void PcOsWindowSetCursorPosition(int x, int y, int* placedX, int* placedY)
{
    *placedX = x;
    *placedY = y;
}

void PcOsWindowSetSwapInterval(int)
{
}

std::wstring PcOsClipboardText()
{
    return std::wstring();
}

std::string PcOsWindowCreateFailure()
{
    return "";
}

void PcOsShowMessage(const char* title, const char* text)
{
    printf("%s: %s\n", title, text);
}

#endif
