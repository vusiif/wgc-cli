<div align="center">

# wgccli (`wgc-cli`)

**极简超小体积（~185 KB）原生 Windows Graphics Capture 截图 CLI、跨会话命名管道 IPC 与 MCP 服务端**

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

<img src="https://raw.githubusercontent.com/vusiif/wgc-cli/master/assets/demo.png" alt="wgccli 演示：确定性 Windows Graphics Capture 窗口直抓与结构化 JSON 输出" width="820" />

</div>

---

`wgccli` 是一款仅 **~185 KB、零第三方依赖** 的原生 Windows 命令行截图工具，基于 C++20/WinRT 直接调用 **Windows.Graphics.Capture (WGC)**、D3D11 与 WIC。

专为 **AI Agent GUI 工作流** 与自动化脚本设计——可按 **窗口标题、HWND、PID、进程名或 Win32 类名** 精准捕获任意窗口，不抢占前台焦点、不污染剪贴板、无需任何外部运行时；同时内置 **命名管道 Server/Client 跨会话 IPC**（解决 SSH / 服务会话隔离）、**MCP stdio 服务端**（`--mcp-stdio`）及开箱即用的 [`SKILL.md`](SKILL.md)。

---

## ⚡ 30 秒快速上手

```powershell
# 1. 检测当前系统 WGC / D3D11 与会话状态
wgccli.exe --doctor --json

# 2. 以结构化 JSON 列出所有可见顶层窗口
wgccli.exe --list --json

# 3. 按窗口标题截图（默认忽略大小写模糊匹配）
wgccli.exe --title "Notepad" --out C:\Screenshots --json

# 4. 组合进程名 + 标题截屏，并等比缩放到 1280px JPEG（节省 VLM Token）
wgccli.exe --process chrome.exe --title "ChatGPT" --max-width 1280 --format jpg --out C:\Screenshots --json

# 5. 启动内置 MCP stdio 服务端（Claude Code、Cursor、Codex 等）
wgccli.exe --mcp-stdio
```

---

## 📦 下载与安装

### 方式一：包管理器一键安装（推荐）

```powershell
# WinGet（Windows 系统自带包管理器）
winget install vusiif.wgc-cli

# Scoop（Windows）
scoop bucket add vusiif https://github.com/vusiif/scoop-bucket
scoop install vusiif/wgc-cli
```

### 方式二：直接下载单文件

