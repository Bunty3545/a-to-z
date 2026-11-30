#include "hook_engine.hpp"
#include <iostream>

HookEngine::HookEngine()
    : m_hKeyboardHook(NULL),
      m_callback(nullptr),
      m_isRunning(false),
      m_shiftPressed(false) {
}

HookEngine::~HookEngine() {
    Stop();
}

HookEngine& HookEngine::Instance() {
    static HookEngine instance;
    return instance;
}

bool HookEngine::Start(HotkeyCallback callback) {
    if (m_isRunning) return true;

    m_callback = callback;
    m_hKeyboardHook = SetWindowsHookExW(
        WH_KEYBOARD_LL,
        LowLevelKeyboardProc,
        GetModuleHandle(NULL),
        0
    );

    if (m_hKeyboardHook == NULL) {
        return false;
    }

    m_isRunning = true;
    return true;
}

void HookEngine::Stop() {
    if (m_hKeyboardHook) {
        UnhookWindowsHookEx(m_hKeyboardHook);
        m_hKeyboardHook = NULL;
    }
    m_isRunning = false;
    m_callback = nullptr;
}

void HookEngine::DispatchKeyEvent(DWORD vkCode, bool isKeyDown) {
    // Track Shift state
    if (vkCode == VK_SHIFT || vkCode == VK_LSHIFT || vkCode == VK_RSHIFT) {
        m_shiftPressed = isKeyDown;
        return;
    }

    if (!isKeyDown) return;

    if (m_callback) {
        // Shift + F
        if (m_shiftPressed && (vkCode == 'F' || vkCode == 'f')) {
            m_callback(HotkeyEvent::SHIFT_F);
        }
        // F3
        else if (vkCode == VK_F3) {
            m_callback(HotkeyEvent::F3_PRESS);
        }
        // F11
        else if (vkCode == VK_F11) {
            m_callback(HotkeyEvent::F11_PRESS);
        }
    }
}

LRESULT CALLBACK HookEngine::LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        KBDLLHOOKSTRUCT* pKey = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
        bool isKeyDown = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);
        HookEngine::Instance().DispatchKeyEvent(pKey->vkCode, isKeyDown);
    }
    return CallNextHookEx(NULL, nCode, wParam, lParam);
}
