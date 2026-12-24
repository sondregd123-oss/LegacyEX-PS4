#if !defined(_WIN32) && defined(PC_SDL)

#include "platform/pc/PcOs.hpp"
#include "platform/pc/PcOsSdl.hpp"

#include <SDL3/SDL.h>

#include <string.h>
#include <vector>

namespace
{
const unsigned long long RESCAN_NS = 1000000000ULL;
const float STICK_RANGE = 32767.0f;

struct OpenPad
{
    SDL_JoystickID id;
    SDL_Gamepad* pad;
};

struct ButtonPair
{
    SDL_GamepadButton sdl;
    unsigned int button;
};

const ButtonPair BUTTONS[] = {
    {SDL_GAMEPAD_BUTTON_SOUTH, ePcOsGamepad_South},
    {SDL_GAMEPAD_BUTTON_EAST, ePcOsGamepad_East},
    {SDL_GAMEPAD_BUTTON_WEST, ePcOsGamepad_West},
    {SDL_GAMEPAD_BUTTON_NORTH, ePcOsGamepad_North},
    {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, ePcOsGamepad_LeftShoulder},
    {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, ePcOsGamepad_RightShoulder},
    {SDL_GAMEPAD_BUTTON_LEFT_STICK, ePcOsGamepad_LeftStick},
    {SDL_GAMEPAD_BUTTON_RIGHT_STICK, ePcOsGamepad_RightStick},
    {SDL_GAMEPAD_BUTTON_BACK, ePcOsGamepad_Back},
    {SDL_GAMEPAD_BUTTON_START, ePcOsGamepad_Start},
    {SDL_GAMEPAD_BUTTON_GUIDE, ePcOsGamepad_Guide},
    {SDL_GAMEPAD_BUTTON_DPAD_UP, ePcOsGamepad_Up},
    {SDL_GAMEPAD_BUTTON_DPAD_DOWN, ePcOsGamepad_Down},
    {SDL_GAMEPAD_BUTTON_DPAD_LEFT, ePcOsGamepad_Left},
    {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, ePcOsGamepad_Right},
    {SDL_GAMEPAD_BUTTON_TOUCHPAD, ePcOsGamepad_Touchpad},
};

std::vector<OpenPad> pads;
bool started = false;
bool usable = false;
unsigned long long nextScan = 0;

float Axis(SDL_Gamepad* pad, SDL_GamepadAxis axis)
{
    float v = (float)SDL_GetGamepadAxis(pad, axis) / STICK_RANGE;
    return v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v);
}

PcOsGamepadKind Kind(SDL_Gamepad* pad)
{
    switch (SDL_GetGamepadType(pad))
    {
    case SDL_GAMEPAD_TYPE_PS3:
        return ePcOsGamepadKind_PS3;
    case SDL_GAMEPAD_TYPE_PS4:
    case SDL_GAMEPAD_TYPE_PS5:
        return ePcOsGamepadKind_PS4;
    case SDL_GAMEPAD_TYPE_XBOX360:
        return ePcOsGamepadKind_Xbox360;
    default:
        return ePcOsGamepadKind_XboxOne;
    }
}

bool IsOpen(SDL_JoystickID id)
{
    for (size_t i = 0; i < pads.size(); i++)
    {
        if (pads[i].id == id)
            return true;
    }
    return false;
}

void Scan()
{
    int n = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&n);
    for (int i = 0; ids != 0 && i < n; i++)
    {
        if (IsOpen(ids[i]))
            continue;
        SDL_Gamepad* pad = SDL_OpenGamepad(ids[i]);
        if (pad == 0)
            continue;
        OpenPad open;
        open.id = ids[i];
        open.pad = pad;
        pads.push_back(open);
    }
    SDL_free(ids);
}

bool Start()
{
    if (!PcSdlHasWindow())
        return false;
    if (!started)
    {
        started = true;
        usable = PcSdlInit(SDL_INIT_GAMEPAD);
        if (!usable)
            printf("[pc] pad: SDL could not start its controller part: %s\n", SDL_GetError());
    }
    return usable;
}
}

size_t PcOsGamepadPoll(PcOsGamepadState* states, size_t capacity)
{
    if (!Start())
        return 0;
    unsigned long long now = PcOsMonotonicNanoseconds();
    if (now >= nextScan)
    {
        nextScan = now + RESCAN_NS;
        Scan();
    }

    size_t count = 0;
    for (size_t i = 0; i < pads.size();)
    {
        SDL_Gamepad* pad = pads[i].pad;
        if (!SDL_GamepadConnected(pad))
        {
            SDL_CloseGamepad(pad);
            pads.erase(pads.begin() + i);
            continue;
        }
        i++;
        if (count >= capacity)
            continue;

        PcOsGamepadState* state = &states[count++];
        memset(state, 0, sizeof(*state));
        state->id = (unsigned int)pads[i - 1].id;
        state->kind = Kind(pad);
        for (size_t b = 0; b < sizeof(BUTTONS) / sizeof(BUTTONS[0]); b++)
        {
            if (SDL_GetGamepadButton(pad, BUTTONS[b].sdl))
                state->buttons |= BUTTONS[b].button;
        }
        state->leftX = Axis(pad, SDL_GAMEPAD_AXIS_LEFTX);
        state->leftY = -Axis(pad, SDL_GAMEPAD_AXIS_LEFTY);
        state->rightX = Axis(pad, SDL_GAMEPAD_AXIS_RIGHTX);
        state->rightY = -Axis(pad, SDL_GAMEPAD_AXIS_RIGHTY);
        state->leftTrigger = Axis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
        state->rightTrigger = Axis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
        const char* name = SDL_GetGamepadName(pad);
        snprintf(state->name, sizeof(state->name), "%s", name != 0 ? name : "Controller");
    }
    return count;
}

void PcOsGamepadSetPlayer(unsigned int id, int player)
{
    for (size_t i = 0; i < pads.size(); i++)
    {
        if ((unsigned int)pads[i].id == id)
            SDL_SetGamepadPlayerIndex(pads[i].pad, player - 1);
    }
}

#endif
