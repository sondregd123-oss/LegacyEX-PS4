#if !defined(_WIN32) && defined(PC_SDL)

#include "platform/pc/PcOs.hpp"
#include "platform/pc/PcOsSdl.hpp"

#include <SDL3/SDL.h>

#include <deque>
#include <pthread.h>

namespace
{
const int WHEEL_STEP = 120;
const int GL_VERSIONS[6][2] = {{4, 6}, {4, 5}, {4, 3}, {4, 1}, {4, 0}, {3, 3}};

struct KeyPair
{
    unsigned int sdl;
    int code;
};

const KeyPair KEYS[] = {
    {SDLK_BACKSPACE, 0x08},    {SDLK_TAB, 0x09},          {SDLK_RETURN, 0x0D},      {SDLK_KP_ENTER, 0x0D},
    {SDLK_LSHIFT, 0x10},       {SDLK_RSHIFT, 0x10},       {SDLK_LCTRL, 0x11},       {SDLK_RCTRL, 0x11},
    {SDLK_LALT, 0x12},         {SDLK_RALT, 0x12},         {SDLK_PAUSE, 0x13},       {SDLK_CAPSLOCK, 0x14},
    {SDLK_ESCAPE, 0x1B},       {SDLK_SPACE, 0x20},        {SDLK_PAGEUP, 0x21},      {SDLK_PAGEDOWN, 0x22},
    {SDLK_END, 0x23},          {SDLK_HOME, 0x24},         {SDLK_LEFT, 0x25},        {SDLK_UP, 0x26},
    {SDLK_RIGHT, 0x27},        {SDLK_DOWN, 0x28},         {SDLK_PRINTSCREEN, 0x2C}, {SDLK_INSERT, 0x2D},
    {SDLK_DELETE, 0x2E},       {SDLK_LGUI, 0x5B},         {SDLK_RGUI, 0x5C},        {SDLK_APPLICATION, 0x5D},
    {SDLK_KP_MULTIPLY, 0x6A},  {SDLK_KP_PLUS, 0x6B},      {SDLK_KP_MINUS, 0x6D},    {SDLK_KP_PERIOD, 0x6E},
    {SDLK_KP_DIVIDE, 0x6F},    {SDLK_NUMLOCKCLEAR, 0x90}, {SDLK_SCROLLLOCK, 0x91},  {SDLK_SEMICOLON, 0xBA},
    {SDLK_EQUALS, 0xBB},       {SDLK_COMMA, 0xBC},        {SDLK_MINUS, 0xBD},       {SDLK_PERIOD, 0xBE},
    {SDLK_SLASH, 0xBF},        {SDLK_GRAVE, 0xC0},        {SDLK_LEFTBRACKET, 0xDB}, {SDLK_BACKSLASH, 0xDC},
    {SDLK_RIGHTBRACKET, 0xDD}, {SDLK_APOSTROPHE, 0xDE},
};

const KeyPair PLACES[] = {
    {SDL_SCANCODE_SEMICOLON, 0xBA},    {SDL_SCANCODE_EQUALS, 0xBB},      {SDL_SCANCODE_COMMA, 0xBC},
    {SDL_SCANCODE_MINUS, 0xBD},        {SDL_SCANCODE_PERIOD, 0xBE},      {SDL_SCANCODE_SLASH, 0xBF},
    {SDL_SCANCODE_GRAVE, 0xC0},        {SDL_SCANCODE_LEFTBRACKET, 0xDB}, {SDL_SCANCODE_BACKSLASH, 0xDC},
    {SDL_SCANCODE_RIGHTBRACKET, 0xDD}, {SDL_SCANCODE_APOSTROPHE, 0xDE},
};

SDL_Window* window = 0;
SDL_GLContext glContext = 0;
bool mouseCaptured = false;
bool fullscreen = false;
bool cursorHidden = false;
std::deque<PcOsWindowEvent> events;
std::string createFailure;
float moveRestX = 0.0f;
float moveRestY = 0.0f;
pthread_mutex_t initLock = PTHREAD_MUTEX_INITIALIZER;

PcOsWindowEvent MakeEvent(PcOsWindowEventType type)
{
    PcOsWindowEvent ev;
    ev.type = type;
    ev.key = 0;
    ev.down = false;
    ev.x = 0;
    ev.y = 0;
    ev.delta = 0;
    ev.character = 0;
    return ev;
}

float PixelScale()
{
    float scale = SDL_GetWindowPixelDensity(window);
    return scale > 0.0f ? scale : 1.0f;
}

int KeyCode(const SDL_KeyboardEvent& key)
{
    unsigned int k = key.key;
    if (k >= SDLK_A && k <= SDLK_Z)
        return 'A' + (int)(k - SDLK_A);
    if (k >= SDLK_0 && k <= SDLK_9)
        return '0' + (int)(k - SDLK_0);
    if (k >= SDLK_F1 && k <= SDLK_F12)
        return 0x70 + (int)(k - SDLK_F1);
    if (k >= SDLK_F13 && k <= SDLK_F24)
        return 0x7C + (int)(k - SDLK_F13);
    if (k >= SDLK_KP_1 && k <= SDLK_KP_9)
        return 0x61 + (int)(k - SDLK_KP_1);
    if (k == SDLK_KP_0)
        return 0x60;
    for (size_t i = 0; i < sizeof(KEYS) / sizeof(KEYS[0]); i++)
    {
        if (KEYS[i].sdl == k)
            return KEYS[i].code;
    }

    unsigned int place = key.scancode;
    if (place >= SDL_SCANCODE_A && place <= SDL_SCANCODE_Z)
        return 'A' + (int)(place - SDL_SCANCODE_A);
    if (place >= SDL_SCANCODE_1 && place <= SDL_SCANCODE_9)
        return '1' + (int)(place - SDL_SCANCODE_1);
    if (place == SDL_SCANCODE_0)
        return '0';
    for (size_t i = 0; i < sizeof(PLACES) / sizeof(PLACES[0]); i++)
    {
        if (PLACES[i].sdl == place)
            return PLACES[i].code;
    }
    return 0;
}

void PushKey(const SDL_KeyboardEvent& key)
{
    int code = KeyCode(key);
    if (code != 0)
    {
        PcOsWindowEvent ev = MakeEvent(ePcOsWindowEvent_Key);
        ev.key = code;
        ev.down = key.down;
        events.push_back(ev);
    }
    if (!key.down)
        return;
    if (key.key == SDLK_V && (key.mod & SDL_KMOD_CTRL) != 0)
    {
        PcOsWindowEvent ev = MakeEvent(ePcOsWindowEvent_Text);
        ev.character = 0x16;
        events.push_back(ev);
    }
    bool altEnter = key.key == SDLK_RETURN && (key.mod & SDL_KMOD_ALT) != 0;
    if (!key.repeat && (key.key == SDLK_F11 || altEnter))
        PcOsWindowSetFullscreen(!fullscreen);
}

void PushText(const char* text)
{
    size_t len = SDL_strlen(text);
    while (len > 0)
    {
        unsigned int c = SDL_StepUTF8(&text, &len);
        if (c == 0)
            break;
        PcOsWindowEvent ev = MakeEvent(ePcOsWindowEvent_Text);
        ev.character = c;
        events.push_back(ev);
    }
}

void PushMouseButton(const SDL_MouseButtonEvent& button)
{
    int which;
    switch (button.button)
    {
    case SDL_BUTTON_LEFT:
        which = ePcOsMouseButton_Left;
        break;
    case SDL_BUTTON_RIGHT:
        which = ePcOsMouseButton_Right;
        break;
    case SDL_BUTTON_MIDDLE:
        which = ePcOsMouseButton_Middle;
        break;
    case SDL_BUTTON_X1:
        which = ePcOsMouseButton_X1;
        break;
    case SDL_BUTTON_X2:
        which = ePcOsMouseButton_X2;
        break;
    default:
        return;
    }
    float scale = PixelScale();
    PcOsWindowEvent ev = MakeEvent(ePcOsWindowEvent_MouseButton);
    ev.key = which;
    ev.down = button.down;
    ev.x = (int)(button.x * scale);
    ev.y = (int)(button.y * scale);
    events.push_back(ev);
}

void PushMouseMove(const SDL_MouseMotionEvent& motion)
{
    PcOsWindowEvent ev = MakeEvent(ePcOsWindowEvent_MouseMove);
    if (mouseCaptured)
    {
        moveRestX += motion.xrel;
        moveRestY += motion.yrel;
        ev.x = (int)moveRestX;
        ev.y = (int)moveRestY;
        moveRestX -= (float)ev.x;
        moveRestY -= (float)ev.y;
        ev.down = true;
        if (ev.x == 0 && ev.y == 0)
            return;
    }
    else
    {
        float scale = PixelScale();
        ev.x = (int)(motion.x * scale);
        ev.y = (int)(motion.y * scale);
    }
    events.push_back(ev);
}

void Translate(const SDL_Event& e)
{
    switch (e.type)
    {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        events.push_back(MakeEvent(ePcOsWindowEvent_Close));
        break;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        PushKey(e.key);
        break;
    case SDL_EVENT_TEXT_INPUT:
        PushText(e.text.text);
        break;
    case SDL_EVENT_MOUSE_MOTION:
        PushMouseMove(e.motion);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        PushMouseButton(e.button);
        break;
    case SDL_EVENT_MOUSE_WHEEL:
    {
        float y = e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.y : e.wheel.y;
        if (y != 0.0f)
        {
            PcOsWindowEvent ev = MakeEvent(ePcOsWindowEvent_MouseWheel);
            ev.delta = y > 0.0f ? WHEEL_STEP : -WHEEL_STEP;
            events.push_back(ev);
        }
        break;
    }
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
    case SDL_EVENT_WINDOW_FOCUS_LOST:
    {
        PcOsWindowEvent ev = MakeEvent(ePcOsWindowEvent_Focus);
        ev.down = e.type == SDL_EVENT_WINDOW_FOCUS_GAINED;
        events.push_back(ev);
        break;
    }
    default:
        break;
    }
}

bool CreateFailed(const char* step)
{
    createFailure = std::string(step) + " failed: " + SDL_GetError();
    return false;
}
}

