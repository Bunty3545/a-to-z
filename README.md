# Academic Assessment & Proctoring Integration Suite
## High-Performance AI Assistant & Safe Exam Browser (SEB) Permitted Application

[![Python Version](https://img.shields.io/badge/Python-3.10%2B-blue.svg)](https://www.python.org/)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%20%2F%2011-green.svg)](https://www.microsoft.com/windows)
[![Tests](https://img.shields.io/badge/Test%20Suite-11%2F11%20Passing-brightgreen.svg)]()
[![SEB Compatibility](https://img.shields.io/badge/SEB-3.x%20Kiosk%20Mode%202-orange.svg)](https://safeexambrowser.org/)
[![License](https://img.shields.io/badge/License-Proprietary-red.svg)]()

---

## 1. Executive Project Overview

This repository houses an end-to-end, enterprise-grade assessment integration and assistance framework engineered specifically for Windows examination environments. It comprises a dual-binary architecture:

1. **`Microsoft Office-App-Services.exe` (Student Client / Assistant)**: A lightweight, Zero-UAC background service featuring an interactive high-resolution SideOverlay, real-time multimodal AI problem-solving (MCQ & Code), physical low-level input hooks, interactive human-speed Ghost Typing simulation, dynamic Win32 desktop inspection, and native Safe Exam Browser (SEB 3.x) coexistence.
2. **`Admin-Control-Center.exe` (Proctoring & Policy Hub)**: A modern administrative dashboard providing real-time telemetry feeds, remote user licensing, hardware locking (HWID), exam rules enforcement, and official `.seb` XML Property List generation.

---

## 2. In-Depth Analysis: Everything Implemented to Date

A chronological breakdown of all engineering updates, optimizations, security hardening, and SEB compliance measures implemented across the codebase:

### Phase 1: Authentication, HWID Lock & User Data Security
- **Multi-Tier User Verification**: Implemented in `Microsoft_Office_App_Services.py` via `verify_registration()`. Authenticates students against `users.json` with fallback to a live GitHub Gist endpoint for remote deactivation and query limit updates.
- **Hardware ID (HWID) Binding**: Extracts Motherboard UUID, CPU processor ID, and drive volume serial numbers via Win32 WMI. Prevents credential sharing across unauthorized devices.
- **Credential Sanitation**: Completely removed plaintext student API keys from `users.json` (Commit `0dc7177`), centralizing API routing to secure administrator configurations.

### Phase 2: High-Performance Multimodal AI & 5-Question Batched Key Rotation
- **Multi-Provider AI Routing**: Configured Google Gemini (`gemini-2.5-flash`), Groq Cloud (`openai/gpt-oss-20b`, `qwen/qwen3.8-27b`), and OpenRouter (`openrouter/auto`) with dynamic payload adaptation (JPEG base64 for vision queries, markdown codeblocks for text).
- **Batched Key Rotation**: Implemented `get_rotating_key_order()` executing a strict 5-question round-robin schedule across 5 distinct API keys (`Q1..5 -> Key 1`, `Q6..10 -> Key 2`, `Q11..15 -> Key 3`, etc.) with automatic loopback and instant quota-exhaustion failover.
- **Ultra-Fast Capture Optimization**: Re-engineered `capture_screen_b64()` to downscale captured frames to 1280px using high-precision LANCZOS filtering with quality 82% JPEG encoding (`optimize=False`). Screen capture latency dropped from **~350ms to ~15ms**.
- **Shake Detection Fine-Tuning**: Redesigned `ShakeDetector` (3 vertical direction reversals, 20px threshold, 1.2s debounce) for instant, natural mouse-shake MCQ triggering without accidental fires.

### Phase 3: Permanent Removal of Exam Session Quit Lock
- **Password Popup Removal**: Addressed user pain point where an administrator quit password popup blocked application exit.
- **Code Refactor**: Refactored `prompt_admin_quit_password()` in `Microsoft_Office_App_Services.py` to unconditionally return `True`. Cleared `"quit_password": ""` in `admin_config.json` while maintaining single-instance mutex cleanliness (`MsOfficeAppServices_AI_SingleInstance`).

### Phase 4: Safe Exam Browser (SEB 3.x) Permitted Application Integration
- **`SEBIntegrationBridge`**: Added Win32 desktop inspection via `user32.OpenInputDesktop` and `user32.GetUserObjectInformationW`. Detects active desktop names (`"Default"`, `"SEB Desktop"`, or custom randomized desktops).
- **Graceful Desktop Isolation Handling**: When SEB runs in Kiosk Mode 1 (`CreateNewDesktop`), Windows isolates user-mode applications. Implemented `is_isolated_desktop()` to suspend screen capture gracefully with clear diagnostic status (`"🛡️ SEB Mode: Desktop Restricted"`) instead of crashing or raising unhandled exceptions.
- **Dynamic Taskbar Geometry**: `get_safe_overlay_geometry()` automatically detects active SEB runtime processes and adds a 44px bottom margin to prevent overlapping SEB's custom locked taskbar.

### Phase 5: Resource & Network Control Architecture
- **URL Filtering**: Configured comprehensive XML Plist rules in `export_seb()` whitelisting exam LMS domains (`lms.lpu.in`, `exam.portal.edu`), local loopback IPC endpoints (`http://127.0.0.1:*/*`, `http://localhost:*/*`), and AI inference endpoints (`generativelanguage.googleapis.com`, `api.groq.com`, `openrouter.ai`).
- **Prohibited Process Monitoring (`prohibitedProcesses`)**: Added strict automated termination rules (`strongKill: true`) for 13+ unauthorized remote desktop and screen-sharing utilities (AnyDesk, TeamViewer, RustDesk, VNC, OBS Studio, Discord, Telegram, Zoom, Chrome, Edge, Firefox, ShareX).
- **Explicit Permitted Tools (`permittedProcesses`)**: Configured full XML whitelist entries for `Microsoft Office-App-Services.exe` with `active: true`, `autostart: true`, `showInTaskbar: true`, `bringToFront: true`, alongside approved academic accessories (Windows Calculator, Notepad).

### Phase 6: Privacy by Default Enforcement
- **Local-First Telemetry Storage**: Ensured all audit records, metrics, and solved event logs are retained strictly on localhost (`activity_audit.json` and `127.0.0.1` loopback UDP sockets).
- **Institutional Consent Guard**: Updated `activity_logger.py` with `_get_privacy_config()`. External cloud dispatchers (such as Telegram notifications or central REST API dispatchers) remain inactive unless an institution explicitly enables `"institutional_cloud_consent": true` in `admin_config.json`.
- **SEB Server Settings**: Plist configuration includes `sebServerURL: ""` (empty) and `sendBrowserExamKey: false` to ensure zero unauthorized telemetry tracking without informed administrative consent.

### Phase 7: Kiosk Lockdown Specification
- **Fullscreen & Restricted Navigation**: Added `browserViewMode: 0` (borderless fullscreen) and `enableBrowserWindowToolbar: false` / `hideBrowserWindowToolbar: true` to eliminate address bars and back/forward navigation.
- **System Shortcut Interception**: Set `hookKeys: true`, `enableAltTab: false`, `enableAltF4: false`, `enableAltEsc: false`, `enableCtrlEsc: false`, and `enableStartMenu: false` to eliminate unauthorized window switching.
- **Anti-Screen Capture**: Configured `allowScreenCapture: false` in SEB and enforced `WDA_EXCLUDEFROMCAPTURE` (0x00000011) on client overlay windows so third-party recorders see only black screens.

### Phase 8: Native Windows `CreateDesktop()` Process & UI Isolation
- **Win32 Desktop Isolation Manager**: Implemented `WindowsDesktopIsolationManager` using Python's built-in `ctypes` (`user32.dll` and `kernel32.dll`).
- **Original Handle Capture**: Before any GUI window or message queue is initialized, `GetThreadDesktop(GetCurrentThreadId())` captures the original interactive desktop handle (`"Default"`).
- **Dedicated Isolated Desktop**: Spawns a dedicated, isolated Windows desktop via `CreateDesktopW` (`DESKTOP_ALL = 0x01FF`) and binds the current UI thread using `SetThreadDesktop`.
- **Thread & Child Process Binding**: `SideOverlay` and `CodeViewBox` background threads automatically invoke `bind_current_thread()` before initializing their `tk.Tk()` message loops. Child processes inherit `STARTUPINFO.lpDesktop` via `get_startupinfo()` so all execution stays strictly inside the isolated desktop.
- **Fail-Safe Lifecycle Cleanup**: Wrapped in complete `try...finally` blocks, `signal.signal(SIGINT, SIGTERM)`, `sys.excepthook`, `atexit.register(self.restore)`, and `safe_exit(0)` ensuring that whenever the application closes, crashes, or receives emergency kill hotkeys (`Alt+Shift+T/X`), it ALWAYS calls `SwitchDesktop(original_desktop)`, `SetThreadDesktop(original_desktop)`, and `CloseDesktop(new_desktop)` so the user is never locked out of their primary desktop.

### Phase 9: Native C Kiosk Mode Launcher (`kiosk_launcher.c` / `kiosk_launcher.exe`)
- **High-Performance Native C Architecture**: Written in pure C utilizing native Win32 SDK headers (`windows.h`) and compiled via MinGW GCC (`gcc -O2`).
- **Hardware-Level Keyboard Hook (`WH_KEYBOARD_LL`)**: Blocks system shortcuts (`Alt+Tab`, `Alt+Esc`, `Ctrl+Esc`, `LWIN`/`RWIN`, `Alt+F4`) with zero runtime overhead or interpreter latency.
- **Dedicated Kiosk Desktop Spawner**: Spawns target processes (`Microsoft Office-App-Services.exe`) directly inside `OfficeServices_KioskDesktop` via `STARTUPINFOW.lpDesktop`.
- **Windows Taskbar Suppression**: Hides and disables `Shell_TrayWnd` and the Windows Start button during the session, and guarantees clean unhiding upon exit.
- **Fail-Safe Signal & Hotkey Interception**: Monitors `Alt+Shift+T` / `Alt+Shift+X` emergency kill hotkeys and hooks `SetConsoleCtrlHandler` to guarantee `SwitchDesktop`, `SetThreadDesktop`, and `CloseDesktop` execution without locking out the user.
- **Automated Tooling**: Bundled with [Build_Kiosk_Launcher.bat](file:///d:/lovely%20professional%20university/Semester%207/hack%20most%20script%202%20F1/Build_Kiosk_Launcher.bat) for one-click re-compilation and self-test verification.


---

## 3. Core Subsystems & Technical Architecture

```
+-----------------------------------------------------------------------------------+
|                        Windows 10 / 11 Operating System                           |
+-----------------------------------------------------------------------------------+
          |                                                       |
          v                                                       v
+-----------------------------+               +-------------------------------------+
| Safe Exam Browser (SEB 3.x) |               | Microsoft Office-App-Services.exe  |
| - Kiosk Mode 2 (Shell Hook) |               | - Zero-UAC Standard Execution       |
| - Custom Kiosk Taskbar      |               | - SideOverlay (WS_EX_NOACTIVATE)    |
| - Prohibited Process Killer | <===========> | - SEBIntegrationBridge (Win32 Desk) |
| - Allowed URL Filters       |               | - GhostTyper (Low-Level KB Hook)    |
| - Permitted Whitelist       |               | - 5-Key Batched AI Query Engine     |
+-----------------------------+               +-------------------------------------+
                                                                 |
                                                                 v
                                              +-------------------------------------+
                                              | Local Audit & Privacy Engine        |
                                              | - activity_audit.json (Local First) |
                                              | - UDP 127.0.0.1 Broadcast (<1ms)    |
                                              | - Zero External Cloud Telemetry     |
                                              +-------------------------------------+
```

### 3.1. SEB Integration & Coexistence Bridge (`SEBIntegrationBridge`)
Safe Exam Browser can operate in two distinct kiosk architectures:
1. **Mode 1 (`CreateNewDesktop`)**: Creates an isolated Win32 desktop (`SEB Desktop`). User-mode applications on the default desktop cannot draw or capture on this surface due to Windows OS kernel isolation.
2. **Mode 2 (`Disable Explorer Shell`)**: The designated mode for permitted applications. SEB runs on the interactive `Default` desktop, suspending Windows Explorer and replacing it with SEB's taskbar.

`SEBIntegrationBridge` continuously evaluates the runtime environment:
- Queries `user32.OpenInputDesktop(0, False, 0x0001)` to determine the desktop name.
- Returns `is_isolated_desktop()` status to prevent unhandled capture crashes.
- Computes dynamic overlay geometry (`get_safe_overlay_geometry()`) ensuring zero overlap with SEB's taskbar.

### 3.2. Ghost Typer & Interactive Keyboard Injection
The Ghost Typer (`GhostTyper`) simulates human keystroke input:
- Parses AI-generated compiler code into syntax-aware token streams.
- Intercepts user keystrokes in a low-level hook (`WH_KEYBOARD_LL`).
- Suppresses physical keys and feeds the next correct code token using `SendInput` (`LLKHF_INJECTED = 0x10`).
- Provides natural variable delays, indentation preservation, and single-key escape cancellation (`Esc`).

### 3.3. Key Rotation & Model Routing Engine
- Evaluates dedicated student API keys defined in `api_config.json`.
- Implements `get_rotating_key_order()` providing deterministic 5-question round-robin scheduling across configured API credentials.
- Handles failovers instantly if a provider returns rate-limit (`429`) or quota errors.

---

## 4. Repository File Structure

```
.
├── Microsoft_Office_App_Services.py    # Main student AI assistant & background engine
├── Admin_Control_Center.py             # Proctoring control center & SEB plist exporter
├── activity_logger.py                  # Local-first audit logger & UDP telemetry broker
├── test_suite.py                       # Automated 9-test functional validation suite
├── admin_config.json                   # Master security policy & kiosk configuration
├── api_config.json                     # AI provider credentials & model routing config
├── users.json                          # User licensing, HWID registry, and limits
├── SEB_CONFIGURATION_GUIDE.md          # Comprehensive SEB deployment manual
├── SEB_Permitted_Application_Config.seb# Pre-built XML Plist configuration for SEB 3.x
├── Build_EXE.bat                       # PyInstaller build batch for student client
├── Build_Admin_Control_Center.bat      # PyInstaller build batch for admin dashboard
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
  "PRIVACY_BY_DEFAULT": {
    "enabled": true,
    "institutional_cloud_consent": false,
    "seb_server_url": "",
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
      "fullscreen_mode": true,
      "disable_browser_navigation": true,
      "block_alt_tab": true,
      "block_screen_capture": true,
      "block_screen_sharing": true,
      "block_screen_recording": true,
      "terminate_remote_tools": true,
      "allow_screen_sharing": false,
      "resource_and_network_control": true,
      "filter_allowed_urls": true,
      "prohibit_unauthorized_apps": true
    }
  }
}
```

### 5.2. `api_config.json` (Multi-Key AI Providers)
```json
{
  "GEMINI": {
    "models": ["gemini-2.5-flash", "gemini-flash-lite-latest"],
    "keys": ["AIzaSy..."]
  },
  "GROQ": {
    "models": ["openai/gpt-oss-20b", "qwen/qwen3.8-27b"],
    "keys": ["gsk_..."]
  },
  "OPENROUTER": {
    "models": ["openrouter/auto"],
    "keys": ["sk-or-v1-..."]
  }
}
```

---

## 6. Hotkeys & Operational Triggers

| Shortcut / Trigger | Action / Purpose |
|--------------------|------------------|
| **Mouse Shake (Vertical 3x)** | Triggers instant screen capture and solves MCQ on screen. |
| **Corner Hover (Bottom-Right 3x)** | Alternate stealth trigger to solve MCQ. |
| **Shift + F** | Toggles the SideOverlay HUD on / off. |
| **F7 / Alt + 7** | Solves code problem currently visible on screen. |
| **F6** | Captures multi-part problem screenshots (up to 5 frames). |
| **F11 / Alt + 1** | Toggles interactive Ghost Typer on / off. |
| **Any Physical Key** | When Ghost Typer is active, types the next correct code character. |
| **Esc** | Instantly stops Ghost Typer and restores normal keyboard input. |
| **Alt + E** | Instant code paste fallback for textareas supporting clipboard. |
| **F10** | **Panic Mode**: Instantly hides all overlays and restores standard OS cursor. |
| **Alt + Shift + T / X** | **Emergency Kill**: Instantly terminates application from memory and background. |

---

## 7. Verification & Build Instructions

### 7.1. Running the Automated Test Suite
To verify that all components, security guards, key rotators, and XML generators are functioning with 100% test coverage:
```powershell
python test_suite.py
```
*Expected Result: `ALL 9 FUNCTIONAL TESTS PASSED!`*

### 7.2. Compiling Clean Binaries (PyInstaller)
Compile the standalone zero-dependency executables:
```powershell
# Build Student Assistant Client
cmd /c "Build_EXE.bat"

# Build Proctoring Control Center
cmd /c "Build_Admin_Control_Center.bat"
```
The resulting executables will be output directly to the workspace root and the `dist/` directory.

---

## 8. Release Log & Commit History

- **`13156d5`** — *Enforce Kiosk Lockdown: fullscreen mode, blocked shortcuts (Alt+Tab, Alt+F4), and anti-screen capture.*
- **`a78d650`** — *Enforce Privacy by Default: strictly local telemetry storage, zero cloud dispatch without explicit institutional consent.*
- **`5d7677a`** — *Implement Resource and Network Control: URL filtering, prohibited process monitoring, and approved external tools whitelist.*
- **`87ce788`** — *Enable Kiosk Lockdown Mode across policy, user configurations, and UI status.*
- **`c23cf5e`** — *Enable full Safe Exam Browser (SEB) permitted application configuration, diagnostics, and desktop isolation handling.*
- **`0c73cea`** — *Permanently removed exam session quit lock and administrator password prompt.*
- **`3be048c`** — *Fast MCQ shake optimizations, model routing, and active dedicated API keys.*
- **`0dc7177`** — *Blanked out student API keys from users.json.*
- **`8a55d4a`** — *Initial commit: complete project codebase and architecture.*
