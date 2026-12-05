# ArnavOS

**ArnavOS** (`1.0.0-release`) is a custom, Windows NT-compatible operating system built on top of the open-source ReactOS codebase by **Arnav Khari** (`Copyright 2026 Arnav Khari`), combining a **Windows 12-inspired UI** with **native OS-level AI integration**.

- **Version**: `1.0.0-release`
- **Publisher / Author**: Arnav Khari
- **ISO Volume Label**: `ARNAVOS`
- **Default DLL Target**: `0x600` (Windows NT 6.0 / `.exe` & `.msi` compatibility)
- **License**: GNU GPL 2.0 (see [COPYING](COPYING))

---

## Key Features

### 1. Modern Windows 12-Inspired UI & Branding
- **Dual Visual Styles (`media/themes/`)**:
  - **ArnavOS Frosted Light** (`media/themes/ArnavOS_Frosted_Light`, default)
  - **ArnavOS Dark Horizon** (`media/themes/ArnavOS_Dark_Horizon`)
- **Floating Pill Taskbar (`base/shell/explorer/traywnd.cpp`)**: Centered, detached pill dock with `16px` rounded corners and `HKCU\Software\ArnavOS\Shell\FloatingDockMode` toggle.
- **Spotlight Wallpapers (`modules/wallpapers/`)**: 12 bundled `1920x1080` wallpapers (`ArnavOS_Wallpaper_01.bmp` – `ArnavOS_Wallpaper_12.bmp`), defaulting to `ArnavOS_Wallpaper_01.bmp`.
- **Dark Horizon Boot, Setup & Logon**:
  - Rebranded FreeLoader menu (`boot/bootdata/bootcd.ini`) and kernel boot logo (`ntoskrnl/inbv/logo.h`, `ntoskrnl/inbv/resources/logo.bmp`).
  - Pitch-black & bright-cyan Stage 1 text-mode setup (`base/setup/usetup/`) and rebranded GUI setup (`base/setup/reactos/`, `base/setup/welcome/`).
  - Centered frosted card logon & lock screen with live clock (`base/system/logonui/NT5design.c`).
  - Dark Horizon crash screen (`ntoskrnl/ke/bug.c`).

### 2. Native AI Integration (`ArnavAI` + Ollama)
- **`aisvc.exe` (`base/services/aisvc/`)**: Native NT service listening on `\\.\pipe\ArnavAI` and forwarding prompts via WinHTTP to local Ollama (`http://localhost:11434/api/generate`), automatically selecting a model based on system RAM (`qwen2.5:1.5b`, `llama3.2:3b`, or `llama3.1:8b`).
- **`aiapi.dll` (`dll/win32/aiapi/`, `sdk/include/reactos/aiapi.h`)**: Shared Win32 DLL exporting `AiQuery`, `AiSummarize`, `AiExecuteIntent`, and `AiGetStatus`.
- **`arnav_ai.exe` (`base/applications/arnav_ai/`)**: Global Copilot overlay toggled via `Win + Space`.
- **AI-Powered Terminal (`base/shell/cmd/cmd.c`)**: Prefix any natural-language query with `? ` to query `ArnavAI` directly from `cmd.exe`.
- **First-Boot Ollama Setup (`boot/bootdata/arnav_ai_setup.cmd`)**: Registered under `RunOnce` in `boot/bootdata/hivedef.inf` to detect RAM and configure Ollama.

### 3. Built-in Apps & Utilities (`base/applications/`)
- **ArnavOS Settings (`arnavsettings`)**: Unified settings UI for System & About, Network & Wi-Fi (`WlanSvc` / `ncpa.cpl`), Themes & Spotlight Wallpapers, and ArnavAI/Ollama status.
- **ArnavWidgets (`arnavwidgets`)**: Live clock, RAM monitor, and Spotlight wallpaper switcher.
- **ArnavDropzone (`arnavdropzone`)**: Drag-and-drop file shelf utility.
- **ArnavStore (`rapps`)**: App manager for `.exe` / `.msi` software installation.
- **Core Utilities**: `cmdutils`, `calc`, `control`, `dxdiag`, `mspaint`, `notepad`, `regedit`, `taskmgr`, `winver`.

---

## Building from Source

1. Install **RosBE (ReactOS Build Environment)** or **Visual Studio 2019+ (MSVC) + CMake + Ninja** (see [INSTALL](INSTALL)).
2. Configure the build from a RosBE or VS Developer Command Prompt (ideally from a path outside OneDrive without spaces):
   ```cmd
   configure.cmd
   ```
3. Build the bootable ISO:
   ```cmd
   ninja bootcd
   ```
4. Test `bootcd.iso` inside a virtual machine (**VirtualBox**, **QEMU**, or **VMware**) rather than bare metal with important data.