bool PcSdlInit(unsigned int flags)
{
    pthread_mutex_lock(&initLock);
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    bool ok = SDL_InitSubSystem(flags);
    pthread_mutex_unlock(&initLock);
    return ok;
}

bool PcSdlHasWindow()
{
    return window != 0;
}

bool PcOsWindowCreate(int width, int height, const char* title, bool visible, bool maximized)
{
    SDL_SetAppMetadata(title, 0, "MinecraftPC");
    if (!PcSdlInit(SDL_INIT_VIDEO))
        return CreateFailed("SDL_Init");

    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);

    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (!visible)
        flags |= SDL_WINDOW_HIDDEN;
    else if (maximized)
        flags |= SDL_WINDOW_MAXIMIZED;
    window = SDL_CreateWindow(title, width, height, flags);
    if (window == 0)
        return CreateFailed("SDL_CreateWindow");

    for (int i = 0; i < 6 && glContext == 0; i++)
    {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, GL_VERSIONS[i][0]);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, GL_VERSIONS[i][1]);
        glContext = SDL_GL_CreateContext(window);
    }
    if (glContext == 0)
    {
        CreateFailed("SDL_GL_CreateContext for a 3.3 core context");
        SDL_DestroyWindow(window);
        window = 0;
        return false;
    }
    if (!SDL_GL_MakeCurrent(window, glContext))
    {
        CreateFailed("SDL_GL_MakeCurrent");
        SDL_GL_DestroyContext(glContext);
        SDL_DestroyWindow(window);
        glContext = 0;
        window = 0;
        return false;
    }
    SDL_StartTextInput(window);
    return true;
}

