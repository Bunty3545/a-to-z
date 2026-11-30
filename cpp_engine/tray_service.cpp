#include "tray_service.hpp"

static TrayService* g_pTrayService = nullptr;

TrayService::TrayService()
    : m_hWnd(NULL),
      m_hInstance(NULL),
      m_callback(nullptr) {
    ZeroMemory(&m_nid, sizeof(m_nid));
    g_pTrayService = this;
}

TrayService::~TrayService() {
    Remove();
    if (m_hWnd) {
        DestroyWindow(m_hWnd);
        m_hWnd = NULL;
    }
    g_pTrayService = nullptr;
}

bool TrayService::Initialize(HINSTANCE hInstance, const std::wstring& tooltip, TrayCommandCallback callback) {
    m_hInstance = hInstance;
    m_callback = callback;

    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = TrayService::WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"CppEngineTrayWindowClass";

    RegisterClassExW(&wc);

    m_hWnd = CreateWindowExW(
        0,
        wc.lpszClassName,
        L"CppEngineTrayWindow",
        WS_OVERLAPPEDWINDOW,
        0, 0, 0, 0,
        HWND_MESSAGE,
        NULL,
        hInstance,
        NULL
    );

    if (!m_hWnd) return false;

    ZeroMemory(&m_nid, sizeof(NOTIFYICONDATAW));
    m_nid.cbSize = sizeof(NOTIFYICONDATAW);
    m_nid.hWnd = m_hWnd;
    m_nid.uID = 1;
    m_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    m_nid.uCallbackMessage = WM_TRAYICON;
    m_nid.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wcsncpy(m_nid.szTip, tooltip.c_str(), sizeof(m_nid.szTip) / sizeof(WCHAR) - 1);

    return Shell_NotifyIconW(NIM_ADD, &m_nid) == TRUE;
}

void TrayService::Remove() {
    if (m_nid.hWnd) {
        Shell_NotifyIconW(NIM_DELETE, &m_nid);
        m_nid.hWnd = NULL;
    }
}

void TrayService::ShowContextMenu() {
    POINT pt;
    GetCursorPos(&pt);

    HMENU hMenu = CreatePopupMenu();
    InsertMenuW(hMenu, 0, MF_BYPOSITION | MF_STRING, ID_TRAY_STATUS, L"Service Status: Active (C++ Engine)");
    InsertMenuW(hMenu, 1, MF_BYPOSITION | MF_STRING, ID_TRAY_CAPTURE, L"Instant Screen Capture (F3)");
    InsertMenuW(hMenu, 2, MF_BYPOSITION | MF_SEPARATOR, 0, NULL);
    InsertMenuW(hMenu, 3, MF_BYPOSITION | MF_STRING, ID_TRAY_EXIT, L"Exit Service");

    SetForegroundWindow(m_hWnd);
    int selected = TrackPopupMenu(
        hMenu,
        TPM_BOTTOMALIGN | TPM_RIGHTALIGN | TPM_RETURNCMD | TPM_NONOTIFY,
        pt.x, pt.y,
        0,
        m_hWnd,
        NULL
    );
    DestroyMenu(hMenu);

    if (selected > 0 && m_callback) {
        m_callback(selected);
    }
}

LRESULT CALLBACK TrayService::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_TRAYICON) {
        if (lParam == WM_RBUTTONUP || lParam == WM_LBUTTONUP) {
            if (g_pTrayService) {
                g_pTrayService->ShowContextMenu();
            }
        }
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}
