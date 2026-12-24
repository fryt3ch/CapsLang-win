<h1 align="center">
  CapsLang
</h1>

<p align="center">
  <img src="https://img.shields.io/badge/C++-17-00599C?style=flat-square&logo=cplusplus" alt="C++17" />
  <img src="https://img.shields.io/badge/Windows-✓-0078D6?style=flat-square&logo=windows" alt="Windows" />
  <img src="https://img.shields.io/badge/License-MIT-yellow?style=flat-square" alt="License: MIT" />
</p>

<p align="center">
  <b>CapsLock → Language Switch.</b><br/>
Remaps CapsLock to keyboard layout toggle via a low-level keyboard hook.<br/>
No config file, no tray icon, no dependencies. Runs entirely in the background.
</p>

<p align="center">
  <b>Windows only.</b> Windows 10 / 11.
</p>

---

## How It Works

Installs a global `WH_KEYBOARD_LL` hook using the plain Win32 API.

The hook only classifies key events; the language switch is deferred to the message loop via a thread message, keeping the hook fast (Windows may silently remove a slow low-level hook). Switching posts `WM_INPUTLANGCHANGEREQUEST` to the focused window, so it does not depend on the `Win+Space` hotkey.

**Two modes:**

| Mode | Behavior |
|------|----------|
| **Long-press** (default, 300ms) | Tap CapsLock → switch to the next input language. Hold CapsLock (300ms) → real CapsLock toggle. |
| **Legacy** (`0` as arg) | CapsLock always switches language instantly. Press **Shift + CapsLock** for normal CapsLock toggle (passthrough). |

A named mutex prevents multiple instances. Holding CapsLock in legacy mode switches the language only once per press.

## Command Line

```
CapsLang-x64.exe [timeout_ms]
```

| Arg | Values | Default | Description |
|-----|--------|---------|-------------|
| `timeout_ms` | number ≥ 0 | `300` | Long-press threshold. `0` = legacy (no long-press) |

**Examples:**

```powershell
CapsLang-x64.exe                    # 300ms (default)
CapsLang-x64.exe 500                # 500ms
CapsLang-x64.exe 0                  # legacy mode
```

## Download

Pre-built executables are available in [Releases](https://github.com/fryt3ch/CapsLang-win/releases).

| File | Architecture |
|------|-------------|
| `CapsLang-x64.exe` | Intel / AMD 64-bit (most common) |
| `CapsLang-x86.exe` | 32-bit (legacy systems) |
| `CapsLang-arm64.exe` | Windows on ARM |

The C++ runtime is linked statically, so no VC++ Redistributable is needed. Download the file for your architecture and run it.

## Building from Source

### Prerequisites

- Visual Studio (or Build Tools) with the **Desktop development with C++** workload
- CMake 3.20+

### Build

```powershell
cmake -S . -B build -A x64          # or: -A Win32, -A ARM64 (needs ARM64 build tools)
cmake --build build --config Release
```

The executable is written to `build\Release\CapsLang.exe`. Use a separate build folder for each architecture.

### Releases

Every push to `main`/`master` and every pull request is built by GitHub Actions for x64, x86 and ARM64. Pushing a `v*` tag also publishes a release:

```powershell
git tag v1.0.0
git push origin v1.0.0
```

## Auto-start via Task Scheduler

Run the tool automatically when you log in.

### Manual (GUI)

1. Open **Task Scheduler** → **Create Task**
2. **General** tab: check *Run with highest privileges*
3. **Triggers** tab: **New** → *Begin the task:* `At logon` → *Specific user* (your account)
4. **Actions** tab: **New** → *Action:* `Start a program` → *Program:* full path to the exe → *Add arguments (optional):* e.g. `500` or `0`
5. **Settings** tab: uncheck *Stop the task if it runs longer than* (otherwise the process will be killed after 3 days by default)
6. **Conditions** tab: uncheck everything
7. OK to save

### PowerShell

```powershell
$exePath = "C:\Path\To\CapsLang-x64.exe"
$arguments = ""                    # e.g. "500" or "0"

$action = New-ScheduledTaskAction -Execute $exePath
if ($arguments) { $action.Arguments = $arguments }
$trigger = New-ScheduledTaskTrigger -AtLogOn -User $env:USERNAME
$principal = New-ScheduledTaskPrincipal -UserId $env:USERNAME -LogonType Interactive -RunLevel Highest
$settings = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit ([TimeSpan]0)

Register-ScheduledTask -TaskName CapsLang -Action $action -Trigger $trigger -Principal $principal -Settings $settings -Force
```

Run it in an elevated PowerShell and replace the path with the actual absolute path to your executable.

## Stopping / Removing

```powershell
# Kill the process
Stop-Process -Name CapsLang* -Force

# Remove from autostart
Unregister-ScheduledTask -TaskName CapsLang -Confirm:$false
```