std::string PcOsWindowCreateFailure()
{
    return createFailure;
}

void PcOsShowMessage(const char* title, const char* text)
{
    printf("%s: %s\n", title, text);
    fflush(stdout);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, title, text, window);
}

bool PcOsWindowPollEvent(PcOsWindowEvent* event)
{
    if (window == 0)
        return false;
    if (events.empty())
    {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            Translate(e);
    }
    if (events.empty())
        return false;
    *event = events.front();
    events.pop_front();
    return true;
}

void PcOsWindowSwapBuffers()
{
    if (window != 0)
        SDL_GL_SwapWindow(window);
}

void PcOsWindowGetClientSize(int* width, int* height)
{
    *width = 0;
    *height = 0;
    if (window != 0)
        SDL_GetWindowSizeInPixels(window, width, height);
}

void PcOsWindowSetMouseCaptured(bool captured)
{
    if (window == 0 || captured == mouseCaptured)
        return;
    mouseCaptured = captured;
    moveRestX = 0.0f;
    moveRestY = 0.0f;
    SDL_SetWindowRelativeMouseMode(window, captured);
}

void PcOsWindowSetFullscreen(bool full)
{
    if (window == 0 || full == fullscreen)
        return;
    if (SDL_SetWindowFullscreen(window, full))
        fullscreen = full;
}

void PcOsWindowSetCursorHidden(bool hidden)
{
    if (window == 0 || hidden == cursorHidden)
        return;
    cursorHidden = hidden;
    if (hidden)
        SDL_HideCursor();
    else
        SDL_ShowCursor();
}

void PcOsWindowSetCursorPosition(int x, int y, int* placedX, int* placedY)
{
    *placedX = x;
    *placedY = y;
    if (window == 0)
        return;
    float scale = PixelScale();
    SDL_WarpMouseInWindow(window, (float)x / scale, (float)y / scale);
}

void PcOsWindowSetSwapInterval(int interval)
{
    if (window != 0)
        SDL_GL_SetSwapInterval(interval);
}

std::wstring PcOsClipboardText()
{
    std::wstring result;
    if (window == 0)
        return result;
    char* text = SDL_GetClipboardText();
    if (text == 0)
        return result;
    const char* at = text;
    size_t len = SDL_strlen(text);
    while (len > 0)
    {
        unsigned int c = SDL_StepUTF8(&at, &len);
        if (c == 0)
            break;
        result += c > 0xFFFF ? L'?' : (wchar_t)c;
    }
    SDL_free(text);
    return result;
}

void* PcOsGlGetProcAddress(const char* name)
{
    return (void*)SDL_GL_GetProcAddress(name);
}

#endif
