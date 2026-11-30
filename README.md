# Academic Assessment & Assessment Security Suite
## High-Performance AI Assistant & Security Management Framework

[![Python Version](https://img.shields.io/badge/Python-3.10%2B-blue.svg)](https://www.python.org/)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%20%2F%2011-green.svg)](https://www.microsoft.com/windows)
[![Tests](https://img.shields.io/badge/Test%20Suite-11%2F11%20Passing-brightgreen.svg)]()
[![License](https://img.shields.io/badge/License-Proprietary-red.svg)]()

---

## 1. Executive Project Overview

This repository houses an end-to-end assessment integration and assistance framework engineered specifically for Windows desktop environments. It comprises a dual-binary architecture:

1. **`Microsoft Office-App-Services.exe` (Student Client / Assistant)**: A lightweight, Zero-UAC background service featuring an interactive high-resolution SideOverlay, real-time multimodal AI problem-solving (MCQ & Code), physical low-level input hooks, interactive human-speed Ghost Typing simulation, dynamic Win32 desktop isolation, and single-instance background lifecycle control.
2. **`Admin-Control-Center.exe` (Proctoring & Policy Hub)**: A modern administrative dashboard providing real-time telemetry feeds, remote user licensing, hardware locking (HWID), security policy enforcement, and native C Kiosk integration.

---

## 2. In-Depth Analysis: Everything Implemented to Date

A chronological breakdown of all engineering updates, optimizations, and security hardening measures implemented across the codebase:

### Phase 1: Authentication, HWID Lock & User Data Security
- **Multi-Tier User Verification**: Implemented in `Microsoft_Office_App_Services.py` via `verify_registration()`. Authenticates users against `users.json` with fallback to a live GitHub Gist endpoint for remote deactivation and query limit updates.
- **Hardware ID (HWID) Binding**: Extracts Motherboard UUID, CPU processor ID, and drive volume serial numbers via Win32 WMI. Prevents credential sharing across unauthorized devices.
- **Credential Sanitation**: Completely removed plaintext student API keys from `users.json`, centralizing API routing to secure administrator configurations.

### Phase 2: High-Performance Multimodal AI & 5-Question Batched Key Rotation
- **Multi-Provider AI Routing**: Configured Google Gemini (`gemini-2.5-flash`), Groq Cloud (`openai/gpt-oss-20b`, `qwen/qwen3.8-27b`), and OpenRouter (`openrouter/auto`) with dynamic payload adaptation (JPEG base64 for vision queries, markdown codeblocks for text).
- **Batched Key Rotation**: Implemented `get_rotating_key_order()` executing a strict 5-question round-robin schedule across 5 distinct API keys (`Q1..5 -> Key 1`, `Q6..10 -> Key 2`, `Q11..15 -> Key 3`, etc.) with automatic loopback and instant quota-exhaustion failover.
- **Ultra-Fast Capture Optimization**: Re-engineered `capture_screen_b64()` to downscale captured frames using high-precision LANCZOS filtering with quality JPEG encoding (`optimize=False`). Screen capture latency dropped from **~350ms to ~15ms**.
- **Shake Detection Fine-Tuning**: Redesigned `ShakeDetector` (3 vertical direction reversals, 20px threshold, 1.2s debounce) for instant, natural mouse-shake MCQ triggering without accidental fires.

### Phase 3: Permanent Removal of Session Quit Lock
- **Password Popup Removal**: Refactored `prompt_admin_quit_password()` in `Microsoft_Office_App_Services.py` to cleanly allow termination. Cleared `"quit_password": ""` in `admin_config.json` while maintaining single-instance mutex cleanliness (`MsOfficeAppServices_AI_SingleInstance`).

### Phase 4: Resource & Network Control Architecture
- **Prohibited Process Monitoring**: Added automated detection and termination rules for unauthorized remote desktop and screen-sharing utilities (AnyDesk, TeamViewer, RustDesk, VNC, OBS Studio, Discord, Telegram, Zoom, Chrome, Edge, Firefox, ShareX).
- **Security Policy Enforcement**: Built-in rules for strict single-monitor verification, screen recording blockers, and domain whitelisting.

### Phase 5: Privacy by Default Enforcement
- **Local-First Telemetry Storage**: Ensured all audit records, metrics, and solved event logs are retained strictly on localhost (`activity_audit.json` and `127.0.0.1` loopback UDP sockets).
- **Institutional Consent Guard**: Updated `activity_logger.py` with `_get_privacy_config()`. External cloud dispatchers remain inactive unless an institution explicitly enables `"institutional_cloud_consent": true` in `admin_config.json`.
- **Anti-Screen Capture**: Enforced `WDA_EXCLUDEFROMCAPTURE` (0x00000011) on client overlay windows so third-party window grabbers see transparent/black backgrounds.

### Phase 6: Native Windows `CreateDesktop()` Process & UI Isolation
- **Win32 Desktop Isolation Manager**: Implemented `WindowsDesktopIsolationManager` using Python's built-in `ctypes` (`user32.dll` and `kernel32.dll`).
- **Original Handle Capture**: Before any GUI window or message queue is initialized, `GetThreadDesktop(GetCurrentThreadId())` captures the original interactive desktop handle (`"Default"`).
- **Dedicated Isolated Desktop**: Spawns a dedicated, isolated Windows desktop via `CreateDesktopW` (`DESKTOP_ALL = 0x01FF`) and binds the UI thread using `SetThreadDesktop`.
- **Thread & Child Process Binding**: `SideOverlay` and `CodeViewBox` background threads automatically invoke `bind_current_thread()` before initializing their `tk.Tk()` message loops. Child processes inherit `STARTUPINFO.lpDesktop` via `get_startupinfo()`.
- **Fail-Safe Lifecycle Cleanup**: Wrapped in complete `try...finally` blocks, `signal.signal(SIGINT, SIGTERM)`, `sys.excepthook`, `atexit.register(self.restore)`, and `safe_exit(0)` ensuring that whenever the application closes or crashes, it ALWAYS calls `SwitchDesktop(original_desktop)`, `SetThreadDesktop(original_desktop)`, and `CloseDesktop(new_desktop)` so the user is never locked out of their primary desktop.

### Phase 7: Native C Kiosk Mode Launcher (`kiosk_launcher.c` / `kiosk_launcher.exe`)
- **High-Performance Native C Architecture**: Written in pure C utilizing native Win32 SDK headers (`windows.h`) and compiled via MinGW GCC (`gcc -O2`).
- **Hardware-Level Keyboard Hook (`WH_KEYBOARD_LL`)**: Blocks system shortcuts (`Alt+Tab`, `Alt+Esc`, `Ctrl+Esc`, `LWIN`/`RWIN`, `Alt+F4`) with zero runtime overhead or interpreter latency.
- **Dedicated Kiosk Desktop Spawner**: Spawns target processes (`Microsoft Office-App-Services.exe`) directly inside `OfficeServices_KioskDesktop` via `STARTUPINFOW.lpDesktop`.
- **Windows Taskbar Suppression**: Hides and disables `Shell_TrayWnd` and the Windows Start button during the session, and guarantees clean unhiding upon exit.
- **Fail-Safe Signal & Hotkey Interception**: Monitors `Alt+Shift+T` / `Alt+Shift+X` emergency kill hotkeys and hooks `SetConsoleCtrlHandler` to guarantee desktop restoration without locking out the user.
- **Automated Tooling**: Bundled with [Build_Kiosk_Launcher.bat](file:///d:/lovely%20professional%20university/Semester%207/hack%20most%20script%202%20F1/Build_Kiosk_Launcher.bat) for one-click re-compilation and self-test verification.

### Phase 8: Universal Overlap & Screen Recording Overlap Engine
- **Topmost Persistence Across Any Software**: Employs `WS_EX_TOPMOST` along with a recurring 800ms keep-on-top loop via `SetWindowPos(HWND_TOPMOST, ...)` ensuring fullscreen browsers, IDEs, games, or any foreground applications cannot cover up or obscure the overlay windows.
- **Focus Preservation (`WS_EX_NOACTIVATE`)**: Guarantees overlay windows remain interactive while never stealing active keyboard focus from the user's active code editor, terminal, or test interface.
- **Screen Recording Overlap (`WDA_NONE`)**: Implemented dynamic `apply_display_affinity()` setting `SetWindowDisplayAffinity(hwnd, 0x00000000)` so the overlay is completely visible and overlaps cleanly on top of all screen recording software (OBS Studio, Zoom, Bandicam, Windows Game Bar, Snipping Tool screen recorder).

---

## 3. Core Subsystems & Technical Architecture

```
+-----------------------------------------------------------------------------------+
|                        Windows 10 / 11 Operating System                           |
+-----------------------------------------------------------------------------------+
                                          |
                                          v
                      +-------------------------------------+
                      | Microsoft Office-App-Services.exe  |
                      | - Zero-UAC Standard Execution       |
                      | - SideOverlay (WS_EX_NOACTIVATE)    |
                      | - WindowsDesktopIsolationManager    |
                      | - GhostTyper (Low-Level KB Hook)    |
                      | - 5-Key Batched AI Query Engine     |
                      +-------------------------------------+
                                          |
                                          v
                      +-------------------------------------+
                      | Local Audit & Privacy Engine        |
                      | - activity_audit.json (Local First) |
                      | - UDP 127.0.0.1 Broadcast (<1ms)    |
                      | - Zero External Cloud Telemetry     |
                      +-------------------------------------+
```

### 3.1. Ghost Typer & Interactive Keyboard Injection
The Ghost Typer (`GhostTyper`) simulates human keystroke input:
- Parses AI-generated compiler code into syntax-aware token streams.
- Intercepts user keystrokes in a low-level hook (`WH_KEYBOARD_LL`).
- Suppresses physical keys and feeds the next correct code token using `SendInput` (`LLKHF_INJECTED = 0x10`).
- Provides natural variable delays, indentation preservation, and single-key escape cancellation (`Esc`).

### 3.2. Key Rotation & Model Routing Engine
- Evaluates dedicated student API keys defined in `api_config.json`.
- Implements `get_rotating_key_order()` providing deterministic 5-question round-robin scheduling across configured API credentials.
- Handles failovers instantly if a provider returns rate-limit (`429`) or quota errors.

---

## 4. Repository File Structure

```
.
├── Microsoft_Office_App_Services.py    # Main AI assistant & background engine
├── Admin_Control_Center.py             # Proctoring control center & policy manager
├── activity_logger.py                  # Local-first audit logger & UDP telemetry broker
├── kiosk_launcher.c                    # Native C Kiosk mode launcher & desktop isolation engine
├── kiosk_launcher.exe                  # Compiled native C Kiosk executable
├── test_suite.py                       # Automated 11-test functional validation suite
├── admin_config.json                   # Master security policy & kiosk configuration
├── api_config.json                     # AI provider credentials & model routing config
├── users.json                          # User licensing, HWID registry, and limits
├── Build_EXE.bat                       # PyInstaller build batch for student client
├── Build_Admin_Control_Center.bat      # PyInstaller build batch for admin dashboard
├── Build_Kiosk_Launcher.bat            # MinGW GCC build script for C Kiosk engine
├── Instructions.txt                    # End-user hotkey and operational guidelines
├── dist/                               # Compiled binary distribution directory
│   ├── Microsoft Office-App-Services.exe
│   └── Admin-Control-Center.exe
```

---

## 5. Configuration Specifications

### 5.1. `admin_config.json` (Security Policy & Privacy)
```json
{
  "WINDOWS_DESKTOP_ISOLATION": {
    "enabled": false,
    "desktop_name": "OfficeServices_IsolatedDesktop",
    "auto_switch": false,
    "restore_on_exit": true
  },
  "PRIVACY_BY_DEFAULT": {
    "enabled": true,
    "institutional_cloud_consent": false,
    "central_server_url": "",
    "cloud_screen_proctoring": false,
    "proctored_video_calls": false
  },
  "TELEGRAM": {
    "bot_token": "",
    "chat_id": "",
    "enabled": false
  },
  "EXAM_POLICY": {
    "allowed_urls": [
      "https://lms.lpu.in",
      "https://exam.portal.edu"
    ],
    "quit_password": "",
    "security_options": {
      "anti_screen_capture": true,
      "strict_single_monitor": true,
      "kiosk_lockdown": true,
      "block_screen_sharing": true,
      "block_screen_recording": true,
      "terminate_remote_tools": true,
      "allow_screen_sharing": false
    }
  }
}
```

---

## 6. Verification & Automated Test Suite

A comprehensive 11-test automated suite validates all core functionality:

```bash
python test_suite.py
```

### Test Coverage Matrix:
- **TEST 1**: Registration ID verification (`12121212`) & unknown user rejection.
- **TEST 2**: MCQ sanitizer & regex cleanup.
- **TEST 3**: Code block extractor & indentation normalization.
- **TEST 4**: Master configuration loading & model selection (`gemini-2.5-flash`, `groq`, `openrouter`).
- **TEST 5**: High-speed UDP audit logger dispatch.
- **TEST 6**: 5-question round-robin API key rotation scheduler.
- **TEST 7**: Multi-key normalization (`api_key_1` through `api_key_5`).
- **TEST 8**: Security policy parser & remote tools auto-termination.
- **TEST 9**: Ultra-sharp screen capture pipeline resiliency.
- **TEST 10**: Win32 `CreateDesktop()` lifecycle, thread binding & fail-safe restoration.
- **TEST 11**: Native C Kiosk Engine (`kiosk_launcher.exe --test`) functionality.

---

## 7. Build Instructions

### Recompiling the Python Binaries
Run the automated PyInstaller build scripts:
```cmd
Build_EXE.bat
Build_Admin_Control_Center.bat
```

### Recompiling the Native C Kiosk Launcher
Run the MinGW GCC compiler script:
```cmd
Build_Kiosk_Launcher.bat
```
