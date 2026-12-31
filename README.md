# 咕咕轮盘 GuguWheel

[![License: MIT](https://img.shields.io/badge/License-MIT-2ea44f.svg)](LICENSE)
![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D4)
[![GitHub Release](https://img.shields.io/github/v/release/NemuiNyan/GuguWheel?display_name=tag&color=2ea44f)](https://github.com/NemuiNyan/GuguWheel/releases/latest)

GuguWheel 是面向 Windows x64 版《Draw & Guess》的社区画板轮盘。进入画板后按下快捷键，轮盘会出现在指针附近，把八种笔刷、九种绘图工具和几组二级选项集中在一个圆盘里，减少在工具栏之间来回移动。

项目同时提供独立的安装助手 **GuguWheel.exe**，可以检测游戏目录、部署配套的 BepInEx 6 Unity Mono 运行时和插件、设置唤出键以及卸载。安装助手已经内嵌运行所需文件，安装和日常使用都不需要联网。

> 本项目为非官方社区项目，与《Draw & Guess》及 Strokora 的开发或发行方没有关联。游戏与 Strokora 归各自权利人所有。

## 功能一览

| 区域 | 包含内容 | 使用方式 |
| --- | --- | --- |
| 内圈笔刷环 | 普通画笔、锋笔、铅笔、勾线笔、马克笔、毛笔、平头笔、喷枪 | 默认呼出后直接指向目标笔刷即可选择 |
| 外圈工具环 | 形状、渐变上色、选区渐变、矩形选区、套索选区、橡皮、填充、取色、液化 | 将指针移到外圈后工具环点亮，指向图标选择 |
| 渐变色选项 | 起始色、终点色 | 悬停「渐变上色」或「选区渐变」后继续向外移动选择 |
| 选区范围选项 | 单层、全层 | 悬停「矩形选区」或「套索选区」后继续向外移动选择 |
| 橡皮与修正选项 | 修正液、单线橡皮、多线橡皮 | 悬停「橡皮」后向外滑到对应图标选择 |

- **单键就近呼出**：默认键为 `Q`，轮盘在鼠标或触控笔位置附近出现，会根据屏幕尺寸自动缩放并限制在可见范围内。
- **点击或滑动两种选法**：轻按后点击目标，或者按住快捷键滑到目标后松开。
- **二级扇区展开**：悬停可展开的外圈工具时，外侧会展开对应选项并显示中文名称。可展开工具为「渐变上色」「选区渐变」「矩形选区」「套索选区」「橡皮」。
- **状态反馈**：悬停时显示工具名称并放大对应图标，当前工具带有绿色标记。未就绪、仅限特定画板或当前不可用的工具会显示「未就绪」「仅佳作簿」「不可用」等提示，并降低图标亮度。
- **随时取消**：按 `Esc` 或点击鼠标右键关闭轮盘。
- **完整安装与卸载**：无需手工寻找游戏目录或逐个复制 BepInEx 文件。安装助手支持普通卸载、恢复默认快捷键和高级卸载。

部分笔刷需要在 Strokora 中启用对应工具，部分绘图工具还取决于当前画板模式。例如「喷枪」仅在佳作簿中可用，「液化」需要 Strokora 提供相应能力。Strokora 未运行或画板尚未准备好时，轮盘会显示「未就绪」。

## 界面预览

以下三张图片由仓库内的 [离线渲染器](tools/render_wheel_preview.py) 生成。渲染器直接读取插件内嵌的 `Wheel.png`、`WheelOptions.png`，按 [BrushWheel.cs](plugin/BrushWheel.cs) 的图层顺序、UV 裁切、半径、角度、旋转、颜色和透明度合成，并使用 Microsoft YaHei 绘制运行时标签。图片中的渐变青色底板仅用于文档展示，不属于游戏画面。这些是界面离线渲染图，并非实际游戏或 Strokora 截图。

![轮盘待机界面，当前工具为普通画笔](docs/images/wheel.png)

*待机状态。普通画板已就绪，当前工具为普通画笔，对应图标外缘衬有绿色选中标记。外圈工具在指针靠近时会点亮。*

![橡皮工具展开，指针位于单线橡皮选项](docs/images/wheel-eraser.png)

*悬停「橡皮」并向外滑到「单线橡皮」。外圈左下方的扇区展开为修正液、单线橡皮和多线橡皮，中央显示当前指向的工具名称。*

![选区渐变工具展开，指针位于起始色选项](docs/images/wheel-selection.png)

*悬停「选区渐变」后展开的「起始色」「终点色」选项。图中指针位于「起始色」，该图标轻微放大，外圈对应选项被高亮。*

## 安装

普通用户只需下载 Release 中的 **`GuguWheel.exe`**。它是包含配套运行时的完整安装器，不需要另外下载 BepInEx 或单独安装 DLL。

1. 保存作品并退出《Draw & Guess》。也可以启动游戏后再按安装助手的提示正常退出。
2. 打开 [GitHub Releases](https://github.com/NemuiNyan/GuguWheel/releases/latest)，在最新版本 `v1.2.0` 的 Assets 中下载 `GuguWheel.exe`。
3. 运行 `GuguWheel.exe`。安装助手会扫描 Steam 游戏库，也可以选择「游戏目录」手动指定。目标目录须包含 `Draw&Guess.exe` 以及 `Draw&Guess_Data/Managed`。
4. 确认首页显示游戏已就绪后点击「安装轮盘」。首次安装会部署配套的 BepInEx 6.0.0-be.793 Unity Mono x64 运行时、加载器和 GuguWheel 插件。升级已有轮盘时会迁移插件并保留快捷键。
5. 照常启动 Strokora 和游戏，进入可绘画的画板后按 `Q` 呼出轮盘。想换快捷键可在安装助手的「使用教程」页进入「唤出键设置」。

**关于 Release 中的另一个文件 `GuguWheel.dll`**：这是可选的独立插件二进制，面向已经自行部署并管理 BepInEx 6 Unity Mono x64 的高级用户。把它放入游戏的 `BepInEx/plugins` 即可，但单独下载它不会安装运行环境。普通用户请使用 `GuguWheel.exe`。

安装器目前没有代码签名，Windows 可能提示未知发布者或 SmartScreen。请只从本仓库 Releases 下载，并对照发布页列出的 SHA-256 校验值。

### 安装助手界面

安装助手是原生 Windows x64 程序，界面、帮助和许可证均随程序离线提供。

![安装助手首页，显示已识别的游戏目录和轮盘状态](docs/images/home.jpg)

![安装助手使用教程，包含安装、呼出、展开、取色与取消五个步骤](docs/images/help.jpg)

![安装助手唤出键设置，默认键为 Q](docs/images/keys.jpg)

- **环境检测**：查找 Steam 游戏库及《Draw & Guess》的 `beta` 目录，区分未安装、可升级和已安装状态，并检查加载环境是否可安全管理。
- **唤出键设置**：支持字母、数字、`F1` 至 `F12`、空格和 `Tab`，默认 `Q`。保存前须退出游戏，修改会写入插件配置文件。请避开已被游戏或其他工具占用的按键。
- **普通卸载**：默认只移除 GuguWheel 插件，保留快捷键配置、BepInEx 加载环境和其他插件。
- **高级卸载**：额外勾选「同时卸载 BepInEx」后，会移除安装助手部署且内容未被修改的加载文件，以及 GuguWheel 的插件文件。其他插件的文件、配置和 `BepInEx/config` 中的设置会保留。若部署过的加载文件已被修改，或 `BepInEx/core` 中出现并非本安装器部署的额外文件，程序会拒绝高级卸载以避免破坏其他插件。
- **离线帮助与许可**：使用教程、更新说明、开源许可证和来源清单均内嵌在程序中，可离线查看。

## 配置

安装助手会把唤出键写入游戏目录下的 `BepInEx/config/com.dsh.guguwheel.cfg`。配置文件位于 `[Wheel]` 节，默认值如下：

```ini
[Wheel]
Hotkey = Q
Enabled = true
```

- `Hotkey` 使用 BepInEx 的 `KeyCode` 名称，例如 `Q`、`F8` 或 `Alpha1`。设为 `None` 可关闭快捷键唤出，仍可通过修改配置恢复。
- `Enabled` 设为 `false` 可在下次启动时停用整个轮盘。
- 手动修改配置后请重启游戏。通过安装助手保存快捷键时请先退出游戏，避免配置被运行中的进程覆盖。

## 从源码构建

### 环境要求

- Windows x64
- Visual Studio 的「使用 C++ 的桌面开发」工作负载，包括 MSVC v14x 与 Windows SDK
- .NET SDK，用于编译 Unity 插件
- PowerShell 7，即 `pwsh`
- 已安装的《Draw & Guess》测试目录，须包含 `Draw&Guess.exe`、`Draw&Guess_Data/Managed/Assembly-CSharp.dll` 等游戏程序集

首次构建需要联网下载官方 BepInEx 构建包。脚本不会从源码仓库读取或提交运行时二进制。

### 构建安装器

在仓库根目录执行，把 `-GameDir` 换成自己的游戏 `beta` 目录：

```powershell
pwsh -NoProfile -File ./build.ps1 -GameDir 'C:\SteamLibrary\steamapps\common\Draw & Guess\beta'
```

也可以通过环境变量 `GUGUWHEEL_GAME_DIR` 提供目录。脚本依次完成以下工作：

1. 恢复 `build/BepInEx-Mono-793-x64.zip`，或从 [BepInEx 官方构建站](https://builds.bepinex.dev/projects/bepinex_be/793/BepInEx-Unity.Mono-win-x64-6.0.0-be.793%2Bdbc82f0.zip)下载，并核对固定的 SHA-256。
2. 将上游压缩包解压到被忽略的 `build/runtime`，按 `items.inc` 选取必要文件供资源编译使用。
3. 以 Release 配置编译 `plugin/GuguWheel.csproj`，生成 `plugin/bin/Release/GuguWheel.dll`。
4. 调用 `rc.exe` 编译 `wheel.rc`，再用 `cl.exe` 编译 `main.cpp` 与 `ui/launcher_window.cpp`。
5. 生成完整安装器 `release/GuguWheel.exe`。运行时文件、插件、许可证和来源清单都作为资源嵌入该可执行文件。

Windows 资源编译器会把受版本控制的 PNG、ICO、清单和第三方声明一并编入安装器。`res/` 中被 `.gitignore` 排除的上游 DLL 与 XML 只是本地构建缓存，不会进入 Git。

### 运行测试

在构建命令后加上 `-Test`，脚本会额外编译测试入口，在临时模拟游戏目录中验证环境检测、安装、热键保存、普通卸载、高级卸载以及损坏和冲突保护：

```powershell
pwsh -NoProfile -File ./build.ps1 -GameDir 'C:\SteamLibrary\steamapps\common\Draw & Guess\beta' -Test
```

全部必需检查通过时输出 `PASS` 并以状态码 `0` 退出。若本机没有保留旧版 `wheel110.bin`、`legacy.bin` 迁移夹具，对应两个可选检查会显示 `SKIP`。

构建脚本不会启动或修改真实游戏安装来执行这些测试。正式发布前仍应在实际游戏目录手动验证安装、快捷键修改、普通卸载与高级卸载。

### 重新生成界面图片

可选步骤，仅重新生成文档图片时需要 Python 3、Pillow 和 NumPy。中文标签使用系统自带的 Microsoft YaHei，缺失时回退到 SimHei 或 Arial。

```powershell
python -m pip install Pillow numpy
python tools/render_wheel_preview.py
```

脚本会把 `wheel.png`、`wheel-eraser.png`、`wheel-selection.png` 写入 `docs/images/`。加 `--raw 目录` 可同时输出透明背景的 RGBA 版本，加 `--only wheel-eraser` 可只渲染某一种状态。渲染过程不访问网络，也不修改插件资源。若调整了 `BrushWheel.cs` 中的图层、坐标或文字，请同步更新该脚本中的镜像参数。

## 项目结构

```text
GuguWheel/
├─ plugin/                  BepInEx 6 Unity Mono 插件（C#）
│  ├─ WheelPlugin.cs        插件入口、配置绑定、生命周期
│  ├─ WheelBridge.cs        与 Strokora 的运行时反射桥接及取色逻辑
│  ├─ BrushWheel.cs         轮盘界面、命中检测、动画状态与选择逻辑
│  ├─ Wheel.png             轮盘与图标图集
│  └─ WheelOptions.png      展开扇区与选项图标图集
├─ ui/                      安装助手的原生自绘界面
├─ res/                     安装器美术、清单、许可证与来源记录
├─ docs/images/             README 配图
├─ tools/                   可复现的轮盘离线渲染器
├─ main.cpp                 安装助手交互流程
├─ setup.h                  环境检测、事务式安装与卸载
├─ items.inc                安装器嵌入及部署的上游文件 ID 清单
├─ wheel.rc                 安装器资源脚本
├─ build.ps1                从源码构建安装器与插件
├─ prepare.py               生成安装助手图标等自有美术资源
├─ CONTRIBUTING.md          维护与发布检查清单
└─ LICENSE                  MIT 许可证
```

## 参与贡献

欢迎提交问题报告、使用体验和改进建议。反馈问题时请说明安装助手版本、游戏与 Strokora 的运行状态、复现步骤，以及相关的 `BepInEx/LogOutput.log` 日志片段。请勿上传游戏本体、游戏程序集或包含个人信息的完整日志。提交代码前请阅读 [CONTRIBUTING.md](CONTRIBUTING.md)。

## 许可证与上游来源

- **项目自有代码与文档**采用 [MIT License](LICENSE)，版权归 NemuiNyan 与咕咕插件 contributors 所有。
- **轮盘与选项图集**采用 [plugin/Wheel-LICENSE.txt](plugin/Wheel-LICENSE.txt) 中的 MIT License，版权归咕咕插件 contributors 所有。
- **BepInEx 及其依赖**保留各自的上游许可证，主要为 GNU LGPL 2.1。它们不是本项目代码，也不适用 MIT。本项目不主张对上游运行时的所有权。

需要区分 Git 仓库与 GitHub Release 安装包的分发范围。

| 位置 | 是否包含 BepInEx 代码或二进制 | 说明 |
| --- | --- | --- |
| Git 仓库 `main` 分支 | 不包含 | 只保留上游许可证声明 `res/BepInEx-LICENSE.txt`、来源清单 `res/Sources.txt`、引用信息和本地构建脚本。源码历史不提交上游 DLL 或源码副本。 |
| 源码构建过程 | 临时获取，不提交 | `build.ps1` 从 BepInEx 官方固定版本构建下载压缩包，核对 SHA-256 后缓存到被忽略的 `build/`，解压到被忽略的目录，供编译与嵌入使用。 |
| GitHub Release 的 `GuguWheel.exe` | 包含，随安装器一并分发 | 安装器内嵌未经修改的官方 BepInEx 6.0.0-be.793 Unity Mono x64 运行时文件及默认配置，使用户无需另行配置。安装时还会将这些上游文件、上游许可证和来源清单部署到游戏目录，可单独查看或替换。这些文件继续受各自上游许可证约束。 |
| GitHub Release 的 `GuguWheel.dll` | 不包含 | 仅为本项目编译的插件文件，运行时通过外部引用使用已安装的 BepInEx 与 Harmony。 |

当前固定的上游版本为 **BepInEx 6.0.0-be.793（Unity Mono，win-x64，commit `dbc82f05b8ea34833de5b6a723eb60dd8398e0b1`）**。

- BepInEx 官方构建：<https://builds.bepinex.dev/projects/bepinex_be/793/BepInEx-Unity.Mono-win-x64-6.0.0-be.793%2Bdbc82f0.zip>
- BepInEx 对应源码：<https://github.com/BepInEx/BepInEx/tree/dbc82f05b8ea34833de5b6a723eb60dd8398e0b1>
- 随附组件包括 BepInEx、UnityDoorstop、HarmonyX、MonoMod、Mono.Cecil、SemanticVersioning、AssetRipper.Primitives 等，完整名称、链接与许可提示见 [res/Sources.txt](res/Sources.txt) 和安装目录下的 `BepInEx/GuguWheel-LICENSE.txt`、`BepInEx/GuguWheel-Sources.txt`。

仓库不包含《Draw & Guess》的游戏程序、美术或其他游戏资源，也不包含 Strokora 的程序文件。插件仅在运行时与本机游戏及 Strokora 交互。MIT 许可证中的软件按「原样」提供，不附带任何明示或暗示的担保，详见 [LICENSE](LICENSE)。