<div align="center">

# wgccli (`wgc-cli`)

**Ultra-Lightweight (~185 KB) Native Windows Graphics Capture CLI, Named-Pipe IPC Server & MCP Server for AI Agents**

[![Release](https://img.shields.io/github/v/release/vusiif/wgc-cli?color=blue)](https://github.com/vusiif/wgc-cli/releases)
[![Downloads](https://img.shields.io/github/downloads/vusiif/wgc-cli/total?color=brightgreen)](https://github.com/vusiif/wgc-cli/releases)
[![License: GPL-3.0-or-later](https://img.shields.io/badge/License-GPLv3%2B-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%201903%2B%20%7C%2011-0078D6.svg)](https://github.com/vusiif/wgc-cli/releases)
[![Language](https://img.shields.io/badge/C%2B%2B20-WinRT%20%2F%20D3D11%20%2F%20WIC-orange.svg)](CMakeLists.txt)
[![Binary Size](https://img.shields.io/badge/Binary-~185%20KB%20Zero%20Deps-success.svg)](https://github.com/vusiif/wgc-cli/releases)
[![MCP Compatible](https://img.shields.io/badge/MCP-2024--11--05-brightgreen.svg)](https://modelcontextprotocol.io)
[![Glama MCP Server](https://glama.ai/mcp/servers/vusiif/wgc-cli/badges/score.svg)](https://glama.ai/mcp/servers/vusiif/wgc-cli)

**[English](README.md)** | **[简体中文](README_zh.md)**

<br/>

<img src="https://raw.githubusercontent.com/vusiif/wgc-cli/master/assets/demo.png" alt="wgccli demo: deterministic Windows Graphics Capture window capture with structured JSON output" width="820" />

</div>

---

`wgccli` is a **~185 KB, zero-dependency** native Windows command-line screenshot tool built directly on **Windows.Graphics.Capture (WGC)**, D3D11, and WIC in C++20/WinRT.

Designed specifically for **AI/Agent GUI workflows** and automation scripts, it captures any desktop window deterministically by **title, HWND, PID, process name, or Win32 class name** — without stealing active focus, touching the clipboard, or requiring a runtime. It also includes **named-pipe Server/Client IPC** for cross-session agents (SSH / background services), a built-in **MCP stdio server** (`--mcp-stdio`), and a plug-and-play [`SKILL.md`](SKILL.md).

---

## ⚡ Quick Start (30 Seconds)

```powershell
# 1. Verify Windows WGC / D3D11 environment
wgccli.exe --doctor --json

# 2. List all visible top-level windows as structured JSON
wgccli.exe --list --json

# 3. Capture a window by title (case-insensitive substring match)
wgccli.exe --title "Notepad" --out C:\Screenshots --json

# 4. Capture a specific app window and downscale to 1280px JPEG (saves VLM tokens)
wgccli.exe --process chrome.exe --title "ChatGPT" --max-width 1280 --format jpg --out C:\Screenshots --json

# 5. Start the built-in MCP stdio server (Claude Code, Cursor, Codex, etc.)
wgccli.exe --mcp-stdio
```

---

## 📦 Download & Install

### Option 1: Package Managers (Recommended)

```powershell
# WinGet (Windows — built-in package manager)
winget install vusiif.wgc-cli

# Scoop (Windows)
scoop bucket add vusiif https://github.com/vusiif/scoop-bucket
scoop install vusiif/wgc-cli
```

### Option 2: Direct Download

Grab the standalone `wgccli.exe` (~185 KB) and `SHA256SUMS.txt` from [**GitHub Releases**](https://github.com/vusiif/wgc-cli/releases) — no installer, no DLLs, no runtime needed.

```powershell
# Download latest wgccli.exe and place on PATH
New-Item -ItemType Directory -Force "$HOME\bin" | Out-Null
Invoke-WebRequest "https://github.com/vusiif/wgc-cli/releases/latest/download/wgccli.exe" -OutFile "$HOME\bin\wgccli.exe"
& "$HOME\bin\wgccli.exe" --doctor
```

**System Requirements**: Windows 10 version 1903 (build 18362) or later with a D3D11-capable GPU.

---

## 🌟 Why `wgccli`?

| Capability | Highlights |
|---|---|
| **Ultra-Tiny & Zero Dependencies** | ~185 KB native C++20/WinRT binary linking only built-in Windows libraries (`d3d11`, `dxgi`, `windowsapp`, `windowscodecs`). Instant startup, no clipboard side effects, no GUI popups. |
| **Deterministic Window Targeting** | Composable selectors: `--title` (exact/prefix/contains ranked), `--hwnd` (hex/decimal), `--pid`, `--process`, `--class-name`, `--exact`, `--require-unique`, and automatic minimized-window restore (`--no-restore` to disable). |
| **Cross-Session Named-Pipe IPC** | Agents running inside SSH, WSL bridges, or Windows Services cannot access the interactive desktop directly. Run `wgccli.exe --server` once in the desktop session and call `wgccli.exe --client` from any session. |
| **Built-In MCP Server & Agent Skill** | Standards-compliant JSON-RPC 2.0 MCP stdio server (`--mcp-stdio`) with strict framing validation + ready-to-use [`SKILL.md`](SKILL.md) for Claude Code, Codex, Cursor, and custom agents. |
| **Built-In WIC Image Processing** | Fast PNG, JPEG, and BMP export with proportional `--max-width`, exact `--resize WxH`, and `--crop x,y,w,h` to minimize multimodal token usage. |
| **Rich Machine-Readable Diagnostics** | `--json` outputs matched window metadata (`hwnd`, `pid`, `className`, `state`), candidate lists, and structured errors with `stage`, `hresult`, `exitCode`, and actionable `suggestion`. |

### Choosing a Mode

| Mode | Command | Best For |
|---|---|---|
| **Direct CLI** | `wgccli.exe --title ... --out ...` | Local scripts, CI/UI checks, PowerShell automation in the interactive desktop session |
| **Server / Client IPC** | `wgccli.exe --server` + `--client` | AI agents running over SSH, background services, or isolated sessions |
| **MCP Stdio Server** | `wgccli.exe --mcp-stdio` | Plug-and-play integration with Claude Code, Cursor, Codex, and MCP clients |

---

## 🤖 MCP Stdio Server & AI Agent Skill

Listed on the [Glama MCP Server Directory](https://glama.ai/mcp/servers/vusiif/wgc-cli) (browse tools, check quality score, or test with [MCP Inspector](https://glama.ai/mcp/inspector)):

[![wgc-cli MCP server](https://glama.ai/mcp/servers/vusiif/wgc-cli/badges/card.svg)](https://glama.ai/mcp/servers/vusiif/wgc-cli)

### MCP Client Configuration

Add `wgccli` to your MCP client (`claude_desktop_config.json`, Cursor, Claude Code, Codex, etc.):

```json
{
  "mcpServers": {
    "wgccli": {
      "command": "wgccli.exe",
      "args": ["--mcp-stdio"]
    }
  }
}
```

### Exposed MCP Tools

| Tool | Required | Parameters | Description |
|---|---|---|---|
| **`list_windows`** | *(none)* | `include_minimized` (bool, default `true`) | List all visible top-level windows (`hwnd`, `pid`, `title`, `className`, `width`, `height`, `minimized`) |
| **`capture_window`** | `out` | `title`, `hwnd`, `pid`, `process`, `class_name`, `out`, `format` (`png`\|`jpg`\|`jpeg`\|`bmp`), `max_width`, `resize` (`WxH`), `crop` (`x,y,w,h`), `timeout_ms` (default `3000`), `exact` | Capture a window screenshot to `out` (directory or file path) |

### Ready-to-Use Agent Skill

This repository ships [`SKILL.md`](SKILL.md) for Claude Code, Codex, and other AI agents — complete with step-by-step capture workflows, session-isolation guidance, troubleshooting steps, and a PowerShell helper.

---

## 🔌 Server / Client Mode (Cross-Session IPC)

When an AI agent runs in a non-interactive session (SSH, scheduled task, or Windows service), Windows session isolation prevents direct GUI window capture. Named-pipe mode bridges that boundary cleanly:

```powershell
# 1. Start the server once in the user's interactive desktop session
wgccli.exe --server

# 2. Check server health from any session
wgccli.exe --health

# 3. Send JSON capture/list requests over the named pipe
wgccli.exe --client '{"action":"list"}'
wgccli.exe --client '{"action":"capture","title":"Notepad","out":"C:\\Temp"}'
wgccli.exe --client '{"action":"capture","process":"chrome.exe","out":"C:\\Temp"}'
```

Use `--pipe <name>` to customize the named pipe (default: `wgccli`).

---

## 🚀 CLI Reference

<details>
<summary><b>Click to expand all CLI parameters</b></summary>

### Selectors (at least one required for capture)

| Parameter | Description |
|---|---|
| `--title <text>` | Match window by title (partial, case-insensitive; mutually exclusive with `--hwnd`) |
| `--hwnd <hex\|dec>` | Capture by exact window handle (e.g. `0x00123456` or decimal) |
| `--pid <pid>` | Filter/capture by owning process ID |
| `--process <exe>` | Filter/capture by process executable name (e.g. `chrome.exe`) |
| `--class-name <name>` | Filter/capture by Win32 window class name |
| `--list` | List candidate windows and exit |
| `--exact` | Require exact title match (case-insensitive) |
| `--include-minimized` | Include minimized windows in `--list` (default: enabled) |

### Output & Image Processing

| Parameter | Description |
|---|---|
| `--out <dir-or-file>` | Output directory or full file path |
| `--json` | Emit structured JSON output |
| `--format <png\|jpg\|jpeg\|bmp>` | Output format (takes precedence over file extension; defaults to `png`) |
| `--max-width <n>` | Downscale proportionally to max width in pixels |
| `--resize <WxH>` | Resize to exact dimensions (e.g. `1024x768`) |
| `--crop <x,y,w,h>` | Crop sub-region after capture |

### Behavior, IPC & Diagnostics

| Parameter | Description |
|---|---|
| `--timeout-ms <n>` | First-frame WGC wait timeout in ms (default: `3000`) |
| `--delay-ms <n>` | Delay in ms before capture |
| `--restore` / `--no-restore` | Restore minimized windows before capture (default: restore enabled) |
| `--require-unique` | Fail with exit code `3` if more than one window matches |
| `--server` | Start named-pipe IPC server |
| `--client <json>` | Send a JSON request to the running pipe server |
| `--health` | Ping the running pipe server and exit |
| `--mcp-stdio` | Start MCP JSON-RPC 2.0 stdio server |
| `--pipe <name>` | Custom named pipe name (default: `wgccli`) |
| `--doctor` | Run WGC / D3D11 / session diagnostics |
| `-h`, `--help` | Print help |
| `--version` | Print version |

</details>

### Title Matching Priority

1. Exact match (case-insensitive)
2. Starts with (case-insensitive)
3. Contains (case-insensitive)
4. Shorter title preferred

### Format & Path Resolution Rules

An explicit CLI `--format` or MCP `format` takes precedence over the output file extension; otherwise `.png`, `.jpg`, `.jpeg`, or `.bmp` determines the format (defaulting to PNG). Existing directories and new paths without a recognized image extension (such as `screenshots.v2`) are treated as directories with auto-generated filenames.

---

## 📋 JSON Output & Exit Codes

<details>
<summary><b>JSON output examples (success, error diagnostics, <code>--doctor</code>)</b></summary>

#### Capture Success
```json
{
  "ok": true,
  "matchedWindow": {
    "title": "Android Studio",
    "hwnd": "0x0000000000123456",
    "pid": 12345,
    "width": 1920,
    "height": 1080,
    "className": "SunAwtFrame",
    "state": "normal"
  },
  "candidates": [],
  "screenshotPath": "C:\\Screenshots\\20260619-153022-android-studio.png"
}
```

#### Structured Error with `HRESULT`
```json
{
  "ok": false,
  "errorCode": "CAPTURE_FAILED",
  "exitCode": 5,
  "stage": "CreateForWindow",
  "hresult": "0x80070005",
  "message": "Access denied",
  "suggestion": "Try matching elevation or use server/client mode."
}
```

#### Environment Diagnostics (`--doctor --json`)
```json
{
  "ok": true,
  "osBuild": 26100,
  "wgcAvailable": true,
  "d3d11Available": true,
  "interactiveSession": true,
  "elevated": false,
  "windowsCount": 12
}
```

</details>

| Exit Code | Meaning |
|:---:|---|
| **0** | Success |
| **1** | General error |
| **2** | Bad arguments |
| **3** | Window not found / ambiguous match |
| **4** | WGC not available |
| **5** | Capture failed |
| **6** | Save failed |
| **7** | Timeout |
| **8** | Permission denied |

---

## 🛠️ Build from Source & Testing

Run from an **MSVC Developer PowerShell** (CMake automatically locates a Windows SDK with C++/WinRT; pass `-DWINSDK_INCLUDE_BASE=".../Include/<version>"` to override):

```powershell
# Release build (MSVC + LTCG size-optimized ~185 KB)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Headless regression & protocol test suite (no desktop capture required)
cmake -S . -B build-tests -G Ninja -DCMAKE_BUILD_TYPE=Release -DWGC_BUILD_TESTS=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

---

## 🤝 Choosing Between `wgc-cli` and `rgc-cli`

| Feature | **`wgc-cli`** (This Repo) | [**`rgc-cli`**](https://github.com/vusiif/rgc-cli) (Sibling Project) |
|---|---|---|
| **Platform** | Windows 10 1903+ / 11 | Windows, macOS, Linux (X11 & Wayland) |
| **Stack & Binary Size** | Native C++20 / WinRT (**~185 KB**) | 100% Safe Rust (~4.1 MB) |
| **Cross-Session IPC** | Built-in Named-Pipe `--server` / `--client` | Persistent `--stdio` JSONL pipe |
| **MCP Server** | Minimal 2-tool (`list_windows`, `capture_window`) | Full 8-tool + prompts + live resource subscriptions |
| **Extras** | Ultra-minimal window capture + WIC resize/crop | Multi-monitor panorama, privacy redaction, SoM + UIA, template matching, diff crop, animated WebP/GIF |

---

## ⚠️ Limitations

- Minimized windows cannot be captured while minimized (auto-restore is attempted unless `--no-restore` is passed)
- Protected/DRM surfaces, elevated windows from a non-elevated process, and Secure Desktop (UAC) surfaces may fail with access denied
- Does not render the mouse cursor
- Capturing windows from an isolated session/desktop requires `--server` / `--client` mode

---

## 📄 License

Licensed under the [GNU General Public License v3.0 or later](LICENSE) (`GPL-3.0-or-later`).
