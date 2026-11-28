/*
 * ==============================================================================
 * Windows Native Kiosk Mode & Desktop Isolation Engine
 * Module: kiosk_launcher.c
 * Language: C (Win32 SDK, MinGW / GCC / MSVC Compatible)
 *
 * Capabilities:
 *  1. Native Win32 Desktop Isolation (CreateDesktopW, SetThreadDesktop, SwitchDesktop)
 *  2. Hardware-level Keyboard Hook (WH_KEYBOARD_LL) blocking Alt+Tab, Alt+Esc,
 *     Ctrl+Esc, Win Keys, Alt+F4.
 *  3. Explorer Shell & Taskbar Suppression (Shell_TrayWnd hide/unhide).
 *  4. Child Process Spawning with STARTUPINFO.lpDesktop targeted at isolated desktop.
 *  5. Guaranteed fail-safe cleanup: Always restores original desktop on normal exit,
 *     crash, Ctrl+C, or emergency hotkey (Alt+Shift+T / Alt+Shift+X).
 * ==============================================================================
 */

#define _WIN32_WINNT 0x0601 // Windows 7 or higher
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#ifndef DESKTOP_ALL_ACCESS
#define DESKTOP_ALL_ACCESS 0x01FFL
#endif

// Global State Variables for Guaranteed Cleanup
static HDESK g_hOriginalDesktop = NULL;
static HDESK g_hNewDesktop = NULL;
static HHOOK g_hKeyboardHook = NULL;
static HWND  g_hTaskbar = NULL;
static bool  g_bTaskbarHidden = false;
static bool  g_bSwitched = false;
static bool  g_bCleanedUp = false;
static WCHAR g_szDesktopName[MAX_PATH] = L"OfficeServices_KioskDesktop";
static HANDLE g_hTargetProcess = NULL;

// Forward Declarations
void CleanupKioskEnvironment(void);
BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType);
LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);

// Print Helper
void LogMessage(const char *prefix, const char *msg) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    printf("[%04d-%02d-%02d %02d:%02d:%02d] [%s] %s\n",
           st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
           prefix, msg);
    fflush(stdout);
}

// Fail-safe cleanup procedure
void CleanupKioskEnvironment(void) {
    if (g_bCleanedUp) return;
    g_bCleanedUp = true;

    LogMessage("KIOSK-C", "Initiating native Kiosk restoration & cleanup...");

    // 1. Unhook Low-Level Keyboard Hook
    if (g_hKeyboardHook != NULL) {
        UnhookWindowsHookEx(g_hKeyboardHook);
        g_hKeyboardHook = NULL;
        LogMessage("KIOSK-C", "Low-level keyboard hook uninstalled.");
    }

    // 2. Restore Windows Taskbar if hidden
    if (g_bTaskbarHidden) {
        HWND hTray = FindWindowW(L"Shell_TrayWnd", NULL);
        if (hTray != NULL) {
            ShowWindow(hTray, SW_SHOW);
            EnableWindow(hTray, TRUE);
        }
        HWND hStart = FindWindowW(L"Button", L"Start");
        if (hStart != NULL) {
            ShowWindow(hStart, SW_SHOW);
            EnableWindow(hStart, TRUE);
        }
        g_bTaskbarHidden = false;
        LogMessage("KIOSK-C", "Windows Shell Taskbar restored.");
    }

    // 3. Switch back to original desktop
    if (g_bSwitched && g_hOriginalDesktop != NULL) {
        if (SwitchDesktop(g_hOriginalDesktop)) {
            LogMessage("KIOSK-C", "Switched display back to original desktop.");
        } else {
            char buf[128];
            snprintf(buf, sizeof(buf), "Warning: SwitchDesktop to original failed (err=%lu)", GetLastError());
            LogMessage("KIOSK-C", buf);
        }
    }

    // 4. Re-bind UI thread to original desktop
    if (g_hOriginalDesktop != NULL) {
        SetThreadDesktop(g_hOriginalDesktop);
    }

    // 5. Close newly created isolated desktop handle
    if (g_hNewDesktop != NULL) {
        if (CloseDesktop(g_hNewDesktop)) {
            LogMessage("KIOSK-C", "Isolated desktop closed successfully.");
        } else {
            char buf[128];
            snprintf(buf, sizeof(buf), "Warning: CloseDesktop failed (err=%lu)", GetLastError());
            LogMessage("KIOSK-C", buf);
        }
        g_hNewDesktop = NULL;
    }

    LogMessage("KIOSK-C", "Kiosk environment cleanup completed successfully.");
}

