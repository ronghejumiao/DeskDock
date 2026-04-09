# DeskDock

DeskDock 是一个面向 Windows 的桌面容器式 Dock 工具。  
它将桌面组件附着在桌面层，支持用户自由创建 `container`，并在容器中管理应用入口。

## 当前能力

- 显示在桌面层，位于普通窗口下方
- 支持创建、编辑、删除桌面容器
- 支持在容器中添加应用入口
- 支持边缘停靠、悬停展开与延时收起
- 支持容器配置、应用入口管理与基础设置项

## 技术栈

- **语言**：C++17
- **UI**：Qt 6 Widgets
- **构建**：CMake
- **平台能力**：Win32 API
- **数据存储**：SQLite（通过 Qt Sql）

> 仓库中部分历史文档提到过 C# / WPF 方案，那是早期设计记录；当前主工程已是 **C++ + Qt 6 + Win32**。

## 项目结构

- `DeskDock/`：主程序源码
- `docs/`：项目文档、开发记录、构建说明
- `third_party/`：第三方依赖
- `CMakeLists.txt`：CMake 入口

## 构建环境

推荐环境：

- Windows 10 / 11
- Visual Studio 2022（含 C++ 桌面开发）
- Qt 6（MSVC 版本）
- CMake 3.21+

详细构建方式见：

- `D:\vsfiles\EdgeDock\DeskDock\docs\BuildAndRun_VSCode.md`

## 快速构建

```powershell
cd D:\vsfiles\EdgeDock\DeskDock

cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -D CMAKE_PREFIX_PATH=D:/qt/6.10.2/msvc2022_64

cmake --build build --config Debug --parallel
```

运行：

```powershell
.\build\Debug\DeskDock.exe
```

## 文档

- 项目概览：`D:\vsfiles\EdgeDock\DeskDock\docs\ProjectOverview.md`
- 功能概览：`D:\vsfiles\EdgeDock\DeskDock\docs\FeatureOverview.md`
- 目录结构：`D:\vsfiles\EdgeDock\DeskDock\docs\DirectoryStructure.md`
- 开发日志：`D:\vsfiles\EdgeDock\DeskDock\docs\DevelopmentLog.md`

## 第三方依赖

本项目当前包含并使用了以下第三方库：

- `FluentUI`
  - 位置：`D:\vsfiles\EdgeDock\DeskDock\third_party\FluentUI`
  - 用途：用于界面设计参考及相关 UI 能力支持
  - 上游项目：<https://github.com/zhuzichu520/FluentUI>

- `FramelessHelper`
  - 位置：`D:\vsfiles\EdgeDock\DeskDock\third_party\framelesshelper`
  - 用途：用于无边框窗口相关能力
  - 上游项目：<https://github.com/wangwenx190/framelesshelper>

相关第三方项目的许可证、版权与说明文件以各自上游仓库及 `third_party/` 目录中的原始文件为准。

## 当前阶段说明

当前版本已完成一轮桌面容器、配置流程、应用发现与设置项的集成，后续重点会继续放在：

- 稳定性与生命周期一致性
- 应用发现与启动兼容性
- 配置窗口与交互体验打磨
