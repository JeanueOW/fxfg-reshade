# FXFG for ReShade

[简体中文](README.zh-CN.md) · [Download v0.2.1](https://github.com/JeanueOW/fxfg-reshade/releases/download/v0.2.1/fxfg-reshade-0.2.1.zip) · [Installation](#installation) · [Settings](#settings) · [Building](#building)

**FXFG for ReShade** is a low-latency ReShade add-on that runs [Frayxel Frame Generation (FXFG)](https://github.com/shiquc/Frayxel-Frame-Generation) directly inside the game process, modeled after the in-process capture, takeover presentation, and frame pacing architecture of [lsfg-reshade](https://github.com/JeanueOW/lsfg-reshade).

The Frayxel v0.9.2 D3D11 bidirectional optical-flow engine and its compiled compute shaders are statically built into `fxfg.addon64` and `fxfg.addon32` — **no external frame-generation DLL or companion app is required**.

## Features

- **Built-in Frayxel v0.9.2 engine**: Uses Frayxel's on-demand cached-flow composition (`fxSubmitFlowD3D11` / `fxSubmitComposeD3D11`), computing optical flow once per real frame and synthesizing intermediate frames at arbitrary phases.
- **Three quality presets**: Standard (full-resolution flow, highest motion detail), Balanced (full-resolution flow with compact SDR luminance), and Performance (half-resolution flow with full-size output). Includes Frayxel's built-in scene-cut detection, occlusion edge handling, HUD protection, and automatic wide horizontal pan search.
- **v0.9.2 motion refinements**: Standard and Balanced rank motion candidates, correct mismatches on repeated rails and fences, and now protect fixed HUD strokes and screen borders in HDR as well as SDR. All presets smooth local motion.
- **Flexible frame pacing**: Fixed multipliers from `1×` to `20×` (including fractional values; `2×`–`6×` recommended), or Adaptive target FPS (custom or display refresh rate), with content-clock pacing and latency recovery.
- **Broad graphics API support**: Direct3D 9, 10, 11, and 12, OpenGL, and Vulkan in both 64-bit (`fxfg.addon64`) and 32-bit (`fxfg.addon32`) games.
- **Native SDR, HDR10 (PQ), and scRGB**: Real frames pass through bit-for-bit unmodified; Frayxel generates HDR10 PQ and scRGB frames natively without intermediate PQ↔scRGB conversion passes.
- **Low-latency presentation**: Direct swap-chain takeover by default, plus an optional DirectComposition overlay fallback, zero-queue GPU alignment, English and Simplified Chinese UI, and a configurable toggle hotkey.

## Requirements

- Windows 10 version 1703 or later and a Direct3D 11 GPU.
- [ReShade](https://reshade.me) 6.9.1 or a later 6.x release in the edition **with full add-on support**.

> [!WARNING]
> **Do not use this in online games with anti-cheat.** Both the full add-on edition of ReShade and this add-on modify the game process, which can trigger anti-cheat bans.

## Installation

1. Run the ReShade installer (full add-on edition) and select your game and its graphics API.
2. Copy `fxfg.addon64` (for 64-bit games) or `fxfg.addon32` (for 32-bit games) into the folder containing ReShade (usually alongside the game's `.exe`).
3. Start the game, press `Home` to open ReShade, and switch to the **FXFG** tab. A green status indicates active frame generation.

## Settings

Settings are saved under the `[FXFG]` section of `ReShade.ini`. Hover over any option in the ReShade overlay for a tooltip.

| Setting | Meaning |
|---|---|
| Quality | **Standard** prioritizes motion detail. **Balanced** reduces SDR memory traffic at full flow resolution. **Performance** uses half-resolution flow for lower GPU cost |
| Mode | **Fixed**: multiply base FPS by a fixed ratio (`1`–`20`, `2`–`6` recommended). **Adaptive**: fill up to a target FPS or display refresh rate |
| Toggle shortcut | Hotkey to toggle frame generation on/off at runtime |
| Output | **Takeover** presents directly to the game window (lowest latency). **Overlay** uses a DirectComposition layer for compatibility. Restart the game after changing |
| Sync | **Off** gives lowest latency and works with G-SYNC / FreeSync. Choose **Default** or **VSync 1–4** if tearing occurs |
| Auto frame limit | Caps base FPS so generated output stays within the display refresh rate |
| Auto HDR detection | Enables native Frayxel HDR10 / scRGB generation. Turn off to pass HDR through unmodified |
| Force wide motion | Forces wide horizontal pan search even in Performance mode or lower resolutions (Standard/Balanced enable it automatically at 720p+) |
| Max frame latency | Frames allowed to queue in the output swap chain (default `3`) |
| Queue target | Engine input queue depth (default `0`; try `1` if base FPS drops on D3D9/D3D10) |
| GPU queue | GPU frame queue alignment (default `0` for lowest latency under load; try `1` for higher base FPS) |

## Building

Requires Visual Studio 2022 (Desktop development with C++), Windows SDK, CMake 3.21+, Ninja, and the Vulkan SDK (`VULKAN_SDK` set in environment).

```powershell
./tools/build.ps1 -Preset x64-release   # or x86-release, x64-debug, x86-debug
ctest --test-dir build/x64-release --output-on-failure
./tools/package.ps1                     # builds x64 + x86 and packages dist/
```

## Credits & Notices

- Architecture, capture hooks, takeover/overlay presentation, and pacing adapted from [lsfg-reshade](https://github.com/JeanueOW/lsfg-reshade).
- Frame generation engine powered by [Frayxel Frame Generation](https://github.com/shiquc/Frayxel-Frame-Generation) (MIT License, Copyright (c) 2026 shiquc), including motion refinements contributed by lrylnx.
- Third-party components: [ReShade](https://github.com/crosire/reshade), [MinHook](https://github.com/TsudaKageyu/minhook), [Dear ImGui](https://github.com/ocornut/imgui), [Vulkan-Headers](https://github.com/KhronosGroup/Vulkan-Headers), and [Vulkan-Utility-Libraries](https://github.com/KhronosGroup/Vulkan-Utility-Libraries).
