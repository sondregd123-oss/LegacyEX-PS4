#include <SDL3/SDL.h>

static const unsigned char ICON_PNG[] = {
#include "WindowIconData.inc"
};

extern "C" SDL_Window* __real_SDL_CreateWindow(const char* title, int width, int height, SDL_WindowFlags flags);

extern "C" SDL_Window* __wrap_SDL_CreateWindow(const char* title, int width, int height, SDL_WindowFlags flags)
{
    SDL_Window* window = __real_SDL_CreateWindow(title, width, height, flags);
#if SDL_VERSION_ATLEAST(3, 4, 0)
    if (window != 0)
    {
        SDL_Surface* icon = SDL_LoadPNG_IO(SDL_IOFromConstMem(ICON_PNG, sizeof(ICON_PNG)), true);
        if (icon != 0)
            SDL_SetWindowIcon(window, icon);
        SDL_DestroySurface(icon);
    }
#endif
    return window;
}
