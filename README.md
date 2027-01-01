# 咕咕轮盘 GuguWheel

![GuguWheel 轮盘界面](docs/images/wheel.png)

<p align="center">
  <strong>为《Draw & Guess》提供快速、顺手的画板工具轮盘。</strong><br>
  按下快捷键即可在指针附近选择笔刷、绘图工具、选区范围和渐变选项。
</p>

<p align="center">
  <a href="https://github.com/NemuiNyan/GuguWheel/releases/latest"><img src="https://img.shields.io/github/v/release/NemuiNyan/GuguWheel?display_name=tag&color=2ea44f" alt="Latest release"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-2ea44f.svg" alt="MIT License"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20x64-0078D4" alt="Windows x64">
  <a href="CONTRIBUTING.md"><img src="https://img.shields.io/badge/contributions-welcome-7c5cff.svg" alt="Contributions welcome"></a>
</p>

> GuguWheel 是非官方社区项目，与《Draw & Guess》、Strokora 及其开发或发行方没有关联。游戏和 Strokora 归各自权利人所有。

## 目录

- [项目简介](#项目简介)
- [功能](#功能)
- [安装](#安装)
- [快速开始](#快速开始)
- [界面演示](#界面演示)
- [兼容性与限制](#兼容性与限制)
- [项目架构](#项目架构)
- [配置](#配置)
- [开发与构建](#开发与构建)
- [项目状态](#项目状态)
- [常见问题](#常见问题)
- [参与贡献](#参与贡献)
- [许可证与上游来源](#许可证与上游来源)

## 项目简介

GuguWheel 是一个面向 Windows x64 版《Draw & Guess》的画板工具轮盘。它把 Strokora 中常用的笔刷和绘图工具集中到一个圆盘里，减少在游戏工具栏之间来回移动的操作。

项目包含两个部分

- `GuguWheel.exe` 是普通用户使用的离线安装助手。它能检测游戏目录、安装配套的 BepInEx 运行环境、部署插件、修改快捷键并执行卸载。
- `GuguWheel.dll` 是已经部署 BepInEx 的高级用户可以单独使用的插件文件。

## 功能

### 画板操作

- 默认按 `Q` 在鼠标或触控笔附近呼出轮盘
- 支持轻按后点击，也支持按住快捷键滑到目标后松开
- 根据屏幕尺寸调整轮盘位置和大小，避免超出屏幕
- 支持 `Esc` 或鼠标右键取消

### 笔刷与工具

- 普通画笔、锋笔、铅笔、勾线笔、马克笔、毛笔、平头笔和喷枪
- 形状、渐变上色、选区渐变、矩形选区、套索选区、橡皮、填充、取色和液化
- 渐变上色与选区渐变的起始色、终点色选项
- 矩形选区与套索选区的单层、全层选项
- 橡皮工具的修正液、单线橡皮和多线橡皮选项

### 使用体验

- 当前工具有明确的选中状态
- 未就绪、不可用或只支持特定画板的工具会降低亮度并显示状态提示
- 轮盘选择会通过 Strokora 的原生工具入口完成，保留原有的工具初始化和选项逻辑
- 茶绘非全屏模式下，选区手柄和选区拖动有额外的输入保护

## 安装

### 普通用户

从 [GitHub Releases](https://github.com/NemuiNyan/GuguWheel/releases/latest) 下载 `GuguWheel.exe`。安装助手已经内嵌配套运行时，不需要另外下载 BepInEx。

1. 保存作品并退出《Draw & Guess》
2. 运行 `GuguWheel.exe`
3. 让安装助手自动扫描 Steam 游戏库，或手动选择包含 `Draw&Guess.exe` 的 `beta` 目录
4. 点击“安装轮盘”
5. 启动 Strokora 和游戏，进入可绘画的画板后按 `Q`

安装目标必须包含以下文件

```text
Draw&Guess.exe
Draw&Guess_Data/Managed/Assembly-CSharp.dll
```

升级已有安装时，安装助手会迁移插件并保留快捷键配置。普通卸载只移除 GuguWheel。高级卸载可以同时移除由安装助手部署的 BepInEx 文件。

### 已有 BepInEx 环境的用户

下载 Release 中的 `GuguWheel.dll`，放入游戏目录的 `BepInEx/plugins`。这个文件只包含 GuguWheel 插件，不包含 BepInEx、Harmony 或其他运行时依赖。

## 快速开始

1. 启动 Strokora 和《Draw & Guess》
2. 进入可以绘画的画板
3. 按住 `Q`，把指针移动到目标工具后松开
4. 需要二级选项时，悬停在对应外圈工具上，再向外移动

常用操作示例

| 目标 | 操作 |
| --- | --- |
| 选择笔刷 | 按住 `Q`，移动到内圈笔刷后松开 |
| 选择套索工具 | 按住 `Q`，移动到外圈的套索图标后松开 |
| 选择套索范围 | 悬停套索工具，向外移动到“单层”或“全层” |
| 选择渐变颜色 | 悬停渐变工具，向外移动到“起始色”或“终点色” |
| 取消轮盘 | 按 `Esc` 或鼠标右键 |

## 界面演示

### 轮盘与二级选项

这些轮盘图片由仓库内的离线渲染器生成，使用插件实际的图标、布局和文字参数。它们用于展示界面结构，不是游戏截图。

<p align="center">
  <img src="docs/images/wheel.png" width="31%" alt="轮盘待机界面">
  <img src="docs/images/wheel-eraser.png" width="31%" alt="橡皮工具二级选项">
  <img src="docs/images/wheel-selection.png" width="31%" alt="选区渐变二级选项">
</p>

| 图片 | 展示内容 |
| --- | --- |
| `wheel.png` | 普通画笔和外圈绘图工具 |
| `wheel-eraser.png` | 修正液、单线橡皮和多线橡皮 |
| `wheel-selection.png` | 起始色和终点色选项 |

### 安装助手

安装助手界面由原生 Windows 窗口绘制，安装、教程和快捷键设置都可以离线使用。

<p align="center">
  <img src="docs/images/home.jpg" width="48%" alt="安装助手首页">
  <img src="docs/images/game-install.jpg" width="48%" alt="游戏目录选择页面">
</p>
<p align="center">
  <img src="docs/images/help.jpg" width="48%" alt="使用教程页面">
  <img src="docs/images/keys.jpg" width="48%" alt="快捷键设置页面">
</p>

## 兼容性与限制

### 支持环境

- Windows x64
- Steam 版《Draw & Guess》`beta` 游戏目录
- BepInEx 6.0.0-be.793 Unity Mono x64
- Strokora 的画板和 GameBridge 运行时

### 当前限制

- 项目只针对 Windows x64，不提供 macOS 或 Linux 版本
- 喷枪等工具是否可用取决于当前画板类型和 Strokora 配置
- Strokora 未启动、画板尚未准备好或当前工具状态不允许操作时，轮盘会显示“未就绪”
- 安装助手目前没有代码签名，Windows 可能显示 SmartScreen 提示
- 轮盘图片是离线渲染图，不能代表所有分辨率下的实际界面尺寸

### 已知行为

安装、升级、普通卸载和高级卸载会检查游戏进程。执行文件操作前请保存作品并退出游戏。安装助手发现加载环境中的文件被第三方修改时，会停止高级卸载以避免误删其他插件文件。

## 项目架构

```text
GuguWheel.exe
├─ 游戏目录发现
├─ BepInEx 文件部署与校验
├─ 插件安装、升级、卸载
└─ 原生 Windows 配置界面

GuguWheel.dll
├─ BrushWheel.cs       轮盘界面、命中检测和输入状态
├─ WheelBridge.cs      与 Strokora.GameBridge 的运行时桥接
├─ WheelPlugin.cs      BepInEx 插件入口和配置
└─ Unity / BepInEx     游戏内运行时
          │
          └─ Strokora.GameBridge
              ├─ 笔刷选择
              ├─ 选区工具
              ├─ 渐变和取色
              └─ 原生画板状态
```

安装助手是独立的 C++ Windows 程序。游戏内插件使用 C# 编写，通过反射绑定已经加载的 Strokora.GameBridge，不把 Strokora 程序文件复制进仓库。

## 配置

安装助手会把配置写入游戏目录的 `BepInEx/config/com.dsh.guguwheel.cfg`。

```ini
[Wheel]
Hotkey = Q
Enabled = true
```

- `Hotkey` 支持 `Q`、`F8`、`Alpha1`、`Space`、`Tab` 等 BepInEx `KeyCode` 名称
- 设置为 `None` 可以关闭快捷键
- `Enabled = false` 会在下次启动游戏时停用插件
- 修改配置后需要重启游戏

## 开发与构建

### 开发环境

- Windows x64
- Visual Studio 的“使用 C++ 的桌面开发”工作负载和 Windows SDK
- .NET SDK
- PowerShell 7，即 `pwsh`
- 已安装的《Draw & Guess》`beta` 目录

### 构建完整安装器

```powershell
pwsh -NoProfile -File ./build.ps1 `
  -GameDir 'C:\SteamLibrary\steamapps\common\Draw & Guess\beta'
```

构建脚本会下载并校验固定版本的 BepInEx，编译 C# 插件，编译原生安装器，并生成 `release/GuguWheel.exe`。

### 运行自动检查

```powershell
pwsh -NoProfile -File ./build.ps1 `
  -GameDir 'C:\SteamLibrary\steamapps\common\Draw & Guess\beta' `
  -Test
```

检查会使用临时模拟目录验证游戏发现、安装、快捷键保存、卸载和冲突保护。它不会启动或修改真实游戏安装。

### 重新生成演示图片

```powershell
python -m pip install Pillow numpy
python tools/render_wheel_preview.py
```

该脚本会更新 `docs/images/wheel.png`、`wheel-eraser.png` 和 `wheel-selection.png`。安装助手截图由构建测试中的离线渲染流程生成。

## 项目状态

### 已完成

- 轮盘选择笔刷和绘图工具
- 渐变颜色、选区范围和橡皮工具的二级选项
- Windows x64 离线安装助手
- BepInEx 安装、升级、普通卸载和高级卸载
- 快捷键配置
- 茶绘非全屏模式下的选区输入保护

### 计划中

- 更完整的真实游戏截图和操作 GIF
- 更多画板模式的兼容性验证
- 更细的安装日志和诊断信息
- 自动化的游戏内回归测试

## 常见问题

### 轮盘没有出现

确认游戏和 Strokora 已经启动，并且当前处于可绘画画板。检查 `BepInEx/config/com.dsh.guguwheel.cfg` 中的 `Enabled` 和 `Hotkey`。如果刚修改过配置，请重启游戏。

### 工具显示“未就绪”

当前画板或 Strokora 状态不支持该工具。喷枪、液化和部分选项会受画板类型影响。

### 安装助手找不到游戏

选择包含 `Draw&Guess.exe` 和 `Draw&Guess_Data/Managed` 的 `beta` 文件夹。Steam 库位置不在默认目录时需要手动选择。

### 如何报告问题

请提供 GuguWheel 版本、游戏目录类型、Strokora 是否运行、复现步骤和 `BepInEx/LogOutput.log` 中相关片段。日志中可能包含路径和用户名，请先删除个人信息。

## 参与贡献

欢迎提交 Bug、改进建议和 Pull Request。

1. Fork 本仓库并创建功能分支
2. 修改代码或文档
3. 使用 `build.ps1 -Test` 检查构建和安装器流程
4. 在真实游戏环境中手动验证相关功能
5. 提交 Pull Request，并说明复现步骤、测试环境和改动范围

开发规范、发布清单和第三方依赖边界请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。

## 许可证与上游来源

本项目自有代码和文档采用 [MIT License](LICENSE)。轮盘图片和选项图集采用 [plugin/Wheel-LICENSE.txt](plugin/Wheel-LICENSE.txt) 中的 MIT License。

Release 中的完整安装器内嵌 BepInEx 6.0.0-be.793 Unity Mono x64 和相关依赖。它们保持各自的上游许可证，不属于本项目的 MIT 授权范围。完整来源和许可信息见 [res/Sources.txt](res/Sources.txt) 与 [res/BepInEx-LICENSE.txt](res/BepInEx-LICENSE.txt)。

项目不包含《Draw & Guess》游戏文件、Strokora 程序或游戏资源。

## 致谢

- 感谢 BepInEx、HarmonyX、MonoMod、Mono.Cecil、AssetRipper.Primitives 和 UnityDoorstop 项目
- 感谢 Strokora 社区对画板工具和兼容性问题的反馈
- 感谢所有提交问题、测试版本和改进建议的贡献者
