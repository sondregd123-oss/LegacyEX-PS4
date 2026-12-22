#include "platform/pc/PcInput.hpp"
#include "platform/pc/PcTextKeyboard.hpp"

#include <nn/erreula/erreula_cpp.h>
#include <nn/swkbd/swkbd_cpp.h>
#include <padscore/kpad.h>
#include <padscore/wpad.h>
#include <stdio.h>
#include <string.h>
#include <vpad/input.h>

#ifdef PC_PS4
#include <orbis/CommonDialog.h>
#include <orbis/ImeDialog.h>
#include <orbis/Sysmodule.h>
#include <orbis/UserService.h>
#endif

namespace
{
#ifdef PC_PS4
// The PS4's own on-screen keyboard (sceImeDialog). When it can't be opened the game's drawn keyboard is used.
bool s_imeOpen = false;
char16_t s_imeText[513] = {0};
const char16_t s_imeTitle[] = u"Minecraft";

bool Ps4KeyboardOpen(const char16_t* initialText, unsigned int maxLength)
{
    static bool s_ready = false;
    if (!s_ready)
    {
        sceSysmoduleLoadModule(ORBIS_SYSMODULE_IME_DIALOG);
        sceCommonDialogInitialize();
        s_ready = true;
    }
    if (maxLength == 0 || maxLength > 512)
        maxLength = 512;
    memset(s_imeText, 0, sizeof(s_imeText));
    for (unsigned int i = 0; initialText != 0 && initialText[i] != 0 && i < maxLength; ++i)
        s_imeText[i] = initialText[i];
    int32_t user = -1;
    sceUserServiceGetInitialUser(&user);
    OrbisImeDialogSetting setting;
    memset(&setting, 0, sizeof(setting));
    setting.userId = static_cast<uint32_t>(user);
    setting.type = ORBIS_TYPE_DEFAULT;
    setting.enterLabel = ORBIS_BUTTON_LABEL_DEFAULT;
    setting.maxTextLength = maxLength;
    setting.inputTextBuffer = reinterpret_cast<wchar_t*>(s_imeText);
    setting.posx = 960.0f;
    setting.posy = 540.0f;
    setting.horizontalAlignment = ORBIS_H_CENTER;
    setting.verticalAlignment = ORBIS_V_CENTER;
    setting.title = reinterpret_cast<const wchar_t*>(s_imeTitle);
    const int32_t result = sceImeDialogInit(&setting, 0);
    printf("[ps4] keyboard: PS4 keyboard %s (0x%x)\n", result == 0 ? "opened" : "failed, using the drawn one",
           static_cast<unsigned int>(result));
    fflush(stdout);
    s_imeOpen = result == 0;
    return s_imeOpen;
}

// Pending until the player closes the keyboard.
PcTextEntryResult Ps4KeyboardPoll()
{
    if (sceImeDialogGetStatus() != ORBIS_DIALOG_STATUS_STOPPED)
        return ePcTextEntry_Pending;
    OrbisDialogResult result;
    memset(&result, 0, sizeof(result));
    sceImeDialogGetResult(&result);
    sceImeDialogTerm();
    s_imeOpen = false;
    return result.endstatus == ORBIS_DIALOG_OK ? ePcTextEntry_Accepted : ePcTextEntry_Cancelled;
}

void Ps4KeyboardClose()
{
    if (!s_imeOpen)
        return;
    if (sceImeDialogGetStatus() == ORBIS_DIALOG_STATUS_RUNNING)
        sceImeDialogAbort();
    sceImeDialogTerm();
    s_imeOpen = false;
}

bool s_imeUsed = false;
#endif

nn::swkbd::State s_keyboardState = nn::swkbd::State::Hidden;
PcTextEntryResult s_keyboardResult = ePcTextEntry_Pending;
nn::erreula::State s_errorViewerState = nn::erreula::State::Hidden;
int32_t s_errorViewerCode = 0;
char16_t s_emptyText[1] = {0};

void PrintUtf16(const char16_t* text)
{
    if (text == 0)
        return;
    for (; *text != 0; ++text)
        putchar(*text < 0x80 ? static_cast<char>(*text) : '?');
}
}

