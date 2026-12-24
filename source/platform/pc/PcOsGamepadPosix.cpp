#if !defined(_WIN32) && !defined(PC_SDL)

#include "platform/pc/PcOs.hpp"

#ifdef PC_PS4
// PS4: one DualShock 4 for each signed-in user, read through scePad. The user who started the
// game comes first, so they are player 1; others join by signing in with the PS button.
#include "platform/pc/PcDebugOverlay.hpp"
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <stdio.h>
#include <string.h>

namespace
{
const int kMaxUsers = ORBIS_USER_SERVICE_MAX_LOGIN_USERS;

struct Pad
{
    int32_t user;
    int handle;
    bool overlayCombo; // L3 + R3 were pressed together and are not both released yet
};

Pad s_pads[kMaxUsers] = {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}};
int32_t s_initialUser = -1;
int s_refreshIn = 0;
bool s_padStarted = false;

float StickAxis(uint8_t value)
{
    float axis = (static_cast<float>(value) - 128.0f) / 127.0f;
    return axis < -1.0f ? -1.0f : (axis > 1.0f ? 1.0f : axis);
}

bool StartPadLibrary()
{
    if (s_padStarted)
        return true;
    sceUserServiceInitialize(nullptr); // fails harmlessly if something already started it
    int rc = scePadInit();
    if (rc < 0)
    {
        printf("[ps4] pad: scePadInit failed: %x\n", rc);
        return false;
    }
    sceUserServiceGetInitialUser(&s_initialUser);
    s_padStarted = true;
    return true;
}

// Opens pads for users who signed in and closes those of users who signed out. Runs about every
// two seconds; the system keeps a user's pad handle working while they stay signed in.
void RefreshPads()
{
    if (s_refreshIn > 0)
    {
        --s_refreshIn;
        return;
    }
    s_refreshIn = 120;
    if (!StartPadLibrary())
        return;

    OrbisUserServiceLoginUserIdList list;
    for (int i = 0; i < kMaxUsers; ++i)
        list.userId[i] = ORBIS_USER_SERVICE_USER_ID_INVALID;
    if (sceUserServiceGetLoginUserIdList(&list) < 0)
    {
        list.userId[0] = s_initialUser;
        for (int i = 1; i < kMaxUsers; ++i)
            list.userId[i] = ORBIS_USER_SERVICE_USER_ID_INVALID;
    }

    for (int slot = 0; slot < kMaxUsers; ++slot)
    {
        if (s_pads[slot].user < 0)
            continue;
        bool signedIn = false;
        for (int i = 0; i < kMaxUsers && !signedIn; ++i)
            signedIn = list.userId[i] == s_pads[slot].user;
        if (signedIn)
            continue;
        printf("[ps4] pad: user %d signed out\n", s_pads[slot].user);
        if (s_pads[slot].handle >= 0)
            scePadClose(s_pads[slot].handle);
        s_pads[slot].user = -1;
        s_pads[slot].handle = -1;
    }

    for (int i = 0; i < kMaxUsers; ++i)
    {
        const int32_t user = list.userId[i];
        if (user == ORBIS_USER_SERVICE_USER_ID_INVALID || user < 0)
            continue;
        bool known = false;
        for (int slot = 0; slot < kMaxUsers && !known; ++slot)
            known = s_pads[slot].user == user;
        if (known)
            continue;
        const int handle = scePadOpen(user, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
        if (handle < 0)
        {
            printf("[ps4] pad: scePadOpen for user %d failed: %x\n", user, handle);
            continue;
        }
        for (int slot = 0; slot < kMaxUsers; ++slot)
        {
            if (s_pads[slot].user < 0)
            {
                s_pads[slot].user = user;
                s_pads[slot].handle = handle;
                printf("[ps4] pad: controller opened for user %d\n", user);
                break;
            }
        }
    }
}

bool ReadPad(Pad& pad, PcOsGamepadState& state)
{
    OrbisPadData data;
    memset(&data, 0, sizeof(data));
    if (pad.handle < 0 || scePadReadState(pad.handle, &data) < 0 || !data.connected)
        return false;

    struct Map
    {
        uint32_t pad;
        unsigned int game;
    };
    static const Map kButtons[] = {
        {ORBIS_PAD_BUTTON_CROSS, ePcOsGamepad_South},     {ORBIS_PAD_BUTTON_CIRCLE, ePcOsGamepad_East},
        {ORBIS_PAD_BUTTON_SQUARE, ePcOsGamepad_West},     {ORBIS_PAD_BUTTON_TRIANGLE, ePcOsGamepad_North},
        {ORBIS_PAD_BUTTON_L1, ePcOsGamepad_LeftShoulder}, {ORBIS_PAD_BUTTON_R1, ePcOsGamepad_RightShoulder},
        {ORBIS_PAD_BUTTON_L3, ePcOsGamepad_LeftStick},    {ORBIS_PAD_BUTTON_R3, ePcOsGamepad_RightStick},
        {ORBIS_PAD_BUTTON_OPTIONS, ePcOsGamepad_Start},   {ORBIS_PAD_BUTTON_TOUCH_PAD, ePcOsGamepad_Touchpad},
        {ORBIS_PAD_BUTTON_UP, ePcOsGamepad_Up},           {ORBIS_PAD_BUTTON_DOWN, ePcOsGamepad_Down},
        {ORBIS_PAD_BUTTON_LEFT, ePcOsGamepad_Left},       {ORBIS_PAD_BUTTON_RIGHT, ePcOsGamepad_Right},
    };
    // L3 + R3 shows or hides the debug overlay. The game doesn't see the two buttons until both are released.
    const uint32_t kOverlayButtons = ORBIS_PAD_BUTTON_L3 | ORBIS_PAD_BUTTON_R3;
    if (!pad.overlayCombo && (data.buttons & kOverlayButtons) == kOverlayButtons)
    {
        pad.overlayCombo = true;
        PcDebugOverlayToggle();
    }
    else if (pad.overlayCombo && (data.buttons & kOverlayButtons) == 0)
        pad.overlayCombo = false;
    if (pad.overlayCombo)
        data.buttons &= ~kOverlayButtons;
    memset(&state, 0, sizeof(state));
    // Never 0: the input layer uses 0 for "no controller".
    state.id = static_cast<unsigned int>(pad.user) + 1u;
    state.kind = ePcOsGamepadKind_PS4;
    for (const Map& map : kButtons)
    {
        if (data.buttons & map.pad)
            state.buttons |= map.game;
    }
    state.leftX = StickAxis(data.leftStick.x);
    state.leftY = -StickAxis(data.leftStick.y);
    state.rightX = StickAxis(data.rightStick.x);
    state.rightY = -StickAxis(data.rightStick.y);
    state.leftTrigger = data.analogButtons.l2 / 255.0f;
    state.rightTrigger = data.analogButtons.r2 / 255.0f;
    strncpy(state.name, "DUALSHOCK 4", sizeof(state.name) - 1);
    return true;
}
} // namespace

