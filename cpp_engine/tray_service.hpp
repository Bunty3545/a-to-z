#ifndef TRAY_SERVICE_HPP
#define TRAY_SERVICE_HPP

#ifndef _WIN32_IE
#define _WIN32_IE 0x0600
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <string>
#include <functional>

#define WM_TRAYICON (WM_USER + 101)
#define ID_TRAY_EXIT 2001
#define ID_TRAY_STATUS 2002
#define ID_TRAY_CAPTURE 2003

typedef std::function<void(int)> TrayCommandCallback;

class TrayService {
public:
    TrayService();
    ~TrayService();

    bool Initialize(HINSTANCE hInstance, const std::wstring& tooltip, TrayCommandCallback callback);
    void Remove();
    HWND GetWindowHandle() const { return m_hWnd; }

private:
    HWND m_hWnd;
    HINSTANCE m_hInstance;
    NOTIFYICONDATAW m_nid;
    TrayCommandCallback m_callback;

    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void ShowContextMenu();
};

#endif // TRAY_SERVICE_HPP
