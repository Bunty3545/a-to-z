#ifndef DESKTOP_MANAGER_HPP
#define DESKTOP_MANAGER_HPP

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <vector>

class DesktopManager {
public:
    DesktopManager();
    ~DesktopManager();

    // Screen Capture
    bool CaptureScreenBMP(const std::wstring& filePath, int& outWidth, int& outHeight);
    bool CaptureScreenMemory(std::vector<BYTE>& outBmpData, int& outWidth, int& outHeight);

    // Desktop Isolation
    bool CreateIsolatedDesktop(const std::wstring& desktopName);
    bool SwitchToIsolatedDesktop();
    bool RestoreOriginalDesktop();
    bool IsIsolatedActive() const { return m_isIsolated; }

    // Helpers
    std::wstring GetCurrentDesktopName();

private:
    HDESK m_hOriginalDesktop;
    HDESK m_hIsolatedDesktop;
    std::wstring m_desktopName;
    bool m_isIsolated;

    bool SaveBitmapToFile(HBITMAP hBitmap, HDC hDC, const std::wstring& filePath, int width, int height);
    bool CopyBitmapToMemory(HBITMAP hBitmap, HDC hDC, std::vector<BYTE>& buffer, int width, int height);
};

#endif // DESKTOP_MANAGER_HPP