#include <string>

// The PSN online ID of a signed-in user, or "" if the system has none for them.
std::string PcPs4UserName(int32_t user)
{
    if (user < 0)
        return std::string();
    sceUserServiceInitialize(nullptr); // fails harmlessly if already started
    char name[32]; // online IDs are at most 16 characters
    memset(name, 0, sizeof(name));
    if (sceUserServiceGetUserName(user, name, sizeof(name)) < 0)
        return std::string();
    return std::string(name);
}

// The name of the user who started the game (player 1).
std::string PcPs4InitialUserName()
{
    sceUserServiceInitialize(nullptr);
    int32_t user = -1;
    if (sceUserServiceGetInitialUser(&user) < 0)
        return std::string();
    return PcPs4UserName(user);
}

size_t PcOsGamepadPoll(PcOsGamepadState* states, size_t capacity)
{
    RefreshPads();
    size_t count = 0;
    // The user who started the game first, so they keep player 1.
    for (int pass = 0; pass < 2; ++pass)
    {
        for (int slot = 0; slot < kMaxUsers && count < capacity; ++slot)
        {
            Pad& pad = s_pads[slot];
            if (pad.user < 0 || (pad.user == s_initialUser) != (pass == 0))
                continue;
            if (ReadPad(pad, states[count]))
                ++count;
        }
    }
    return count;
}

// Light bar in the console's player colours: blue, red, green, pink.
void PcOsGamepadSetPlayer(unsigned int id, int player)
{
    static const OrbisPadColor kColours[] = {
        {0, 0, 255, 255}, {255, 0, 0, 255}, {0, 255, 0, 255}, {255, 0, 255, 255}};
    if (player < 1 || player > 4)
        return;
    for (int slot = 0; slot < kMaxUsers; ++slot)
    {
        if (s_pads[slot].user >= 0 && static_cast<unsigned int>(s_pads[slot].user) + 1u == id
            && s_pads[slot].handle >= 0)
        {
            OrbisPadColor colour = kColours[player - 1];
            scePadSetLightBar(s_pads[slot].handle, &colour);
        }
    }
}

#else

size_t PcOsGamepadPoll(PcOsGamepadState*, size_t)
{
    return 0;
}

void PcOsGamepadSetPlayer(unsigned int, int) {}

#endif

#endif
