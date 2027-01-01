# 维护与发布说明

## 版本记录

- 安装助手版本为 `1.2.1`，显示在 `ui/view.inl` 的界面与更新说明中。`wheel.rc` 目前只编入图标和内嵌资源，未设置 Windows `VERSIONINFO` 文件属性。
- 游戏内插件程序集版本为 `1.0.0`，记录在 `plugin/GuguWheel.csproj` 与 `plugin/WheelPlugin.cs` 的 `[BepInPlugin]` 中。它与安装助手的发布版本分别维护。
- GitHub Release 标签使用应用发布版本，例如 `v1.2.1`。调整任一版本时，请同时检查安装助手更新说明页、README 与 Release 文案。

## 源码与依赖边界

- Git 仓库只提交本项目自有源码、文档、美术、上游许可证文本与来源清单。不要提交游戏程序集、Strokora 程序、BepInEx/Harmony/MonoMod 等第三方 DLL、XML、默认配置或压缩包。
- `.gitignore` 已排除 `build/`、`res/*.dll`、`res/winhttp.dll`、`res/*.xml`、doorstop 配置、插件输出与安装器输出。不要用强制添加绕过这些规则。
- `build.ps1` 从 `res/Sources.txt` 指定的官方地址获取固定版本的 BepInEx，并校验 SHA-256。升级上游版本时需要同时更新下载地址、提交号、哈希、`items.inc`、`wheel.rc`、`res/BepInEx-LICENSE.txt`、`res/Sources.txt` 与 README 中的版本说明。
- GitHub Release 的完整安装器需要包含配套运行时。源码仓库不保存这些二进制，与 Release 随附完整安装器并不冲突。发布前复核上游许可证与来源清单已嵌入安装器并会部署到游戏目录。

## 构建与验证

1. 在 Windows x64 上准备 Visual Studio C++ 桌面工具、Windows SDK、.NET SDK、PowerShell 7，以及已安装的游戏目录。
2. 执行 `pwsh -NoProfile -File ./build.ps1 -GameDir '<游戏 beta 目录>' -Test`，确认插件与安装器零错误构建，内置测试输出 `PASS`。可选的旧版迁移夹具缺失时会显示 `SKIP`，发布说明中不要把它写成已执行的迁移验证。
3. 在真实游戏目录手动验证安装、升级、快捷键修改、普通卸载及高级卸载。高级卸载遇到被修改的加载文件或额外核心文件时应拒绝执行。测试时不要拿含有未保存作品的游戏进程做强制操作。
4. 检查 `release/GuguWheel.exe` 能启动、显示 1.2.1、识别当前游戏，并能读取内嵌的使用教程与许可证。

## 文档图片

- 轮盘展示图由 `python tools/render_wheel_preview.py` 从 `plugin/Wheel.png`、`plugin/WheelOptions.png` 按 `plugin/BrushWheel.cs` 的布局离线渲染。不要用手绘示意图或网上找来的截图代替，也不要把离线渲染图描述成真实游戏截图。
- 脚本顶部的名称、ID、半径、角度、旋转、透明度与字体参数是 C# 界面的镜像。修改轮盘布局或标签后，请同步修改脚本并重新生成三张图，检查图标、扇区方向、高亮位置、中文标题与边界。
- 安装助手截图来自原生界面的渲染输出。透明 PNG 转成不透明文档图时请先合成到文档底色，避免透明区域变黑。

## 发布清单

1. 确认 `git status` 干净，提交历史与发布说明准确。不要把开发过程中的临时预览、测试夹具或错误图片留在历史中。
2. 运行离线渲染器，提交 `docs/images/wheel.png`、`wheel-eraser.png`、`wheel-selection.png` 的最终版本。
3. 重新构建并测试，记录最终 `release/GuguWheel.exe` 与 `plugin/bin/Release/GuguWheel.dll` 的文件大小和 SHA-256。不要发布先前缓存或改名的旧安装器。
4. 创建或移动版本标签到发布提交，推送 `main` 与标签。
5. 编辑对应 GitHub Release。主下载为 `GuguWheel.exe` 完整安装器，说明其内嵌 BepInEx 6.0.0-be.793 Unity Mono x64 运行时且无需联网。`GuguWheel.dll` 仅作为已有 BepInEx 环境的高级用户可选附件，并明确它不包含运行时。
6. 在 Release 正文中写明安装步骤、主要功能、项目 MIT 许可、内嵌第三方运行时的上游许可与来源，以及最终 SHA-256。上传完成后通过 GitHub API 或发布页面核对资产名称、大小、状态与摘要，并下载校验。