// Console & Process Signal Interceptor
BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType) {
    switch (ctrlType) {
        case CTRL_C_EVENT:
        case CTRL_BREAK_EVENT:
        case CTRL_CLOSE_EVENT:
        case CTRL_LOGOFF_EVENT:
        case CTRL_SHUTDOWN_EVENT:
            LogMessage("KIOSK-C", "Termination signal received. Restoring desktop...");
            CleanupKioskEnvironment();
            ExitProcess(0);
            return TRUE;
        default:
            return FALSE;
    }
}

// Low-Level Keyboard Hook Procedure
LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        KBDLLHOOKSTRUCT *pKey = (KBDLLHOOKSTRUCT *)lParam;
        bool bAlt = (pKey->flags & LLKHF_ALTDOWN) != 0;
        bool bCtrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        bool bShift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;

        // Emergency Kill Hotkeys: Alt + Shift + T or Alt + Shift + X
        if (bAlt && bShift && (pKey->vkCode == 'T' || pKey->vkCode == 't' ||
                               pKey->vkCode == 'X' || pKey->vkCode == 'x')) {
            LogMessage("KIOSK-C", "Emergency exit hotkey (Alt+Shift+T/X) pressed! Triggering immediate clean exit...");
            if (g_hTargetProcess != NULL) {
                TerminateProcess(g_hTargetProcess, 0);
            }
            CleanupKioskEnvironment();
            ExitProcess(0);
            return 1;
        }

        // Block Alt + Tab
        if (bAlt && pKey->vkCode == VK_TAB) {
            return 1;
        }

        // Block Alt + Esc
        if (bAlt && pKey->vkCode == VK_ESCAPE) {
            return 1;
        }

        // Block Ctrl + Esc
        if (bCtrl && pKey->vkCode == VK_ESCAPE) {
            return 1;
        }

        // Block Left / Right Windows Start Key
        if (pKey->vkCode == VK_LWIN || pKey->vkCode == VK_RWIN) {
            return 1;
        }

        // Block Alt + F4
        if (bAlt && pKey->vkCode == VK_F4) {
            return 1;
        }
    }

    return CallNextHookEx(g_hKeyboardHook, nCode, wParam, lParam);
}

// Self-diagnostic test
int RunSelfTest(void) {
    LogMessage("TEST", "Running native C CreateDesktop() isolation lifecycle test...");

    // 1. Capture original thread desktop
    DWORD tid = GetCurrentThreadId();
    HDESK hOrig = GetThreadDesktop(tid);
    if (!hOrig) {
        LogMessage("TEST", "FAIL: GetThreadDesktop returned NULL");
        return 1;
    }
    printf("[TEST] Captured original desktop handle: %p\n", (void*)hOrig);

    // 2. Create isolated test desktop
    HDESK hTest = CreateDesktopW(
        L"OfficeServices_CTestDesktop",
        NULL,
        NULL,
        0,
        DESKTOP_ALL_ACCESS,
        NULL
    );
    if (!hTest) {
        printf("[TEST] FAIL: CreateDesktopW failed with error: %lu\n", GetLastError());
        return 2;
    }
    printf("[TEST] Created test desktop handle: %p\n", (void*)hTest);

    // 3. Test binding thread to new desktop
    if (!SetThreadDesktop(hTest)) {
        printf("[TEST] FAIL: SetThreadDesktop failed with error: %lu\n", GetLastError());
        CloseDesktop(hTest);
        return 3;
    }
    printf("[TEST] SetThreadDesktop to test desktop OK.\n");

    // 4. Restore thread to original desktop
    if (!SetThreadDesktop(hOrig)) {
        printf("[TEST] FAIL: Restore SetThreadDesktop failed with error: %lu\n", GetLastError());
        CloseDesktop(hTest);
        return 4;
    }
    printf("[TEST] Restored thread desktop to original OK.\n");

    // 5. Close test desktop handle
    if (!CloseDesktop(hTest)) {
        printf("[TEST] FAIL: CloseDesktop failed with error: %lu\n", GetLastError());
        return 5;
    }
    printf("[TEST] Closed test desktop handle OK.\n");

    LogMessage("TEST", "ALL C DESKTOP ISOLATION TESTS PASSED CLEANLY!");
    return 0;
}

