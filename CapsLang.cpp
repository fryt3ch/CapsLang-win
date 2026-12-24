// CapsLang: короткое нажатие CapsLock меняет язык, долгое переключает CapsLock.
// Аргумент: порог долгого нажатия в мс (по умолчанию 300).
// 0: язык меняется сразу по нажатию, Shift+CapsLock работает как обычный CapsLock.
#include <windows.h>
#include <cwchar>
#include <vector>

namespace {

constexpr ULONG_PTR kInjectionTag = 0x43415053;
constexpr UINT kSwitchLanguage = WM_APP + 1;

enum class Caps { Released, Pressed, LongPressed };

UINT g_longPressMs = 300;
DWORD g_mainThreadId;
Caps g_state = Caps::Released;
UINT_PTR g_timer = 0;

void StopTimer()
{
    if (g_timer) KillTimer(nullptr, g_timer);
    g_timer = 0;
}

// Из хука только ставим сообщение в очередь, чтобы быстро вернуть управление.
void PostSwitchLanguage()
{
    PostThreadMessageW(g_mainThreadId, kSwitchLanguage, 0, 0);
}

void OnCapsDown()
{
    if (g_state != Caps::Released) return; // автоповтор
    g_state = Caps::Pressed;

    if (g_longPressMs == 0)
        PostSwitchLanguage();
    else
        g_timer = SetTimer(nullptr, 0, g_longPressMs, nullptr);
}

void OnCapsUp()
{
    StopTimer();
    if (g_longPressMs != 0 && g_state == Caps::Pressed)
        PostSwitchLanguage();
    g_state = Caps::Released;
}

void ToggleCapsLock()
{
    INPUT inputs[2] = {};
    for (INPUT& input : inputs) {
        input.type = INPUT_KEYBOARD;
        input.ki.wVk = VK_CAPITAL;
        input.ki.dwExtraInfo = kInjectionTag;
    }
    inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, inputs, sizeof(INPUT));
}

void OnTimer(UINT_PTR id)
{
    if (id != g_timer) return;
    StopTimer();

    if (g_state == Caps::Pressed) {
        g_state = Caps::LongPressed;
        ToggleCapsLock();
    }
}

LRESULT CALLBACK HookProc(int code, WPARAM wParam, LPARAM lParam)
{
    if (code != HC_ACTION)
        return CallNextHookEx(nullptr, code, wParam, lParam);

    const auto& key = *reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);
    const bool ownInput = (key.flags & LLKHF_INJECTED) && key.dwExtraInfo == kInjectionTag;

    if (key.vkCode != VK_CAPITAL || ownInput)
        return CallNextHookEx(nullptr, code, wParam, lParam);

    if (g_longPressMs == 0 && GetKeyState(VK_SHIFT) < 0) {
        g_state = Caps::Released;
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }

    // LLKHF_UP вместо WM_KEYDOWN: с Alt приходит WM_SYSKEYDOWN.
    if (key.flags & LLKHF_UP)
        OnCapsUp();
    else
        OnCapsDown();

    return 1;
}

void SwitchLanguage()
{
    HWND target = GetForegroundWindow();
    if (!target) return;

    GUITHREADINFO info{};
    info.cbSize = sizeof(info);
    const DWORD foregroundThread = GetWindowThreadProcessId(target, nullptr);
    if (foregroundThread && GetGUIThreadInfo(foregroundThread, &info) && info.hwndFocus)
        target = info.hwndFocus;

    const int count = GetKeyboardLayoutList(0, nullptr);
    if (count <= 1) return;

    std::vector<HKL> layouts(count);
    const int filled = GetKeyboardLayoutList(count, layouts.data());
    const HKL current = GetKeyboardLayout(GetWindowThreadProcessId(target, nullptr));

    for (int i = 0; i < filled; ++i) {
        if (layouts[i] == current) {
            PostMessageW(target, WM_INPUTLANGCHANGEREQUEST, INPUTLANGCHANGE_FORWARD,
                         reinterpret_cast<LPARAM>(layouts[(i + 1) % filled]));
            return;
        }
    }
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR commandLine, int)
{
    if (*commandLine) {
        wchar_t* end = nullptr;
        const long ms = std::wcstol(commandLine, &end, 10);
        if (end != commandLine && (*end == L'\0' || *end == L' ') && ms >= 0)
            g_longPressMs = static_cast<UINT>(ms);
    }

    // Имя то же, что в C#-версии: обе сразу не запустятся.
    const HANDLE mutex = CreateMutexW(nullptr, TRUE, L"CapsLang_NET_Mutex");
    if (!mutex || GetLastError() == ERROR_ALREADY_EXISTS) return 0;

    g_mainThreadId = GetCurrentThreadId();

    const HHOOK hook = SetWindowsHookExW(WH_KEYBOARD_LL, HookProc, instance, 0);
    if (!hook) return 1;

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_TIMER)
            OnTimer(msg.wParam);
        else if (msg.message == kSwitchLanguage)
            SwitchLanguage();
    }

    StopTimer();
    UnhookWindowsHookEx(hook);
    CloseHandle(mutex);
    return 0;
}
