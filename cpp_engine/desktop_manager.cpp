#include "desktop_manager.hpp"
#include <iostream>

DesktopManager::DesktopManager()
    : m_hOriginalDesktop(NULL),
      m_hIsolatedDesktop(NULL),
      m_desktopName(L""),
      m_isIsolated(false) {
    m_hOriginalDesktop = GetThreadDesktop(GetCurrentThreadId());
}

DesktopManager::~DesktopManager() {
    if (m_isIsolated) {
        RestoreOriginalDesktop();
    }
}

bool DesktopManager::CaptureScreenBMP(const std::wstring& filePath, int& outWidth, int& outHeight) {
    HDC hScreenDC = GetDC(NULL);
    if (!hScreenDC) return false;

    int width = GetSystemMetrics(SM_CXSCREEN);
    int height = GetSystemMetrics(SM_CYSCREEN);
    outWidth = width;
    outHeight = height;

    HDC hMemDC = CreateCompatibleDC(hScreenDC);
    HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, width, height);
    HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC, hBitmap);

    BitBlt(hMemDC, 0, 0, width, height, hScreenDC, 0, 0, SRCCOPY | CAPTUREBLT);

    bool success = SaveBitmapToFile(hBitmap, hMemDC, filePath, width, height);

    SelectObject(hMemDC, hOldBitmap);
    DeleteObject(hBitmap);
    DeleteDC(hMemDC);
    ReleaseDC(NULL, hScreenDC);

    return success;
}

bool DesktopManager::CaptureScreenMemory(std::vector<BYTE>& outBmpData, int& outWidth, int& outHeight) {
    HDC hScreenDC = GetDC(NULL);
    if (!hScreenDC) return false;

    int width = GetSystemMetrics(SM_CXSCREEN);
    int height = GetSystemMetrics(SM_CYSCREEN);
    outWidth = width;
    outHeight = height;

    HDC hMemDC = CreateCompatibleDC(hScreenDC);
    HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, width, height);
    HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC, hBitmap);

    BitBlt(hMemDC, 0, 0, width, height, hScreenDC, 0, 0, SRCCOPY | CAPTUREBLT);

    bool success = CopyBitmapToMemory(hBitmap, hMemDC, outBmpData, width, height);

    SelectObject(hMemDC, hOldBitmap);
    DeleteObject(hBitmap);
    DeleteDC(hMemDC);
    ReleaseDC(NULL, hScreenDC);

    return success;
}

bool DesktopManager::SaveBitmapToFile(HBITMAP hBitmap, HDC hDC, const std::wstring& filePath, int width, int height) {
    BITMAPFILEHEADER bfh;
    BITMAPINFOHEADER bih;

    bih.biSize = sizeof(BITMAPINFOHEADER);
    bih.biWidth = width;
    bih.biHeight = height;
    bih.biPlanes = 1;
    bih.biBitCount = 24;
    bih.biCompression = BI_RGB;
    bih.biSizeImage = ((width * 24 + 31) / 32) * 4 * height;
    bih.biXPelsPerMeter = 0;
    bih.biYPelsPerMeter = 0;
    bih.biClrUsed = 0;
    bih.biClrImportant = 0;

    bfh.bfType = 0x4D42; // 'BM'
    bfh.bfSize = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + bih.biSizeImage;
    bfh.bfReserved1 = 0;
    bfh.bfReserved2 = 0;
    bfh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);

    std::vector<BYTE> pixels(bih.biSizeImage);
    GetDIBits(hDC, hBitmap, 0, height, pixels.data(), (BITMAPINFO*)&bih, DIB_RGB_COLORS);

    HANDLE hFile = CreateFileW(
        filePath.c_str(),
        GENERIC_WRITE,
        0,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE) return false;

    DWORD bytesWritten = 0;
    WriteFile(hFile, &bfh, sizeof(bfh), &bytesWritten, NULL);
    WriteFile(hFile, &bih, sizeof(bih), &bytesWritten, NULL);
    WriteFile(hFile, pixels.data(), static_cast<DWORD>(pixels.size()), &bytesWritten, NULL);
    CloseHandle(hFile);

    return true;
}

bool DesktopManager::CopyBitmapToMemory(HBITMAP hBitmap, HDC hDC, std::vector<BYTE>& buffer, int width, int height) {
    BITMAPINFOHEADER bih;
    bih.biSize = sizeof(BITMAPINFOHEADER);
    bih.biWidth = width;
    bih.biHeight = height;
    bih.biPlanes = 1;
    bih.biBitCount = 24;
    bih.biCompression = BI_RGB;
    bih.biSizeImage = ((width * 24 + 31) / 32) * 4 * height;
    bih.biXPelsPerMeter = 0;
    bih.biYPelsPerMeter = 0;
    bih.biClrUsed = 0;
    bih.biClrImportant = 0;

    BITMAPFILEHEADER bfh;
    bfh.bfType = 0x4D42;
    bfh.bfSize = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + bih.biSizeImage;
    bfh.bfReserved1 = 0;
    bfh.bfReserved2 = 0;
    bfh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);

    buffer.resize(bfh.bfSize);
    memcpy(buffer.data(), &bfh, sizeof(bfh));
    memcpy(buffer.data() + sizeof(bfh), &bih, sizeof(bih));

    BYTE* pixelPtr = buffer.data() + bfh.bfOffBits;
    GetDIBits(hDC, hBitmap, 0, height, pixelPtr, (BITMAPINFO*)&bih, DIB_RGB_COLORS);

    return true;
}

bool DesktopManager::CreateIsolatedDesktop(const std::wstring& desktopName) {
    m_desktopName = desktopName;
    m_hIsolatedDesktop = CreateDesktopW(
        desktopName.c_str(),
        NULL,
        NULL,
        0,
        GENERIC_ALL,
        NULL
    );
    return (m_hIsolatedDesktop != NULL);
}

bool DesktopManager::SwitchToIsolatedDesktop() {
    if (!m_hIsolatedDesktop) return false;
    if (SwitchDesktop(m_hIsolatedDesktop)) {
        m_isIsolated = true;
        return true;
    }
    return false;
}

bool DesktopManager::RestoreOriginalDesktop() {
    if (m_hOriginalDesktop) {
        SwitchDesktop(m_hOriginalDesktop);
        SetThreadDesktop(m_hOriginalDesktop);
    }
    if (m_hIsolatedDesktop) {
        CloseDesktop(m_hIsolatedDesktop);
        m_hIsolatedDesktop = NULL;
    }
    m_isIsolated = false;
    return true;
}

std::wstring DesktopManager::GetCurrentDesktopName() {
    HDESK hDesk = GetThreadDesktop(GetCurrentThreadId());
    if (!hDesk) return L"Unknown";
    WCHAR name[256] = {0};
    DWORD len = 0;
    if (GetUserObjectInformationW(hDesk, UOI_NAME, name, sizeof(name), &len)) {
        return std::wstring(name);
    }
    return L"Default";
}
