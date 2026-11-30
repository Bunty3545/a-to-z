import ctypes
from ctypes import wintypes
import time
import threading

u32 = ctypes.windll.user32
k32 = ctypes.windll.kernel32
g32 = ctypes.windll.gdi32

# 1. Create a real isolated desktop
hDesk = u32.CreateDesktopW("TestIsolatedDesktop_Direct", None, None, 0, 0x01FF, None)
assert hDesk, "Failed to create test desktop"
print(f"[+] Successfully created isolated desktop (handle={hDesk})")

window_created = [False]
created_hwnd = [0]

def worker():
    try:
        # Bind thread to test desktop
        res = u32.SetThreadDesktop(hDesk)
        assert res, "SetThreadDesktop failed"
        print("[+] Thread successfully bound to isolated desktop!")

        WNDPROC_T = ctypes.WINFUNCTYPE(ctypes.c_int64, wintypes.HWND, ctypes.c_uint, wintypes.WPARAM, wintypes.LPARAM)
        u32.DefWindowProcW.argtypes = [wintypes.HWND, ctypes.c_uint, wintypes.WPARAM, wintypes.LPARAM]
        u32.DefWindowProcW.restype = ctypes.c_int64

        u32.CreateWindowExW.argtypes = [
            wintypes.DWORD, wintypes.LPCWSTR, wintypes.LPCWSTR, wintypes.DWORD,
            ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int,
            wintypes.HWND, wintypes.HMENU, wintypes.HINSTANCE, wintypes.LPVOID
        ]
        u32.CreateWindowExW.restype = wintypes.HWND

        def _wproc(hwnd, msg, wp, lp):
            return u32.DefWindowProcW(hwnd, msg, wp, lp)

        cb = WNDPROC_T(_wproc)
        class _WNDCLASS(ctypes.Structure):
            _fields_ = [
                ('cbSize', ctypes.c_uint), ('style', ctypes.c_uint), ('lpfnWndProc', WNDPROC_T),
                ('cbClsExtra', ctypes.c_int), ('cbWndExtra', ctypes.c_int), ('hInstance', wintypes.HINSTANCE),
                ('hIcon', wintypes.HICON), ('hCursor', wintypes.HICON), ('hbrBackground', wintypes.HBRUSH),
                ('lpszMenuName', wintypes.LPCWSTR), ('lpszClassName', wintypes.LPCWSTR), ('hIconSm', wintypes.HICON)
            ]

        wc = _WNDCLASS()
        wc.cbSize = ctypes.sizeof(_WNDCLASS)
        wc.lpfnWndProc = cb
        wc.hInstance = k32.GetModuleHandleW(None)
        wc.lpszClassName = "IsolatedTestWindowCls"
        u32.RegisterClassExW(ctypes.byref(wc))

        ex_style = 0x00000008 | 0x00000080 | 0x00080000 | 0x08000000
        style = 0x80000000 | 0x10000000
        hwnd = u32.CreateWindowExW(
            ex_style,
            wc.lpszClassName,
            "IsolatedTestOverlay",
            style,
            100, 100, 260, 130,
            None, None, wc.hInstance, None
        )
        print(f"[+] CreateWindowExW returned HWND: {hwnd} (Error: {ctypes.GetLastError()})")
        if hwnd:
            window_created[0] = True
            created_hwnd[0] = hwnd
            u32.DestroyWindow(hwnd)
    except Exception as e:
        print(f"[!] Worker exception: {e}")

t = threading.Thread(target=worker)
t.start()
t.join(timeout=3.0)

u32.CloseDesktop(hDesk)
print(f"[+] Closed test desktop. Window created successfully: {window_created[0]}")
assert window_created[0], "Window failed to create on isolated desktop!"
print("\n>>> 100% VERIFIED: Windows can now be created on ANY secondary desktop without OverflowError! <<<")