void VPADInit()
{
}

int32_t VPADRead(VPADChan, VPADStatus* buffers, uint32_t count, VPADReadError* outError)
{
    if (PcInputActive() && buffers != 0 && count > 0)
    {
        PcInputFillGamePad(buffers);
        if (outError != 0)
            *outError = VPAD_READ_SUCCESS;
        return 1;
    }
    if (outError != 0)
        *outError = VPAD_READ_NO_SAMPLES;
    return 0;
}

void VPADGetTPCalibratedPoint(VPADChan, VPADTouchData* calibratedData, const VPADTouchData* uncalibratedData)
{
    *calibratedData = *uncalibratedData;
}

void KPADInit()
{
}

extern "C" void KPADReset()
{
}

uint32_t KPADReadEx(KPADChan channel, KPADStatus* buffers, uint32_t count, KPADError* error)
{
    KPADStatus status;
    bool connected = PcInputActive() && PcInputFillProController(static_cast<int>(channel), &status);
    if (buffers != 0 && count > 0)
        buffers[0] = status;
    if (error != 0)
        *error = connected ? KPAD_ERROR_OK : KPAD_ERROR_NO_SAMPLES;
    return connected && buffers != 0 && count > 0 ? 1 : 0;
}

void KPADEnableMpls(KPADChan, KPADMplsMode)
{
}

KPADConnectCallback KPADSetConnectCallback(KPADChan channel, KPADConnectCallback callback)
{
    return PcInputSetConnectCallback(static_cast<int>(channel), callback);
}

WPADError WPADControlDpd(WPADChan, WPADDpdFormat, WPADCallback)
{
    return WPAD_ERROR_NONE;
}

void WPADEnableURCC(BOOL)
{
}

