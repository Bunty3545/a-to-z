#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>
#include <sstream>
#include "desktop_manager.hpp"
#include "hook_engine.hpp"
#include "tray_service.hpp"
#include "ipc_server.hpp"

// Global Application State
static HANDLE g_hSingleInstanceMutex = NULL;
static DesktopManager* g_pDesktopMgr = nullptr;
static TrayService* g_pTrayService = nullptr;
static IPCServer* g_pIPCServer = nullptr;
static bool g_bIsRunning = true;

// Clean Exit
void CleanupAndExit() {
    g_bIsRunning = false;

    if (g_pIPCServer) {
        g_pIPCServer->Stop();
    }

    HookEngine::Instance().Stop();

    if (g_pDesktopMgr) {
        g_pDesktopMgr->RestoreOriginalDesktop();
    }

    if (g_pTrayService) {
        g_pTrayService->Remove();
    }

    if (g_hSingleInstanceMutex) {
        ReleaseMutex(g_hSingleInstanceMutex);
        CloseHandle(g_hSingleInstanceMutex);
        g_hSingleInstanceMutex = NULL;
    }

    PostQuitMessage(0);
}

// IPC Command Handler
std::string HandleIPCCommand(const std::string& cmd) {
    if (cmd == "PING") {
        return "PONG_CPP_ENGINE_V1";
    }
    else if (cmd == "STATUS") {
        std::wstring curDesk = g_pDesktopMgr ? g_pDesktopMgr->GetCurrentDesktopName() : L"Default";
        std::string curDeskStr(curDesk.begin(), curDesk.end());
        return "STATUS:OK|DESKTOP:" + curDeskStr + "|HOOKS_ACTIVE:YES";
    }
    else if (cmd == "CAPTURE") {
        if (!g_pDesktopMgr) return "ERR:NO_DESKTOP_MGR";
        int w = 0, h = 0;
        bool ok = g_pDesktopMgr->CaptureScreenBMP(L"latest_capture.bmp", w, h);
        if (ok) {
            std::ostringstream ss;
            ss << "OK:CAPTURED|WIDTH:" << w << "|HEIGHT:" << h << "|FILE:latest_capture.bmp";
            return ss.str();
        }
        return "ERR:CAPTURE_FAILED";
    }
    else if (cmd.rfind("SWITCH_DESKTOP ", 0) == 0) {
        std::string dName = cmd.substr(15);
        std::wstring wdName(dName.begin(), dName.end());
        if (g_pDesktopMgr) {
            g_pDesktopMgr->CreateIsolatedDesktop(wdName);
            bool ok = g_pDesktopMgr->SwitchToIsolatedDesktop();
            return ok ? "OK:SWITCHED" : "ERR:SWITCH_FAILED";
        }
        return "ERR:NO_DESKTOP_MGR";
    }
    else if (cmd == "RESTORE_DESKTOP") {
        if (g_pDesktopMgr) {
            g_pDesktopMgr->RestoreOriginalDesktop();
            return "OK:RESTORED";
        }
        return "ERR:NO_DESKTOP_MGR";
    }
    else if (cmd == "EXIT") {
        CleanupAndExit();
        return "OK:EXITING";
    }
    return "ERR:UNKNOWN_COMMAND";
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // 1. Single Instance Named Mutex
    g_hSingleInstanceMutex = CreateMutexW(NULL, TRUE, L"Global\\CppEngine_Background_Service_Mutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        MessageBoxW(NULL, L"C++ Background Engine is already running in background.", L"Notice", MB_OK | MB_ICONINFORMATION);
        return 0;
    }

    // 2. Initialize Desktop Manager
    DesktopManager desktopMgr;
    g_pDesktopMgr = &desktopMgr;

    // 3. Initialize IPC Server (UDP 54322)
    IPCServer ipcServer;
    g_pIPCServer = &ipcServer;
    ipcServer.Start(54322, HandleIPCCommand);

    // 4. Initialize Low-Level Keyboard Hooks
    HookEngine::Instance().Start([](HotkeyEvent event) {
        std::string evtStr = "";
        if (event == HotkeyEvent::SHIFT_F) {
            evtStr = "{\"event\":\"HOTKEY\",\"key\":\"SHIFT_F\"}";
        } else if (event == HotkeyEvent::F3_PRESS) {
            evtStr = "{\"event\":\"HOTKEY\",\"key\":\"F3\"}";
            // Auto capture on F3
            int w = 0, h = 0;
            if (g_pDesktopMgr) {
                g_pDesktopMgr->CaptureScreenBMP(L"latest_capture.bmp", w, h);
            }
        } else if (event == HotkeyEvent::F11_PRESS) {
            evtStr = "{\"event\":\"HOTKEY\",\"key\":\"F11\"}";
        }

        if (!evtStr.empty() && g_pIPCServer) {
            // Broadcast to local GUI / Frontend on port 54321
            g_pIPCServer->BroadcastEvent(evtStr, 54321);
        }
    });

    // 5. Initialize System Tray Icon
    TrayService trayService;
    g_pTrayService = &trayService;
    trayService.Initialize(hInstance, L"Native C++ Background Engine", [](int cmdId) {
        if (cmdId == ID_TRAY_EXIT) {
            CleanupAndExit();
        } else if (cmdId == ID_TRAY_CAPTURE) {
            int w = 0, h = 0;
            if (g_pDesktopMgr) {
                g_pDesktopMgr->CaptureScreenBMP(L"latest_capture.bmp", w, h);
            }
        }
    });

    // 6. Windows Message Pump (Keeps background service alive at 0% CPU)
    MSG msg;
    while (g_bIsRunning && GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CleanupAndExit();
    return 0;
}
