# FXFG for ReShade

[English](README.md) · [下载 v0.2.0](https://github.com/JeanueOW/fxfg-reshade/releases/download/v0.2.0/fxfg-reshade-0.2.0.zip) · [安装](#安装) · [设置](#设置) · [从源码构建](#从源码构建)

**FXFG for ReShade** 是一款参考 [lsfg-reshade](https://github.com/JeanueOW/lsfg-reshade) 架构打造的 ReShade 插件，将开源实时插帧引擎 [Frayxel Frame Generation（FXFG，帧跃）](https://github.com/shiquc/Frayxel-Frame-Generation) 直接集成到游戏进程内运行，实现低延迟的帧生成、窗口接管呈现与内容时钟帧节奏控制。

插件已将 Frayxel v0.9.2 的 D3D11 双向光流引擎及编译后的计算着色器静态内嵌进 `fxfg.addon64` / `fxfg.addon32`，**无需额外放置任何外部 DLL 或启动独立客户端，开箱即用**。

## 功能特性

- **内置 Frayxel v0.9.2 引擎**：采用 Frayxel 最新的复用光流与按需合成接口（`fxSubmitFlowD3D11` / `fxSubmitComposeD3D11`），每对原帧仅计算一次双向光流，按需生成任意时刻的中间帧。
- **三档合成质量**：支持 **标准**（全分辨率光流，最高运动细节）、**平衡**（全分辨率光流 + 紧凑 SDR 亮度，降低显存读写）、**性能**（半分辨率光流 + 原尺寸输出，更省显卡）。内置自动转场检测、遮挡边缘优化、彩色 HUD 保护及快速横移宽范围搜索。
- **v0.9.2 运动改进**：标准档和平衡档会对运动候选排序，校正栏杆、栅栏等重复线条的误匹配，固定 HUD 笔画和画面边缘的保护也从 SDR 扩展到 HDR。三档都会平滑局部光流。
- **灵活的帧节奏控制**：支持 `1–20` 倍固定倍率（含小数，推荐 `2–6` 倍）以及自适应目标帧率（支持自定义或自动跟随显示器刷新率），具备延迟自动回收能力。
- **全图形 API 兼容**：支持 Direct3D 9 / 10 / 11 / 12、OpenGL 与 Vulkan，同时提供 64 位（`fxfg.addon64`）和 32 位（`fxfg.addon32`）版本。
- **原生 SDR / HDR10（PQ）/ scRGB**：真实帧逐位原样输出不改像素；生成帧由 Frayxel 直接在原生 SDR、HDR10 PQ 或 scRGB 空间合成，无需额外的 PQ 编解码往返转换。
- **低延迟呈现**：默认直接接管游戏窗口交换链，兼容异常时可切换 DirectComposition 叠加层；支持中英文界面（跟随 ReShade 语言）及自定义开关快捷键。

## 使用要求

- Windows 10 1703 或更新版本，支持 Direct3D 11 的显卡。
- [ReShade](https://reshade.me) 6.9.1 或更新的 6.x **完整插件支持版**（with full add-on support）。

> [!WARNING]
> **请勿在带反作弊的联机游戏中使用。** 完整插件版 ReShade 与本插件都会注入并修改游戏进程，可能触发反作弊封禁。

## 安装

1. 运行完整插件版 ReShade 安装程序，选择游戏及其图形 API。
2. 将 `fxfg.addon64`（64 位游戏）或 `fxfg.addon32`（32 位游戏）复制到 ReShade 所在目录（通常与游戏 `.exe` 同级）。
3. 启动游戏，按 `Home` 打开 ReShade 界面，切到 **FXFG** 标签页。状态显示为绿色即表示正在生成帧。

## 设置说明

设置保存在 `ReShade.ini` 的 `[FXFG]` 节中，鼠标悬停在 ReShade 面板中的任意选项上均可查看中文说明。

| 设置 | 说明 |
|---|---|
| 合成档位 | **标准**：优先保证运动细节；**平衡**：保持全分辨率光流并减少 SDR 显存读写；**性能**：半分辨率光流，显著降低 GPU 开销 |
| 模式 | **固定倍率**：每帧按固定倍率插帧（`1–20`，推荐 `2–6`）；**自适应**：自动补帧至目标帧率或显示器刷新率 |
| 开关快捷键 | 随时一键开关帧生成 |
| 输出方式 | 默认 **接管窗口**（延迟最低）；如遇画面或鼠标异常可改用 **叠加层**，重启游戏生效 |
| 同步 | **关闭** 时延迟最低且兼容 G-SYNC / FreeSync；出现撕裂可改为 **默认** 或 **垂直同步 1–4** |
| 自动限帧 | 自动限制基础帧率，使插帧后的输出不超过屏幕刷新率 |
| HDR 自动识别 | 开启后原生支持 HDR10 与 scRGB 插帧；关闭后 HDR 画面直接直通 |
| 强制宽范围搜索 | 标准档和平衡档在 720p 及以上已自动开启快速横移搜索；勾选后在性能档或更低分辨率下也强制启用 |
| 最大帧延迟 | 输出交换链允许排队的帧数，默认 `3` |
| 待处理帧 | 默认 `0`（等待引擎开始处理当前帧）；D3D9 / D3D10 若基础帧率下降可试 `1` |
| GPU 排队帧 | 默认 `0`（按 GPU 空闲时刻对齐提交，降低满载延迟）；设为 `1` 可略微提升基础帧率 |

## 从源码构建

需要 Visual Studio 2022（C++ 桌面开发）、Windows SDK、CMake 3.21+、Ninja 和 Vulkan SDK（已配置 `VULKAN_SDK` 环境变量）。

```powershell
./tools/build.ps1 -Preset x64-release   # 或 x86-release、x64-debug、x86-debug
ctest --test-dir build/x64-release --output-on-failure
./tools/package.ps1                     # 构建 x64 + x86 并打包至 dist/
```

## 致谢与声明

- 进程内截帧钩子、窗口接管 / 叠加层呈现与帧节奏架构参考自 [lsfg-reshade](https://github.com/JeanueOW/lsfg-reshade)。
- 帧生成核心采用 [Frayxel Frame Generation](https://github.com/shiquc/Frayxel-Frame-Generation)（MIT 许可证，Copyright (c) 2026 shiquc），其中部分运动改进由 lrylnx 贡献。
- 第三方组件：[ReShade](https://github.com/crosire/reshade)、[MinHook](https://github.com/TsudaKageyu/minhook)、[Dear ImGui](https://github.com/ocornut/imgui)、[Vulkan-Headers](https://github.com/KhronosGroup/Vulkan-Headers) 与 [Vulkan-Utility-Libraries](https://github.com/KhronosGroup/Vulkan-Utility-Libraries)。
