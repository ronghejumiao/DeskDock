## 迁移背景概述

- 当前 C# WPF 项目：`EdgeDock`（目录：`d:\vsfiles\EdgeDock\EdgeDock`）
  - 技术栈：.NET 8.0 + WPF + Entity Framework Core 8.0 + SQLite
  - 主要能力：桌面容器区域管理（划区、保存、加载）、桌面图标隐藏与恢复、基础数据模型与持久化。
- 新 C++/Qt 项目：`DeskDock`（目录：`d:\vsfiles\EdgeDock\DeskDock`）
  - 技术栈：C++ + Qt（UI） + 原生 Win32 API（计划挂接 WorkerW 或桌面层）
  - docs 中已经规划了完整的功能与数据库设计，目标是成为最终桌面管理应用。

迁移目标：在保留 EdgeDock 已实现的“容器划区 + 数据持久化 + 桌面图标管理”能力的基础上，将其核心功能和数据模型逐步迁移到 C++/Qt 的 DeskDock 项目中，并在后续由 DeskDock 接管桌面宿主与 UI。

---

## 一、现有 EdgeDock（C# + WPF）已完成功能与架构

### 1. 数据模型与数据库（SQLite + EF Core）

文件参考：
- 模型定义：[DockContainer.cs](file:///d:/vsfiles/EdgeDock/EdgeDock/Models/DockContainer.cs)
- 数据上下文：[AppDbContext.cs](file:///d:/vsfiles/EdgeDock/EdgeDock/Data/Context/AppDbContext.cs)
- 仓储与工作单元：
  - [Repository.cs](file:///d:/vsfiles/EdgeDock/EdgeDock/Data/Repositories/Repository.cs)
  - [UnitOfWork.cs](file:///d:/vsfiles/EdgeDock/EdgeDock/Data/Repositories/UnitOfWork.cs)

当前实际实现的核心实体：
- `DockContainer`
  - 字段：
    - `Id` (Guid)
    - `Name`
    - `Description`
    - `ContainerMode`（枚举：Hover / Dock）
    - `DockSide`（枚举：Left / Right / Top / Bottom，可空）
    - `PositionX` / `PositionY`
    - `Width` / `Height`
    - `ZIndex`
    - `BackgroundColor`（可空）
    - `Opacity`
    - `IsVisible`
    - `CreatedAt` / `UpdatedAt`
  - 导航属性：
    - `ICollection<ContainerItem> ContainerItems`
    - `ICollection<Widget> Widgets`

其它实体（`LaunchItem`、`ContainerItem`、`Widget`、`UserSetting`、`UsageStatistic`）已经在 DeskDock 的 `docs/DatabaseDesign.md` 中详细规划，但在当前 EdgeDock 实现中重点使用的是 `DockContainer` 及其持久化。

### 2. 服务层与业务逻辑

目录：`EdgeDock/Services`

- `DesktopService`（桌面图标管理）
  - 使用 `Win32Helper` 进行桌面图标隐藏/显示及刷新：
    - `HideDesktop()`：隐藏桌面图标并记录状态
    - `ShowDesktop()`：恢复桌面图标并刷新
- `DrawingService`
  - 管理鼠标绘制矩形的状态与事件：
    - 开始绘制、更新矩形、完成绘制、结束绘制
  - 通过事件向 UI 通知当前绘制区域（Rect）
- `DockContainerService`
  - 基于 `IUnitOfWork` 的容器 CRUD 服务：
    - 获取全部容器 / 按 ID 获取
    - 创建新容器
    - 更新容器
    - 删除容器
    - 保存容器布局（位置与尺寸）
- `ContainerManagerService`
  - 更高层的容器管理：
    - 启动时从数据库加载容器列表
    - 提供容器集合给 UI
    - 响应新容器创建 / 删除事件
    - 对外发出 `ContainerCreated` / `ContainerDeleted` 事件
- `ConfigurationService`
  - 负责新建容器时的配置流程：
    - 接收临时 `DockContainer` 数据（位置、大小等）
    - 控制“配置遮罩 / 配置窗口”的模式（配置中 / 结束 / 取消）
    - 通过事件回调 `ConfigurationCompleted` / `ConfigurationCancelled` / `ConfigurationModeChanged`

### 3. UI 层：DesktopRootControl + 自定义控件

核心类：[DesktopRootControl.xaml.cs](file:///d:/vsfiles/EdgeDock/EdgeDock/DesktopRootControl.xaml.cs)

已实现行为：
- 启动流程
  - 构造时：
    - 创建 `DesktopService`、`DrawingService`
    - 创建 `AppDbContext`，`EnsureCreated()` 确保数据库存在
    - 构建 `UnitOfWork` 和 `DockContainerService`
    - 创建 `ContainerManagerService`、`ConfigurationService`
    - 订阅各类事件（绘图、容器管理、配置）
  - `Loaded` 事件：
    - 调用 `_desktopService.HideDesktop()` 隐藏桌面图标
    - 异步加载容器 `_containerManagerService.LoadContainersAsync()`
    - 为每个容器创建对应的 UI 控件（`Controls.DockContainer.DockContainer`），设置位置/大小/标签并加入 `MainCanvas`
  - `Unloaded` 事件：
    - 调用 `_desktopService.ShowDesktop()` 恢复桌面图标

- 容器创建与配置流程
  - 鼠标事件：
    - `MouseDown` / `MouseMove` / `MouseUp` 将位置传给 `DrawingService`
  - 绘制临时矩形：
    - `DrawingStarted`：显示 `TempDrawingRectangle`
    - `DrawingUpdated`：更新临时矩形位置与尺寸
    - `DrawingCompleted`：
      - 隐藏临时矩形
      - 基于最终矩形创建一个 `DockContainer` 数据对象（模式默认 Hover）
      - 调用 `_configurationService.StartContainerConfiguration(containerData, MainCanvas)`
  - 配置完成：
    - `ConfigurationCompleted` 事件中调用 `_containerManagerService.CreateContainerAsync(...)` 持久化容器
    - 创建成功后，`ContainerManagerService` 通过 `ContainerCreated` 事件通知 UI，`DesktopRootControl` 创建真正的容器控件并加入画布

- 容器删除
  - 容器控件内部触发 `ContainerDeleted` 事件
  - `DesktopRootControl` 中订阅该事件并调用 `_containerManagerService.DeleteContainerAsync(id)`
  - 删除成功后移除对应 UI 控件

### 4. 桌面宿主 / Win32 交互

文件：[Win32Helper.cs](file:///d:/vsfiles/EdgeDock/EdgeDock/Utils/Win32Helper.cs)、[App.xaml.cs](file:///d:/vsfiles/EdgeDock/EdgeDock/App.xaml.cs)

- `Win32Helper`
  - 提供桌面相关的 Win32 API 封装：
    - `GetDesktopListViewHandle`、`HideDesktopIcons`、`ShowDesktopIcons`、`RefreshDesktop`
    - `GetDesktopHostWindow`：复杂逻辑，用 0x052C + EnumWindows 等方法寻找合适的 WorkerW / 桌面宿主窗口
- `App.xaml.cs`
  - 使用 `HwndSource` 将 WPF `DesktopRootControl` 作为子窗口挂到桌面宿主上（目前尝试 WorkerW），并设置为全屏覆盖。

当前结论：Win32 桌面/WorkerW 挂载在 WPF 环境下存在严重兼容问题，已多轮尝试但 UI 在 WorkerW 下不可见，这是迁移到 C++/Qt 的直接动机之一。

---

## 二、DeskDock（C++/Qt）现有规划（docs）与 EdgeDock 已实现功能的对应关系

DeskDock 文档目录：`d:\vsfiles\EdgeDock\DeskDock\docs`

### 1. 功能侧的对应

参考：
- [ProjectOverview.md](file:///d:/vsfiles/EdgeDock/DeskDock/docs/ProjectOverview.md)
- [FeatureOverview.md](file:///d:/vsfiles/EdgeDock/DeskDock/docs/FeatureOverview.md)

DeskDock 规划的核心能力：
- 自定义区域管理（划区、命名、分类）
- 悬停模式与吸附收起模式
- 桌面小组件系统（规划中）
- 桌面图标隐藏、桌面清洁

EdgeDock 已实现部分与之对应：
- 已实现：
  - 在桌面上通过鼠标拖拽创建矩形区域（容器）
  - 容器的名称、模式（Hover/Dock）、位置、大小、可见性、ZIndex 的持久化
  - 启动时加载容器并在画布上还原 UI
  - 容器的删除操作与数据库同步
  - 启动/退出时的桌面图标隐藏/恢复
- 规划但尚未完整实现或仅有模型：
  - 容器中的应用启动项（LaunchItem）及其布局（ContainerItem）
  - 小组件系统（Widget）
  - 使用统计与智能整理（UsageStatistic）

结论：DeskDock 的文档规划比 EdgeDock 当前实现更全面，但 EdgeDock 已经有一套可运行的“容器划区 + 持久化 + 桌面清洁”基础，可直接迁移到 C++/Qt。

---

## 三、迁移总体策略

### 1. 优先迁移的模块（从“能跑起来”角度）

优先顺序建议：
1. 数据模型与数据库结构（DockContainer 等）
2. 容器创建 / 加载 / 删除的核心流程
3. 桌面宿主层（WorkerW / 桌面窗口）与 Qt 主窗口绑定
4. 桌面图标隐藏/恢复逻辑

理由：
- 先保证“容器划区 + 保存 + 重新打开还能看到”的核心闭环在 DeskDock 中可用；
- UI 细节和高级特性（吸附动画、小组件、智能整理）可以在此基础上逐步实现。

### 2. 技术层面的迁移方向

- 数据层：
  - DeskDock 继续使用 SQLite 作为本地数据库（可复用 `docs/DatabaseDesign.md` 方案）。
  - 可选择：
    - 方案 A：C++ 直接使用 SQLite（如 `sqlite3` C API 或 Qt 的 `QSqlDatabase`）；
    - 方案 B：保持一个 .NET 数据服务进程，负责 EF Core 和复杂查询，DeskDock 通过 IPC 调用（后期再考虑）。
  - 由于 DeskDock 已规划使用 EF Core，当前更现实的做法是：
    - 延续现有 EF Core 模型与数据库设计，在 C# 层做一个数据迁移/初始化工具；
    - C++/Qt 侧优先只读容器信息（位置/大小/模式），后续再补写入能力。

- UI 层：
  - 在 DeskDock 中，用 Qt 的主窗口/无边框窗口，结合 Win32 API 挂到 WorkerW / 桌面层；
  - EdgeDock 中的 `DesktopRootControl + MainCanvas` 的交互逻辑需要重写为 Qt 的：
    - 主窗口 + 自定义绘制/控件（例如 `QWidget` + `paintEvent` 或 `QGraphicsScene`）；
    - 鼠标拖拽创建矩形区域（`mousePressEvent` / `mouseMoveEvent` / `mouseReleaseEvent`）；
    - 容器控件（类似 `DockContainer`）对应 Qt 自定义 widget。

---

## 四、按模块拆解的迁移建议

### 1. 容器数据与数据库

**现状（EdgeDock）：**
- `DockContainer` 模型定义清晰，字段与 DeskDock 的 `DatabaseDesign.md` 基本一致。
- EF Core 已经负责创建和维护 SQLite 数据库。

**迁移建议：**
- 在 C++/Qt 侧定义等价的容器数据结构：
  - `struct DockContainer { QUuid id; QString name; ... }`
- 数据库层：
  - 直接采用 DeskDock 文档中定义的 SQLite 表结构；
  - 确认 EdgeDock 当前数据库文件的位置和表结构，与 DeskDock 设计是否完全一致：
    - 如果一致：DeskDock 可直接复用同一个数据库文件；
    - 如果不一致：编写一次性迁移脚本/工具，将 EdgeDock 的数据迁移到 DeskDock 的新结构。

### 2. 容器创建与交互逻辑

**现状（EdgeDock）：**
- 通过 `DesktopRootControl` + `DrawingService` 完成：
  - 鼠标拖拽 → 临时矩形 → 容器配置 → 容器保存 → UI 重建。

**迁移建议（DeskDock Qt）：**
- 在 Qt 主窗口中实现：
  - 在桌面覆盖窗口上捕获鼠标事件：
    - `mousePressEvent`：记录起点；
    - `mouseMoveEvent`：更新临时矩形（使用半透明 `QPainter` 或 overlay widget）；
    - `mouseReleaseEvent`：完成矩形 → 弹出配置对话框。
  - 配置对话框：
    - 读取/编辑容器名称、模式（Hover/Dock）、吸附方向等；
    - 确认后写入 SQLite，并将新容器加入当前 UI。
  - 与 EdgeDock 对应：
    - EdgeDock 的 `DrawingService` 和 `ConfigurationService` 的事件流，可以作为行为参考，迁移为 Qt 信号/槽。

### 3. 容器呈现与布局

**现状（EdgeDock）：**
- `MainCanvas` 上用 `DockContainer` UserControl 呈现容器，使用 `Canvas.SetLeft/Top` 控制位置，宽高直接设定。

**迁移建议（DeskDock Qt）：**
- 选择合适的 UI 模式：
  - 方案 A：每个容器是一个 `QWidget` 子控件，直接设置 `setGeometry(x, y, w, h)`；
  - 方案 B：使用 `QGraphicsScene` + `QGraphicsRectItem` + 自定义 item 支持拖拽、缩放。
- 容器属性（名称、模式、透明度、背景色等）在 Qt 中对应：
  - 名称：标题文本 / 标签；
  - 模式：Hover/Dock 影响交互和动画逻辑；
  - 透明度：`setWindowOpacity` 或在绘制时使用透明画刷；
  - 背景色：Qt 颜色（`QColor`）；
  - ZIndex：`raise()` / `lower()` 或 `setZValue()`。

### 4. 桌面图标与桌面宿主

**现状（EdgeDock）：**
- `DesktopService` + `Win32Helper`:
  - 通过 Shell / Win32 API 隐藏/显示桌面图标；
  - 通过复杂逻辑尝试找到 WorkerW 并将 WPF 窗口挂载其上（目前 WPF 在 WorkerW 下不可见）。

**迁移建议（DeskDock）：**
- 在 C++/Qt 中直接使用 Win32 API 实现：
  - FindWindow / FindWindowEx / SendMessageTimeout（0x052C）；
  - 找到 Progman 子 WorkerW；
  - `SetParent(hQtWindow, hWorkerW)`；
  - 控制窗口样式：避免 layered / 透明冲突，使用普通 Win32 窗口 + Qt 的绘制。
- 桌面图标隐藏/恢复：
  - 可直接复用 EdgeDock 里的逻辑（用 C++/Win32 重写），行为与当前一致。

---

## 五、按功能划分的迁移阶段

下面的阶段是“按功能块”来拆分迁移顺序，尽量对齐 `DeskDock/docs/DevelopmentLog.md` 和 `FeatureOverview.md` 中已经描述/实现的功能，保证每一阶段都是一个可独立验证的功能集合。

### 阶段 1：桌面环境与基础 UI

目标：先把“桌面外壳 + 顶部按钮栏 + 图标隐藏/恢复”这一整块打通，让 DeskDock 至少具备基础的桌面宿主能力和退出通路。

- 桌面宿主与透明全屏窗口
  - 参考 DevelopmentLog 中“透明全屏窗口”部分：
    - 创建无边框、透明背景、最大化覆盖屏幕的主窗口（或主宿主）。
    - 确保窗口覆盖桌面但不干扰系统任务栏的正常使用。
  - 对应 EdgeDock 中：
    - `DesktopRootControl` 被挂到桌面宿主窗口（当前通过 `HwndSource` 完成）。
- 桌面图标隐藏/恢复
  - 参考 DevelopmentLog 中的 Win32Helper 与 DesktopService 实现：
    - 使用 Progman → SHELLDLL_DefView → SysListView32 的查找方式精确定位桌面图标列表。
    - 在应用启动时调用“隐藏桌面图标”，退出时恢复。
  - 对应 EdgeDock 中：
    - `DesktopService.HideDesktop()` / `ShowDesktop()` 与 `Win32Helper` 的封装。
- 顶部按钮容器（ButtonContainer）
  - 参考 DevelopmentLog 的“按钮界面改进”：
    - 右上角圆角按钮容器，包含“编辑 / 设置 / 退出”三个按钮。
    - 使用统一的样式（圆角、半透明背景、悬停变深）和 SVG 图标。
  - 对应 EdgeDock 中：
    - `Controls/ButtonContainer` 自定义控件及其样式。

验收标准：
- 启动 DeskDock 时：
  - 能看到透明覆盖窗口和右上角按钮容器。
  - 桌面图标自动隐藏（壁纸仍可见）。
- 点击退出按钮：
  - 应用正常退出，并恢复桌面图标。

### 阶段 2：数据层与容器基础模型

目标：让 DeskDock 具备与 EdgeDock 同级的“容器数据持久化”能力，为后续所有交互打基础。

- 数据库与实体模型
  - 参考 `DeskDock/docs/DatabaseDesign.md` 和 DevelopmentLog 的“数据库设计修正 / 数据层实现”：
    - 实现或复用以下实体：`DockContainer`、`LaunchItem`、`ContainerItem`、`Widget`、`UserSetting`、`UsageStatistic`。
    - 使用 SQLite 作为本地数据库，路径放在用户 AppData（与 EdgeDock 一致或可兼容）。
  - 对应 EdgeDock 中：
    - [DockContainer.cs](file:///d:/vsfiles/EdgeDock/EdgeDock/Models/DockContainer.cs) + `AppDbContext` + 相关 DbSet。
- Repository + UnitOfWork 数据访问层
  - 参考 DevelopmentLog 的“数据层实现”和目录结构：
    - 通用 `Repository<T>`、专用仓储（如 `DockContainerRepository`）、`UnitOfWork`。
    - 支持异步 CRUD、查询、事务。
  - 对应 EdgeDock 中：
    - `Data/Repositories` 下的接口与实现。
- 容器数据服务与管理服务
  - 参考 DevelopmentLog 的“数据库层解耦重构”：
    - `DockContainerService`：对容器实体进行业务层封装。
    - `ContainerManagerService`：对外提供容器管理接口和 `ContainerCreated` / `ContainerDeleted` 事件。
  - 对应 EdgeDock 中：
    - `Services/DockContainerService` 与 `Services/ContainerManagerService`。

验收标准：
- 启动时：
  - 如果数据库不存在能自动创建。
  - 能从数据库中读取已有容器列表（即使暂时还不画 UI，也能在日志中看到数据）。
- 具备基础的容器 CRUD 接口，可在后续阶段被 UI 调用。

### 阶段 3：编辑模式与容器绘制/删除（基础交互）

目标：让 DeskDock 像当前 EdgeDock 一样，支持通过“编辑模式 + 拖拽绘制”创建容器，并能删除容器，形成最小可用交互闭环。

- 编辑模式切换
  - 参考 DevelopmentLog 中“绘制功能实现”的编辑模式：
    - 顶部按钮栏中的“编辑”按钮切换普通模式/编辑模式。
    - 编辑模式下按钮显示状态改变（例如保持 hover 状态或显示“退出编辑”按钮）。
  - 对应 EdgeDock：
    - `ButtonContainer` 中的 EditMode 状态与 `EditModeChanged` 事件。
- 拖拽绘制临时矩形
  - 参考 DevelopmentLog 的鼠标事件实现：
    - 在主画布或主窗口上监听鼠标 `Down/Move/Up`。
    - 记录起点，拖拽过程中显示虚线边框的临时矩形（`TempDrawingRectangle` 概念）。
    - 施加最小尺寸限制（例如 50×50）。
  - 对应 EdgeDock：
    - `DrawingService` 以及 `DesktopRootControl` 中的鼠标事件与 `TempDrawingRectangle`。
- 容器控件与样式
  - 参考 DevelopmentLog 的“容器样式设计”：
    - 半透明白色背景（如 #40FFFFFF）、圆角、模糊效果、浅边框。
    - 容器上显示名称标签。
  - 对应 EdgeDock：
    - `Controls/DockContainer` 自定义控件的样式和布局。
- 右键删除容器
  - 参考 DevelopmentLog 的“右击删除功能”：
    - 容器支持右键菜单删除。
    - 删除时同时更新 UI 和数据库。
  - 对应 EdgeDock：
    - 容器控件中的 `ContainerDeleted` 事件与 `ContainerManagerService.DeleteContainerAsync`。

验收标准：
- 进入编辑模式后：
  - 拖拽能够看到虚线预览矩形。
  - 松开鼠标后，屏幕上出现一个具备样式的容器控件。
- 重启应用：
  - 新建的容器仍然存在（数据持久化成功）。
- 右键删除容器：
  - UI 中消失，数据库记录同步删除。

### 阶段 4：完整容器配置流程与智能定位

目标：从“直接创建容器”升级为“先绘制再配置”，实现 FeatureOverview 中描述的“智能配置引导”体验。

- 配置遮罩与聚焦效果
  - 参考 DevelopmentLog “完整的容器配置流程实现”：
    - 在进入配置流程时显示半透明遮罩。
    - 当前容器区域保留透明“洞”，帮助用户聚焦。
- 配置窗口
  - 内容：
    - 容器名称、描述。
    - 模式选择（悬停 / 吸附 Dock）。
    - 吸附方向（上/下/左/右，仅在 Dock 模式下可选）。
  - 逻辑：
    - 保存：调用容器数据服务将配置写入数据库。
    - 取消：丢弃临时容器。
- 智能窗口定位
  - 参考 DevelopmentLog 中的 `CalculateBestWindowPosition` 思路：
    - 配置窗口应自动选择在容器四周中不遮挡容器的位置。
    - 在屏幕边缘时进行位置修正，避免超出屏幕。
- 配置流程解耦
  - 参考 DevelopmentLog “配置流程解耦重构”：
    - 使用 `ConfigurationService` 管理配置状态与事件：
      - `ConfigurationCompleted`
      - `ConfigurationCancelled`
      - `ConfigurationModeChanged`
    - UI 仅负责订阅事件并更新界面。

验收标准：
- 在编辑模式下拖拽创建容器后：
  - 自动进入配置流程，显示遮罩和配置窗口。
  - 完成配置后容器属性（名称、模式、吸附方向等）能正确保存并在下次启动时还原。
  - 取消配置不会留下无效容器。

### 阶段 5：高级行为与智能功能

目标：实现 FeatureOverview 中描述的高级桌面管理能力，让 DeskDock 超越当前 EdgeDock 的功能范围。

- 容器工作模式细化
  - 悬停模式（Hover）：
    - 容器固定在当前位置，始终可见，可调透明度。
  - 吸附收起模式（Dock）：
    - 容器自动吸附到屏幕边缘。
    - 非悬停时收起为细条或图标，悬停展开，鼠标移开后收起。
- 容器内容与应用启动
  - 按照 `LaunchItems` 和 `ContainerItems` 设计：
    - 在容器内部放置应用启动项、文件、快捷操作。
    - 支持拖拽调整顺序、简单布局。
- 小组件系统
  - 依据 `Widgets` 表和实体：
    - 支持时钟、天气等小组件，作为容器内部元素。
- 使用统计与智能推荐
  - 结合 `UsageStatistics` 和 `UserSettings`：
    - 记录启动次数、使用时长、最近使用时间。
    - 后续可基于统计信息做智能排序、推荐布局等。
- 多显示器与布局管理
  - 对齐 FeatureOverview 中的“多显示器支持”和“布局管理”：
    - 支持在多屏之间移动容器。
    - 支持布局保存/恢复，便于切换工作场景。

验收标准：
- 容器模式、内容、小组件、统计等能协同工作，满足 FeatureOverview 中描述的典型使用场景。
- 对已有 EdgeDock 功能全部覆盖，并在 DeskDock 中完成扩展。

---

## 六、后续备注

- EdgeDock 当前 C# 代码仍然有参考价值：
  - 数据模型和 EF Core 配置可直接视为 DeskDock 的“后端模型规范”；
  - 服务层（ContainerManagerService、DrawingService、DesktopService）的行为可以逐段对照迁移为 Qt 的类与信号/槽。
- 迁移过程中建议：
  - 保留 EdgeDock 项目作为行为参考与数据迁移工具；
  - DeskDock 中逐模块替代，避免一次性重写所有功能。