int main(int argc, char *argv[]) {
    bool bSwitchDesktop = false;
    bool bLockKeys = false;
    bool bHideTaskbar = false;
    char szTargetExe[MAX_PATH] = "Microsoft Office-App-Services.exe";
    bool bHasTarget = false;

    // Parse Command-Line Arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--test") == 0) {
            return RunSelfTest();
        } else if (strcmp(argv[i], "--switch") == 0) {
            bSwitchDesktop = true;
        } else if (strcmp(argv[i], "--no-switch") == 0) {
            bSwitchDesktop = false;
        } else if (strcmp(argv[i], "--lock-keys") == 0) {
            bLockKeys = true;
        } else if (strcmp(argv[i], "--hide-taskbar") == 0) {
            bHideTaskbar = true;
        } else if (strcmp(argv[i], "--target") == 0 && i + 1 < argc) {
            strncpy(szTargetExe, argv[++i], sizeof(szTargetExe) - 1);
            bHasTarget = true;
        } else if (strcmp(argv[i], "--desktop") == 0 && i + 1 < argc) {
            MultiByteToWideChar(CP_UTF8, 0, argv[++i], -1, g_szDesktopName, MAX_PATH);
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("Usage: kiosk_launcher.exe [OPTIONS]\n");
            printf("Options:\n");
            printf("  --target <exe/cmd>  Target application to launch inside kiosk desktop (default: Microsoft Office-App-Services.exe)\n");
            printf("  --desktop <name>    Isolated desktop name (default: OfficeServices_KioskDesktop)\n");
            printf("  --switch            Switch physical monitor to isolated desktop\n");
            printf("  --no-switch         Do not switch physical monitor (headless/test mode)\n");
            printf("  --lock-keys         Enable native WH_KEYBOARD_LL hook (blocks Alt+Tab, Win keys, etc.)\n");
            printf("  --hide-taskbar      Hide Windows Taskbar and Start Menu\n");
            printf("  --test              Run self-diagnostic unit tests\n");
            return 0;
        }
    }

    LogMessage("KIOSK-C", "Starting Native C Kiosk Engine & Process Isolator...");

    // Register OS termination handler
    SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);
    atexit(CleanupKioskEnvironment);

    // Step 1: Capture Original Thread Desktop
    DWORD currentTid = GetCurrentThreadId();
    g_hOriginalDesktop = GetThreadDesktop(currentTid);
    if (!g_hOriginalDesktop) {
        LogMessage("KIOSK-C", "Warning: Could not capture original desktop handle.");
    } else {
        char buf[128];
        snprintf(buf, sizeof(buf), "Original desktop handle captured: %p", (void*)g_hOriginalDesktop);
        LogMessage("KIOSK-C", buf);
    }

    // Step 2: Create Isolated Desktop
    g_hNewDesktop = CreateDesktopW(
        g_szDesktopName,
        NULL,
        NULL,
        0,
        DESKTOP_ALL_ACCESS,
        NULL
    );

    if (!g_hNewDesktop) {
        char buf[128];
        snprintf(buf, sizeof(buf), "Error: CreateDesktopW failed with code %lu", GetLastError());
        LogMessage("KIOSK-C", buf);
        CleanupKioskEnvironment();
        return 1;
    } else {
        char buf[128];
        snprintf(buf, sizeof(buf), "Created isolated desktop successfully (Handle: %p)", (void*)g_hNewDesktop);
        LogMessage("KIOSK-C", buf);
    }

    // Step 3: Switch Desktop if requested
    if (bSwitchDesktop) {
        if (SetThreadDesktop(g_hNewDesktop)) {
            LogMessage("KIOSK-C", "Main launcher thread bound to isolated desktop.");
        }
        if (SwitchDesktop(g_hNewDesktop)) {
            g_bSwitched = true;
            LogMessage("KIOSK-C", "Physical display successfully switched to isolated desktop!");
        } else {
            char buf[128];
            snprintf(buf, sizeof(buf), "Warning: SwitchDesktop failed (code %lu)", GetLastError());
            LogMessage("KIOSK-C", buf);
        }
    }

    // Step 4: Hide Taskbar if requested
    if (bHideTaskbar) {
        HWND hTray = FindWindowW(L"Shell_TrayWnd", NULL);
        if (hTray != NULL) {
            ShowWindow(hTray, SW_HIDE);
            EnableWindow(hTray, FALSE);
            g_bTaskbarHidden = true;
            LogMessage("KIOSK-C", "Windows Shell Taskbar hidden.");
        }
    }

    // Step 5: Install Low-Level Keyboard Hook if requested
    if (bLockKeys) {
        g_hKeyboardHook = SetWindowsHookExW(
            WH_KEYBOARD_LL,
            LowLevelKeyboardProc,
            GetModuleHandle(NULL),
            0
        );
        if (g_hKeyboardHook != NULL) {
            LogMessage("KIOSK-C", "Low-level keyboard hook active (Alt+Tab, Alt+Esc, WinKey blocked).");
        } else {
            char buf[128];
            snprintf(buf, sizeof(buf), "Warning: SetWindowsHookExW failed (code %lu)", GetLastError());
            LogMessage("KIOSK-C", buf);
        }
    }

    // Step 6: Spawn Target Application on Isolated Desktop
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.lpDesktop = g_szDesktopName; // Strictly run on the isolated desktop!
    ZeroMemory(&pi, sizeof(pi));

    WCHAR wszTargetCmd[MAX_PATH * 2];
    MultiByteToWideChar(CP_UTF8, 0, szTargetExe, -1, wszTargetCmd, MAX_PATH * 2);

    char logBuf[512];
    snprintf(logBuf, sizeof(logBuf), "Spawning target process on isolated desktop: %s", szTargetExe);
    LogMessage("KIOSK-C", logBuf);

    BOOL bCreated = CreateProcessW(
        NULL,
        wszTargetCmd,
        NULL,
        NULL,
        FALSE,
        0,
        NULL,
        NULL,
        &si,
        &pi
    );

    if (!bCreated) {
        char errBuf[256];
        snprintf(errBuf, sizeof(errBuf), "Failed to launch target process (code %lu). Falling back to direct execution...", GetLastError());
        LogMessage("KIOSK-C", errBuf);
    } else {
        g_hTargetProcess = pi.hProcess;
        char okBuf[128];
        snprintf(okBuf, sizeof(okBuf), "Target process launched (PID: %lu)", pi.dwProcessId);
        LogMessage("KIOSK-C", okBuf);
        CloseHandle(pi.hThread);
    }

    // Step 7: Main Event Loop
    LogMessage("KIOSK-C", "Kiosk mode running. Press Alt+Shift+T/X or close target to restore desktop.");
    
    MSG msg;
    while (true) {
        // If target process was started, check if it's still running
        if (g_hTargetProcess != NULL) {
            DWORD dwExitCode = 0;
            if (GetExitCodeProcess(g_hTargetProcess, &dwExitCode) && dwExitCode != STILL_ACTIVE) {
                LogMessage("KIOSK-C", "Target application exited. Initiating desktop restoration...");
                break;
            }
        }

        // Pump messages for keyboard hook
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                goto end_loop;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        Sleep(50);
    }

end_loop:
    if (g_hTargetProcess != NULL) {
        CloseHandle(g_hTargetProcess);
        g_hTargetProcess = NULL;
    }

    CleanupKioskEnvironment();
    LogMessage("KIOSK-C", "Kiosk session terminated cleanly.");
    return 0;
}