namespace nn
{
namespace swkbd
{
uint32_t GetWorkMemorySize(uint32_t)
{
    return 16;
}

bool Create(const CreateArg&)
{
    return true;
}

bool AppearInputForm(const AppearArg& arg)
{
    int maxLength = arg.inputFormArg.maxTextLength;
#ifdef PC_PS4
    s_imeUsed = Ps4KeyboardOpen(arg.inputFormArg.initialText, maxLength > 0 ? static_cast<unsigned int>(maxLength) : 64u);
    if (s_imeUsed)
    {
        s_keyboardResult = ePcTextEntry_Pending;
        s_keyboardState = State::Visible;
        return true;
    }
#endif
    PcTextEntryBegin(arg.inputFormArg.initialText, maxLength > 0 ? static_cast<unsigned int>(maxLength) : 64u);
    PcTextKeyboardBegin();
    s_keyboardResult = ePcTextEntry_Pending;
    s_keyboardState = State::Visible;
    return true;
}

bool DisappearInputForm()
{
#ifdef PC_PS4
    if (s_imeUsed)
    {
        Ps4KeyboardClose();
        s_keyboardState = State::Hidden;
        return true;
    }
#endif
    PcTextEntryEnd();
    s_keyboardState = State::Hidden;
    return true;
}

void Calc(const ControllerInfo& info)
{
#ifdef PC_PS4
    if (s_imeUsed)
    {
        if (s_imeOpen)
            s_keyboardResult = Ps4KeyboardPoll();
        return;
    }
#endif
    uint32_t hold = 0;
    uint32_t trigger = 0;
    float stickX = 0.0f;
    float stickY = 0.0f;
    if (info.vpad != 0)
    {
        hold = info.vpad->hold;
        trigger = info.vpad->trigger;
        stickX = info.vpad->leftStick.x;
        stickY = info.vpad->leftStick.y;
    }
    static const uint32_t kProToGamePad[][2] = {
        {WPAD_PRO_BUTTON_A, VPAD_BUTTON_A},       {WPAD_PRO_BUTTON_B, VPAD_BUTTON_B},
        {WPAD_PRO_BUTTON_X, VPAD_BUTTON_X},       {WPAD_PRO_BUTTON_Y, VPAD_BUTTON_Y},
        {WPAD_PRO_BUTTON_L, VPAD_BUTTON_L},       {WPAD_PRO_BUTTON_R, VPAD_BUTTON_R},
        {WPAD_PRO_BUTTON_ZL, VPAD_BUTTON_ZL},     {WPAD_PRO_BUTTON_ZR, VPAD_BUTTON_ZR},
        {WPAD_PRO_BUTTON_PLUS, VPAD_BUTTON_PLUS}, {WPAD_PRO_BUTTON_MINUS, VPAD_BUTTON_MINUS},
        {WPAD_PRO_BUTTON_UP, VPAD_BUTTON_UP},     {WPAD_PRO_BUTTON_DOWN, VPAD_BUTTON_DOWN},
        {WPAD_PRO_BUTTON_LEFT, VPAD_BUTTON_LEFT}, {WPAD_PRO_BUTTON_RIGHT, VPAD_BUTTON_RIGHT}};
    for (int index = 0; index < 4; ++index)
    {
        const KPADStatus* pad = info.kpad[index];
        if (pad == 0 || pad->extensionType != WPAD_EXT_PRO_CONTROLLER)
            continue;
        for (unsigned int button = 0; button < sizeof(kProToGamePad) / sizeof(kProToGamePad[0]); ++button)
        {
            if ((pad->pro.hold & kProToGamePad[button][0]) != 0)
                hold |= kProToGamePad[button][1];
            if ((pad->pro.trigger & kProToGamePad[button][0]) != 0)
                trigger |= kProToGamePad[button][1];
        }
        if (pad->pro.leftStick.x * pad->pro.leftStick.x + pad->pro.leftStick.y * pad->pro.leftStick.y
            > stickX * stickX + stickY * stickY)
        {
            stickX = pad->pro.leftStick.x;
            stickY = pad->pro.leftStick.y;
        }
    }
    s_keyboardResult = PcTextKeyboardUpdate(hold, trigger, stickX, stickY);
}

void CalcSubThreadFont()
{
}

void CalcSubThreadPredict()
{
}

bool IsNeedCalcSubThreadFont()
{
    return false;
}

bool IsNeedCalcSubThreadPredict()
{
    return false;
}

bool IsDecideOkButton(bool*)
{
    return s_keyboardState == State::Visible && s_keyboardResult == ePcTextEntry_Accepted;
}

bool IsDecideCancelButton(bool*)
{
    return s_keyboardState == State::Visible && s_keyboardResult == ePcTextEntry_Cancelled;
}

const char16_t* GetInputFormString()
{
#ifdef PC_PS4
    if (s_imeUsed)
        return s_imeText;
#endif
    return PcTextEntryActive() ? PcTextEntryText() : s_emptyText;
}

State GetStateKeyboard()
{
    return s_keyboardState;
}
}

namespace erreula
{
uint32_t GetWorkMemorySize()
{
    return 16;
}

bool Create(const CreateArg&)
{
    return true;
}

void AppearErrorViewer(const AppearArg& arg)
{
    s_errorViewerCode = arg.errorArg.errorCode;
    printf("[pc] error viewer: code %d ", static_cast<int>(arg.errorArg.errorCode));
    PrintUtf16(arg.errorArg.errorTitle);
    putchar(' ');
    PrintUtf16(arg.errorArg.errorMessage);
    putchar('\n');
    fflush(stdout);
    s_errorViewerState = State::Visible;
}

void DisappearErrorViewer()
{
    s_errorViewerState = State::Hidden;
}

void Calc(const ControllerInfo&)
{
}

bool IsDecideSelectButtonError()
{
    return s_errorViewerState == State::Visible;
}

State GetStateErrorViewer()
{
    return s_errorViewerState;
}

ResultType GetResultType()
{
    return ResultType::Exited;
}

int32_t GetResultCode()
{
    return s_errorViewerCode;
}

bool Jump(const char*, uint32_t)
{
    return false;
}
}
}