前往 [**GitHub Releases**](https://github.com/vusiif/wgc-cli/releases) 直接下载单文件 `wgccli.exe`（~185 KB）与 `SHA256SUMS.txt`——无需安装、无额外 DLL、零依赖。

```powershell
# 下载最新版 wgccli.exe 并放入 PATH 目录
New-Item -ItemType Directory -Force "$HOME\bin" | Out-Null
Invoke-WebRequest "https://github.com/vusiif/wgc-cli/releases/latest/download/wgccli.exe" -OutFile "$HOME\bin\wgccli.exe"
& "$HOME\bin\wgccli.exe" --doctor
```

**系统要求**：Windows 10 版本 1903（build 18362）或更高版本，具备支持 D3D11 的 GPU。

---

## 🌟 核心优势

| 特性 | 说明 |
|---|---|
| **~185 KB 极简零依赖** | 原生 C++20/WinRT 编译，仅链接系统自带库（`d3d11`、`dxgi`、`windowsapp`、`windowscodecs`）；毫秒级冷启动，无 GUI 弹窗，不触碰剪贴板。 |
| **确定性窗口精准选择** | 支持 `--title`（精确/前缀/包含三级打分）、`--hwnd`（十六进制/十进制）、`--pid`、`--process`、`--class-name`、`--exact`、`--require-unique`，并默认自动恢复最小化窗口（`--no-restore` 可关闭）。 |
| **跨会话命名管道 IPC** | 当 AI Agent 运行在 SSH、WSL 桥接或 Windows 服务会话中无法直接访问桌面时，在交互桌面运行 `wgccli.exe --server`，即可在任意会话通过 `--client` 透明抓图。 |
| **内置 MCP 服务端与 Agent Skill** | 遵循 MCP JSON-RPC 2.0 协议的 `--mcp-stdio` 服务端（含严格帧校验），并随仓附带 [`SKILL.md`](SKILL.md)，开箱赋能 Claude Code / Codex / Cursor。 |
| **内置 WIC 图像处理** | 原生输出 PNG / JPEG / BMP，支持 `--max-width` 等比缩放、`--resize WxH` 与 `--crop x,y,w,h` 裁剪，大幅降低多模态模型视觉 Token 消耗。 |
| **完整结构化错误诊断** | `--json` 返回命中窗口元数据（`hwnd`、`pid`、`className`、`state`）、候选列表，出错时附带精确 `stage`、`hresult`、`exitCode` 与修复建议 `suggestion`。 |

### 三种运行模式对比

| 运行模式 | 启动方式 | 适用场景 |
|---|---|---|
| **直接 CLI** | `wgccli.exe --title ... --out ...` | 本地交互桌面脚本、CI 界面检查、PowerShell 自动化 |
| **Server / Client IPC** | `wgccli.exe --server` + `--client` | SSH、Windows 服务或其他隔离会话中的 AI Agent |
| **MCP Stdio 服务端** | `wgccli.exe --mcp-stdio` | 直接接入 Claude Code、Cursor、Codex 等标准 MCP 客户端 |

---

## 🤖 MCP Stdio 服务端与 AI Agent Skill

已收录至 [Glama MCP 目录](https://glama.ai/mcp/servers/vusiif/wgc-cli)（可在线查看工具列表、评分或通过 [MCP Inspector](https://glama.ai/mcp/inspector) 调试）：

[![wgc-cli MCP server](https://glama.ai/mcp/servers/vusiif/wgc-cli/badges/card.svg)](https://glama.ai/mcp/servers/vusiif/wgc-cli)

### MCP 客户端配置

在 MCP 客户端配置文件（`claude_desktop_config.json`、Cursor、Claude Code、Codex 等）中添加：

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

### 暴露的 MCP 工具

| 工具名 | 必填参数 | 支持参数 | 说明 |
|---|---|---|---|
| **`list_windows`** | *(无)* | `include_minimized`（布尔，默认 `true`） | 列出所有可见顶层窗口（`hwnd`、`pid`、`title`、`className`、`width`、`height`、`minimized`） |
| **`capture_window`** | `out` | `title`、`hwnd`、`pid`、`process`、`class_name`、`out`、`format`（`png`\|`jpg`\|`jpeg`\|`bmp`）、`max_width`、`resize`（`WxH`）、`crop`（`x,y,w,h`）、`timeout_ms`（默认 `3000`）、`exact` | 按选择器捕获指定窗口并保存至 `out`（目录或文件路径） |

### 开箱即用的 Agent Skill

本仓库内置 [`SKILL.md`](SKILL.md)，可直接作为 Claude Code、Codex 等 AI Agent 的 Windows 窗口截图技能，涵盖跨会话 Server/Client 工作流、排错指南与 PowerShell 辅助脚本。

---

## 🔌 Server / Client 跨会话模式

在 SSH、计划任务或 Windows 服务会话中，Windows 会话隔离会阻止直接枚举与捕获 GUI 窗口。命名管道模式可无缝打通会话边界：

```powershell
# 1. 在用户交互桌面会话中启动 server
wgccli.exe --server

# 2. 从任意会话探测服务健康状态
wgccli.exe --health

# 3. 通过命名管道发送 JSON 列表/截图请求
wgccli.exe --client '{"action":"list"}'
wgccli.exe --client '{"action":"capture","title":"Notepad","out":"C:\\Temp"}'
wgccli.exe --client '{"action":"capture","process":"chrome.exe","out":"C:\\Temp"}'
```

可通过 `--pipe <名称>` 自定义管道名（默认：`wgccli`）。

---

## 🚀 CLI 完整参数说明

<details>
<summary><b>点击展开全部 CLI 参数</b></summary>

### 窗口选择器（截图时至少指定一个）

| 参数 | 说明 |
|---|---|
| `--title <文本>` | 按窗口标题匹配（模糊，不区分大小写；与 `--hwnd` 互斥） |
| `--hwnd <十六进制\|十进制>` | 按精确窗口句柄截图（如 `0x00123456` 或十进制） |
| `--pid <pid>` | 按所属进程 ID 过滤/截图 |
| `--process <exe名>` | 按进程可执行文件名过滤/截图（如 `chrome.exe`） |
| `--class-name <类名>` | 按 Win32 窗口类名过滤/截图 |
| `--list` | 列出候选窗口并退出 |
| `--exact` | 要求精确匹配窗口标题（不区分大小写） |
| `--include-minimized` | 在 `--list` 中包含最小化窗口（默认开启） |

### 输出与图像处理

| 参数 | 说明 |
|---|---|
| `--out <目录或文件>` | 输出目录或完整文件路径 |
| `--json` | 输出结构化 JSON |
| `--format <png\|jpg\|jpeg\|bmp>` | 输出格式（优先级高于文件扩展名；默认 `png`） |
| `--max-width <数值>` | 等比缩放到指定最大宽度（像素） |
| `--resize <宽x高>` | 缩放到指定宽高（如 `1024x768`） |
| `--crop <x,y,宽,高>` | 捕获后裁剪指定矩形区域 |

### 行为、IPC 与诊断

| 参数 | 说明 |
|---|---|
| `--timeout-ms <毫秒>` | 等待 WGC 首帧超时时间（默认 `3000`） |
| `--delay-ms <毫秒>` | 截图前等待毫秒数 |
| `--restore` / `--no-restore` | 截图前自动恢复最小化窗口（默认开启） |
| `--require-unique` | 命中多个窗口时直接报错返回退出码 `3` |
| `--server` | 启动命名管道 IPC 服务端 |
| `--client <json>` | 向运行中的管道服务端发送 JSON 请求 |
| `--health` | 检测管道服务端健康状态并退出 |
| `--mcp-stdio` | 启动 MCP JSON-RPC 2.0 stdio 服务端 |
| `--pipe <名称>` | 自定义命名管道名（默认 `wgccli`） |
| `--doctor` | 运行 WGC / D3D11 / 会话环境诊断 |
| `-h`, `--help` | 打印帮助信息 |
| `--version` | 打印版本信息 |

</details>

### 标题匹配优先级

1. 完全相等（不区分大小写）
2. 前缀匹配（不区分大小写）
3. 包含匹配（不区分大小写）
4. 标题更短者优先

### 输出格式与路径规则

显式 CLI `--format` 或 MCP `format` 优先级最高；否则按输出文件的 `.png` / `.jpg` / `.jpeg` / `.bmp` 扩展名推断，默认 PNG。已有目录以及不带上述图片扩展名的新路径（如 `screenshots.v2`）均按目录处理并自动生成文件名。

---

## 📋 JSON 输出示例与退出码

<details>
<summary><b>展开查看 JSON 输出示例（截图成功、错误诊断、<code>--doctor</code>）</b></summary>

#### 截图成功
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

#### 带 `HRESULT` 的结构化错误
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

#### 环境诊断（`--doctor --json`）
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

| 退出码 | 含义 |
|:---:|---|
| **0** | 成功 |
| **1** | 通用错误 |
| **2** | 参数错误 |
| **3** | 窗口未找到 / 匹配歧义 |
| **4** | WGC 不可用 |
| **5** | 截图失败 |
| **6** | 保存失败 |
| **7** | 超时 |
| **8** | 权限不足 |

---

## 🛠️ 从源码构建与测试

请在 **MSVC Developer PowerShell** 中执行（CMake 会自动查找带 C++/WinRT 的 Windows SDK，可用 `-DWINSDK_INCLUDE_BASE=".../Include/<版本>"` 手动指定）：

```powershell
# Release 构建（MSVC + LTCG 体积优化，约 ~185 KB）
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build

# 无头回归与协议测试（无需捕获桌面画面）
cmake -S . -B build-tests -G Ninja -DCMAKE_BUILD_TYPE=Release -DWGC_BUILD_TESTS=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

---

## 🤝 `wgc-cli` 与兄弟项目 `rgc-cli` 怎么选？

| 维度 | **`wgc-cli`**（本仓库） | [**`rgc-cli`**](https://github.com/vusiif/rgc-cli)（兄弟项目） |
|---|---|---|
| **支持平台** | Windows 10 1903+ / 11 | Windows、macOS、Linux（X11 & Wayland） |
| **技术栈与体积** | 原生 C++20 / WinRT（**~185 KB**） | 100% 安全 Rust（~4.1 MB） |
| **跨会话 / 常驻能力** | 内置命名管道 `--server` / `--client` | 亚 50ms 常驻 `--stdio` JSONL 管道 |
| **MCP 服务端** | 极简 2 工具（`list_windows`、`capture_window`） | 完整 8 工具 + Prompts + 实时资源订阅 |
| **定位特色** | 极致轻巧零依赖窗口抓图 + WIC 缩放裁剪 | 多屏全景、隐私脱敏、SoM + UIA、模板匹配、增量裁剪、动态 WebP/GIF 录屏 |

---

## ⚠️ 已知限制

- 最小化窗口在最小化状态下无法直接捕获（默认会尝试自动恢复，除非显式传入 `--no-restore`）
- 受保护/DRM 窗口、低权限进程访问管理员窗口或安全桌面（UAC）可能触发权限拒绝
- 不捕获鼠标光标
- 跨会话/桌面的窗口捕获需要通过 `--server` / `--client` 模式执行

---

## 📄 开源协议

基于 [GNU General Public License v3.0 or later](LICENSE)（`GPL-3.0-or-later`）开源。
