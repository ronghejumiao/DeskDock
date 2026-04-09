# DeskDock：使用 VS 生成器在 VSCode 下构建与运行（Windows）

本文档面向本仓库当前的 CMake 工程（Qt 6 + MSVC），推荐使用 Visual Studio 生成器进行多配置构建（Debug/Release）。

## 前置条件

- Visual Studio 2022（含 C++ 桌面开发组件）
- Qt 6（本项目示例：`D:\qt\6.10.2\msvc2022_64`）
- CMake 3.21+（建议 3.28+）
- （可选）VSCode + 扩展：CMake Tools、C/C++

## 命令行构建（推荐，最稳定）

在 PowerShell 中执行（确保使用 VS Developer Shell 环境）：

```powershell
# 进入项目根目录
cd D:\vsfiles\EdgeDock\DeskDock

# 进入 VS Developer Shell（按你的 VS 安装路径调整）
& "D:\vs\Common7\Tools\Launch-VsDevShell.ps1" -VsInstallationPath "D:\vs" -SkipAutomaticLocation -HostArch amd64 -Arch amd64 | Out-Null

# 生成 VS 工程（多配置）
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -D CMAKE_PREFIX_PATH=D:/qt/6.10.2/msvc2022_64

# 构建 Debug
cmake --build build --config Debug --parallel

# 构建 Release（可选）
# cmake --build build --config Release --parallel
```

如果你想临时关闭 FramelessHelper（用于排查第三方问题）：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -D CMAKE_PREFIX_PATH=D:/qt/6.10.2/msvc2022_64 `
  -D DESKDOCK_WITH_FRAMELESSHELPER=OFF
```

## 运行方式

### 直接运行（开发机）

Debug 默认输出：

```powershell
.\build\Debug\DeskDock.exe
```

Release 默认输出：

```powershell
.\build\Release\DeskDock.exe
```

注意：运行时需要能找到 Qt 的 DLL。最简单方式是把 Qt 的 `bin` 加到当前终端的 `PATH`：

```powershell
$env:PATH = "D:\qt\6.10.2\msvc2022_64\bin;$env:PATH"
.\build\Debug\DeskDock.exe
```

### 生成可运行目录（部署到空文件夹）

Qt 自带 `windeployqt.exe`，可以把运行所需 DLL/插件拷贝到 exe 同目录，便于双击运行或打包：

```powershell
# Debug
D:\qt\6.10.2\msvc2022_64\bin\windeployqt.exe .\build\Debug\DeskDock.exe

# Release（可选）
# D:\qt\6.10.2\msvc2022_64\bin\windeployqt.exe .\build\Release\DeskDock.exe
```

## 在 VSCode 里构建与运行

### 方式 A：使用 CMake Tools 扩展（推荐）

1. VSCode 打开文件夹：`D:\vsfiles\EdgeDock\DeskDock`
2. 安装扩展：CMake Tools、C/C++
3. 在 VSCode 底部状态栏：
   - 选择 Kit：MSVC x64（来自 VS 2022）
   - 选择配置：Debug/Release
4. 配置/生成：CMake Tools 会触发 configure
5. 构建：点击 Build
6. 运行：
   - 方式 1：点击 “Run”/“Debug” 按钮（如果 CMake Tools 已识别可执行目标）
   - 方式 2：在终端直接运行 `build\Debug\DeskDock.exe`

给 CMake Tools 提供 Qt 路径（两种常见做法，任选其一）：

- 在命令行 configure 时传 `-D CMAKE_PREFIX_PATH=...`（见上文）
- 或在 VSCode 里把 configure 参数加入到 CMake Tools 的配置中（扩展的 “Configure Args”）

### 方式 B：不依赖扩展，纯终端

直接使用“命令行构建”小节的命令即可，VSCode 只作为编辑器。

## Known Issue: Debug Mode App Launch Differences

When launching DeskDock via VSCode + CMake Tools **Debug**, some external apps may fail to launch even though
they work when running `DeskDock.exe` directly. See:

- `docs/VSCodeDebug_AppLaunch_Issue.md`
