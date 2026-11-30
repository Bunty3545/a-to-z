#ifndef HOOK_ENGINE_HPP
#define HOOK_ENGINE_HPP

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <functional>
#include <atomic>

enum class HotkeyEvent {
    SHIFT_F,
    F3_PRESS,
    F11_PRESS,
    CUSTOM_KEY
};

typedef std::function<void(HotkeyEvent)> HotkeyCallback;

class HookEngine {
public:
    static HookEngine& Instance();

    bool Start(HotkeyCallback callback);
    void Stop();
    bool IsRunning() const { return m_isRunning; }

    // Internal dispatcher called by the low-level hook procedure
    void DispatchKeyEvent(DWORD vkCode, bool isKeyDown);

private:
    HookEngine();
    ~HookEngine();

    HHOOK m_hKeyboardHook;
    HotkeyCallback m_callback;
    std::atomic<bool> m_isRunning;
    bool m_shiftPressed;

    static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);
};

#endif // HOOK_ENGINE_HPP
