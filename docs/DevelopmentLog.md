# DeskDock 项目开发日志

## 项目信息

- **项目名称**：DeskDock
- **项目类型**：桌面管理应用程序
- **开发框架**：C++ + Qt 6 (Widgets) + Win32 API
- **开发模式**：Qt Widgets（信号/槽）
- **开始日期**：2026-02-09
- **当前版本**：v0.1.0-alpha

> 说明：2026-02-09 ～ 2026-02-10 的记录包含了 EdgeDock（C# + WPF）阶段的探索结论；自 2026-02-11 起，DeskDock 正式以 C++/Qt 为主实现，并以迁移计划为准逐步接管核心功能。

---

## 开发日志

### 2026-04-07

#### 本轮整体更新摘要
- **设置面板完善**
  - 新增停靠容器展开后的停留时间设置，支持小数秒输入，并补充异常输入兜底。
  - 设置界面新增“保存 / 取消”，改为保存后统一生效。
  - 新增容器图标大小设置，并同步到容器显示刷新链路。

- **容器交互增强**
  - 编辑态下为每个应用入口增加右上角删除按钮，可直接移除对应入口。
  - 容器停靠展开/收起延时改为读取设置项动态刷新。

- **配置窗口与添加应用窗口重构**
  - `Configuration Window` 改为更清晰的分区卡片布局。
  - “添加应用”窗口去除重复预览，统一为“勾选即预览、完成后保留”的交互。
  - 手动添加文件 / 目录 / URL 改为直接加入，减少重复确认步骤。
  - 为添加应用窗口补充右上角关闭按钮，并优化窗口相对主配置窗的避让与贴边定位。

- **应用发现与列表体验优化**
  - 进入全局编辑模式后即预热应用发现流程，应用搜索改为异步加载。
  - 同一轮编辑模式内复用应用发现结果，避免重复检索。
  - 搜索输入增加防抖，清空搜索词时不再重新扫描来源。
  - 处理了同名重复入口、已添加项白图标、列表图标补全等问题。

- **窗口与遮罩稳定性修复**
  - 修复配置流程中 mask、container、configuration window、添加应用窗口状态不同步的问题。
  - 当配置窗口异常隐藏、配置取消、绘制失败或流程中断时，统一收口瞬时子窗口并清理遮罩。

- **样式与可用性修复**
  - 修复配置窗口下拉框弹层文字不可见的问题。
  - 优化添加应用窗口打开时的“正在检索应用”提示显示时机。

#### 当前阶段结论
- 项目已完成从基础桌面停靠能力到“容器配置 / 应用入口管理 / 设置项完善 / 编辑态交互增强”的一轮集成。
- 当前代码重点已转向：稳定性、生命周期一致性、应用发现体验，以及配置流程的整体可用性打磨。

### 2026-02-09

#### 1. 项目初始化
- **创建项目目录结构**：按照MVVM架构设计完整的项目目录
- **创建项目文档**：
  - ✅ ProjectOverview.md - 项目概述
  - ✅ DirectoryStructure.md - 目录结构说明  
  - ✅ DevelopmentPlan.md - 开发计划
  - ✅ DevelopmentLog.md - 开发日志（本文档）

#### 2. 技术决策
- **架构选择**：采用单窗口覆盖架构，整个应用只有一个无边框透明窗口覆盖整个屏幕
- **开发框架**：使用 C# + WPF (.NET 8.0) 作为开发框架
- **设计模式**：采用 MVVM 架构模式实现组件解耦

#### 3. 基础功能实现
- **透明全屏窗口**：创建无边框、透明背景、最大化覆盖屏幕的主窗口
- **桌面图标隐藏功能**：
  - ✅ 创建 Win32Helper 类，封装 Windows API
  - ✅ 实现 IDesktopService 接口和 DesktopService 类
  - ✅ 使用正确的窗口查找方法：Progman → SHELLDLL_DefView → SysListView32
  - ✅ 程序启动时自动隐藏桌面图标
  - ✅ 程序退出时自动恢复桌面图标
  - ✅ 添加退出按钮，方便用户关闭程序

#### 技术实现细节

**窗口查找方法探索过程**：

1. **初始方法失败**：
   - 尝试使用 `FindWindow("Progman", "")` 查找桌面父窗口，返回句柄为 0
   - 说明在 Windows 10/11 系统中，传统的 Progman 查找方法可能不适用

2. **多方法尝试**：
   - **方法1**：直接查找 Progman 窗口（失败）
   - **方法2**：枚举 WorkerW 窗口查找 SHELLDLL_DefView（失败）
   - **方法3**：直接查找 SHELLDLL_DefView 窗口（失败）

3. **调试发现**：
   - 虽然找到了 SHELLDLL_DefView 窗口（句柄 65896），但无法找到其子窗口 SysListView32
   - 问题在于窗口标题的匹配

**最终解决方案**：

通过研究 Windows 桌面窗口结构，发现正确的查找方法：

```csharp
// 1. 查找桌面父窗口（使用正确的窗口标题）
IntPtr progman = FindWindow("Progman", "Program Manager");

// 2. 查找桌面图标容器窗口
IntPtr shellDllDefView = FindWindowEx(progman, IntPtr.Zero, "SHELLDLL_DefView", "");

// 3. 查找桌面图标列表视图（使用正确的窗口标题）
IntPtr listView = FindWindowEx(shellDllDefView, IntPtr.Zero, "SysListView32", "FolderView");
```

**关键发现**：
- `Progman` 窗口的标题必须是 `"Program Manager"`，而不是空字符串
- `SysListView32` 窗口的标题必须是 `"FolderView"`，而不是空字符串
- 这是 Windows 桌面图标的标准化窗口结构

**图标隐藏机制**：
- 使用 `ShowWindow(hWnd, SW_HIDE)` 隐藏桌面图标列表视图
- 使用 `ShowWindow(hWnd, SW_SHOW)` 恢复显示
- 在 DesktopService 中维护状态管理，避免重复操作

**技术要点**：
- 该方法与 Windows 系统"右键取消勾选显示桌面图标"的功能完全一致
- 只隐藏桌面图标（SysListView32），不影响桌面壁纸
- 使用 `SHChangeNotify` 刷新桌面，确保图标显示状态正确更新

#### 测试结果
- 程序启动后成功隐藏桌面图标，保持桌面壁纸可见
- 程序退出后成功恢复桌面图标显示
- 退出按钮功能正常，用户可以随时关闭程序
- 透明窗口效果良好，用户可以看到完整的桌面背景

#### 4. 按钮界面改进

**功能需求**：
- ✅ 移除原有的单一退出按钮
- ✅ 实现三个按钮：编辑、设置、退出
- ✅ 使用 SVG 图标作为按钮内容
- ✅ 按钮布局：右上角，圆角长方形容器，横向排列
- ✅ 实现鼠标悬停效果：浅色背景（不悬停）→深色背景（悬停）
- ✅ 遵循项目目录结构，实现组件解耦

**技术实现**：

1. **创建自定义控件**：
   - 在 `Controls/ButtonContainer/` 目录下创建 `ButtonContainer` 控件
   - 实现 XAML 界面和代码逻辑分离
   - 使用样式和模板实现统一的外观

2. **SVG 图标处理**：
   - 将 SVG 文件迁移到 `Resources/Icons/` 目录
   - 将 SVG 转换为 WPF Path 元素的 Data 属性
   - 实现图标样式统一管理

3. **界面设计**：
   - 使用圆角边框作为按钮容器
   - 实现鼠标悬停状态变化
   - 按钮间距和布局优化

4. **功能实现**：
   - 退出按钮：关闭应用程序，恢复桌面图标
   - 编辑按钮：预留编辑功能接口（TODO）
   - 设置按钮：预留设置功能接口（TODO）

**关键代码**：

```xml
<!-- 按钮容器样式 -->
<Style x:Key="ButtonContainerStyle" TargetType="Border">
    <Setter Property="Background" Value="#20FFFFFF"/>
    <Setter Property="CornerRadius" Value="12"/>
    <Setter Property="Padding" Value="8"/>
    <Style.Triggers>
        <Trigger Property="IsMouseOver" Value="True">
            <Setter Property="Background" Value="#40FFFFFF"/>
        </Trigger>
    </Style.Triggers>
</Style>
```

**测试结果**：
- 按钮容器成功显示在右上角
- 鼠标悬停效果正常
- 退出功能正常工作
- 组件解耦，便于维护和扩展

#### 5. 数据库设计修正

**问题发现**：
- 原设计中的"快捷方式"表会创建真实桌面快捷方式文件
- 这会导致用户桌面被污染，不符合应用设计理念

**修正方案**：
- ✅ 将 `Shortcuts` 表重命名为 `LaunchItems`（应用启动项表）
- ✅ 修改字段名：`ShortcutId` → `LaunchItemId`
- ✅ 修改实体类：`Shortcut` → `LaunchItem`
- ✅ 设计理念：只记录应用程序路径，通过代码启动，不创建真实快捷方式

**修正后的数据库设计**：

```sql
-- 应用启动项表 (LaunchItems)
CREATE TABLE LaunchItems (
    Id GUID PRIMARY KEY,
    Name NVARCHAR(100) NOT NULL,
    FilePath NVARCHAR(500) NOT NULL,
    Arguments NVARCHAR(500) NULL,
    WorkingDirectory NVARCHAR(500) NULL,
    IconPath NVARCHAR(500) NULL,
    IconData BLOB NULL,
    Description NVARCHAR(500) NULL,
    Category NVARCHAR(50) NULL,
    Tags NVARCHAR(500) NULL,
    LaunchCount INT NOT NULL DEFAULT 0,
    LastLaunchedAt DATETIME NULL,
    CreatedAt DATETIME NOT NULL,
    UpdatedAt DATETIME NOT NULL
);
```

**设计优势**：
- 避免在用户桌面创建不必要的快捷方式文件
- 通过程序路径直接启动应用程序
- 支持启动参数和工作目录配置
- 便于应用管理和分类

#### 6. 数据层实现

**架构设计**：
- ✅ 按照 `DirectoryStructure.md` 中的目录结构实现
- ✅ 采用 Repository 模式和 Unit of Work 模式
- ✅ 实现数据访问层的解耦和可测试性

**目录结构**：
```
Data/
├── Context/           # 数据库上下文
│   └── AppDbContext.cs
├── Repositories/      # 数据仓库
│   ├── Interfaces/   # 仓储接口
│   └── *.cs         # 仓储实现
└── Migrations/       # 数据库迁移
```

**实现内容**：

1. **数据模型**：
   - `DockContainer` - 容器实体
   - `LaunchItem` - 启动项实体
   - `ContainerItem` - 容器内容关联实体
   - `Widget` - 小组件实体
   - `UserSetting` - 用户设置实体
   - `UsageStatistic` - 使用统计实体

2. **仓储接口**：
   - `IRepository<T>` - 通用仓储接口
   - `IDockContainerRepository` - 容器仓储接口
   - `ILaunchItemRepository` - 启动项仓储接口
   - `IContainerItemRepository` - 容器内容关联仓储接口

3. **仓储实现**：
   - `Repository<T>` - 通用仓储实现
   - `DockContainerRepository` - 容器仓储实现
   - `LaunchItemRepository` - 启动项仓储实现
   - `ContainerItemRepository` - 容器内容关联仓储实现

4. **工作单元**：
   - `IUnitOfWork` - 工作单元接口
   - `UnitOfWork` - 工作单元实现
   - 支持事务管理和批量操作

**技术特性**：
- 使用 Entity Framework Core 8.0
- SQLite 数据库，存储在用户 AppData 目录
- 自动创建数据库和目录
- 支持数据验证和索引优化
- 实现级联删除和数据一致性

**关键代码示例**：

```csharp
// 启动项仓储接口
public interface ILaunchItemRepository : IRepository<LaunchItem>
{
    Task<IEnumerable<LaunchItem>> GetByCategoryAsync(string category);
    Task<IEnumerable<LaunchItem>> GetMostUsedAsync(int count);
    Task IncrementLaunchCountAsync(Guid id);
    Task<IEnumerable<LaunchItem>> SearchAsync(string keyword);
}
```

**测试结果**：
- 数据模型定义正确
- 仓储接口设计合理
- 数据库上下文配置正确
- 支持依赖注入和单元测试

#### 7.绘制功能实现

**功能需求**：
- 实现编辑模式下的鼠标拖拽绘制容器功能
- 支持实时绘制预览和中间状态显示
- 实现容器样式（白色模糊透明，圆角边框）
- 支持右击删除容器功能
- 实现容器数据持久化到数据库

**技术实现**：

1. **编辑模式切换**：
   - 修改ButtonContainer控件，支持两种模式切换
   - 正常模式：编辑、设置、退出三个按钮
   - 编辑模式：编辑（保持hover状态）和退出编辑模式两个按钮
   - 使用Grid容器管理两个StackPanel的显示状态

2. **鼠标拖拽绘制**：
   - 在MainWindow中添加鼠标事件处理
   - 实现鼠标按下、移动、释放的完整绘制流程
   - 实时显示临时绘制矩形预览
   - 最小尺寸限制（50x50像素）避免无效绘制

3. **容器样式设计**：
   - 创建DockContainer自定义控件
   - 实现白色模糊透明效果（#40FFFFFF背景 + BlurEffect）
   - 12像素圆角边框设计
   - 半透明边框增强视觉效果

4. **实时绘制中间状态**：
   - 拖拽过程中显示虚线边框矩形
   - 动态更新矩形位置和尺寸
   - 使用StrokeDashArray实现虚线效果

5. **右击删除功能**：
   - 实现容器右键点击事件处理
   - 显示删除确认对话框
   - 同时从界面和数据库中删除容器

6. **数据持久化**：
   - 创建DockContainerService服务类
   - 实现容器数据的增删改查操作
   - 程序启动时自动加载已保存的容器
   - 支持数据库事务管理

**关键代码**：

```csharp
// 鼠标拖拽绘制实现
private void Window_MouseDown(object sender, MouseButtonEventArgs e)
{
    if (!_isEditMode || e.ChangedButton != MouseButton.Left)
        return;
        
    _isDrawing = true;
    _startPoint = e.GetPosition(MainCanvas);
    _currentPoint = _startPoint;
    
    TempDrawingRectangle.Visibility = Visibility.Visible;
    UpdateTempRectangle();
}

// 容器样式定义
<Style x:Key="ContainerStyle" TargetType="Border">
    <Setter Property="Background" Value="#40FFFFFF"/>
    <Setter Property="CornerRadius" Value="12"/>
    <Setter Property="BorderBrush" Value="#80FFFFFF"/>
    <Setter Property="BorderThickness" Value="1"/>
    <Setter Property="Effect">
        <Setter.Value>
            <BlurEffect Radius="10"/>
        </Setter.Value>
    </Setter>
</Style>
```

**测试结果**：
- 编辑模式切换功能正常
- 鼠标拖拽绘制流畅，实时预览效果良好
- 容器样式符合设计要求（白色模糊透明，圆角）
- 右击删除功能正常，数据同步正确
- 容器数据成功保存到数据库，重启后自动加载

#### 8.错误修复和优化

**修复的问题**：

1. **DockContainer控件错误**：
   - 修复"当前上下文中不存在名称'InitializeComponent'"错误
   - 修复"当前上下文中不存在名称'ContainerLabel'"错误
   - 确保XAML和代码文件正确关联

2. **AppDbContext警告**：
   - 修复nullable属性警告
   - 为DbSet属性添加`= null!`修饰符
   - 确保代码符合C# 8.0 nullable引用类型规范

**优化改进**：
- 完善错误处理机制
- 增强代码健壮性
- 统一命名空间引用规范

#### 9.数据库层解耦重构

**问题分析**：
- MainWindow直接依赖数据层，存在耦合问题
- 缺乏依赖注入机制，难以测试和维护
- 职责不清晰，UI层承担了数据服务初始化的职责

**重构方案**：

1. **创建容器管理服务**：
   - 新增`IContainerManagerService`接口和`ContainerManagerService`实现
   - 负责容器数据的加载、创建、删除操作
   - 使用事件机制通知UI层更新

2. **职责分离**：
   - MainWindow专注于UI管理和事件处理
   - ContainerManagerService负责业务逻辑和数据管理
   - DrawingService负责绘制逻辑

3. **事件驱动架构**：
   ```csharp
   // 容器创建事件
   _containerManagerService.ContainerCreated += ContainerManagerService_ContainerCreated;
   
   // 容器删除事件  
   _containerManagerService.ContainerDeleted += ContainerManagerService_ContainerDeleted;
   ```

**重构后的架构**：
```
MainWindow (UI层)
    ↓ 依赖注入
ContainerManagerService (业务逻辑层)
    ↓ 依赖注入  
DockContainerService (数据服务层)
    ↓ 依赖注入
UnitOfWork (工作单元)
    ↓ 依赖注入
Repository<T> (仓储模式)
```

**关键改进**：

1. **可测试性**：
   ```csharp
   // 可以轻松进行单元测试
   var mockContainerManager = new Mock<IContainerManagerService>();
   var mainWindow = new MainWindow(desktopService, drawingService, mockContainerManager.Object);
   ```

2. **可维护性**：
   - 各层职责清晰明确
   - 依赖关系一目了然
   - 易于扩展和修改

3. **灵活性**：
   - 可以轻松替换实现（如切换数据库）
   - 支持不同的数据源
   - 便于添加缓存层等中间件

**技术实现细节**：

1. **事件处理机制**：
   ```csharp
   private void ContainerManagerService_ContainerCreated(object? sender, Models.DockContainer containerData)
   {
       // 在UI线程上创建容器控件
       Dispatcher.Invoke(() =>
       {
           CreateContainerFromData(containerData);
       });
   }
   ```

2. **异步操作处理**：
   ```csharp
   // 使用异步方法创建容器
   _ = _containerManagerService.CreateContainerAsync(rect.X, rect.Y, rect.Width, rect.Height);
   ```

3. **错误处理机制**：
   ```csharp
   try
   {
       containerData = await _dockContainerService.CreateContainerAsync(containerData);
   }
   catch (Exception ex)
   {
       // 数据库保存失败时，仍然创建控件但不保存到数据库
   }
   ```

**测试结果**：
- 数据库层解耦成功，MainWindow不再直接依赖数据访问层
- 事件驱动架构工作正常，容器创建和删除事件正确传递
- 代码结构更加清晰，便于维护和扩展
- 编译通过，无错误无警告

#### 10.绘制功能调试和修复

**问题发现**：
- 编辑模式切换正常，但鼠标事件未被正确捕获
- 窗口背景设置为`{x:Null}`导致鼠标事件无法被拦截

**修复方案**：

1. **窗口背景修复**：
   ```xml
   <!-- 修复前 -->
   Background="{x:Null}"
   
   <!-- 修复后 -->
   Background="Transparent"
   ```

2. **Canvas背景设置**：
   ```xml
   <Canvas x:Name="MainCanvas" Background="Transparent">
   ```

3. **详细调试输出**：
   - 在鼠标事件处理方法中添加详细调试信息
   - 跟踪事件源、位置和处理状态
   - 帮助定位问题出现的具体环节

**调试输出示例**：
```
[Debug][MainWindow] Window_MouseDown called - Button: Left, Source: Canvas
[Debug][MainWindow] Mouse position: {X=100,Y=200}
[Debug][DrawingService] MouseDown - EditMode: True, Button: Left
[Debug][DrawingService] Start drawing at: {X=100,Y=200}
[Debug][MainWindow] Window_MouseDown completed - Handled: True
```

**修复效果**：
- 窗口现在能够正确拦截鼠标事件
- 绘制功能正常工作，可以拖拽创建容器
- 调试输出帮助定位问题，便于后续维护

#### 11.完整的容器配置流程实现

**功能需求**：
- 实现拖拽绘制容器后的完整配置流程
- 提供配置遮罩，聚焦于当前配置的容器
- 实现智能窗口定位，避免遮挡容器
- 支持配置过程中拖拽移动容器
- 提供完整的容器属性配置界面

**技术实现**：

1. **配置遮罩控件**：
   ```xml
   <ConfigurationMask x:Name="ConfigurationMaskControl"
                     Background="#80000000"
                     Opacity="0.7">
       <!-- 容器区域留空，不遮罩 -->
       <Rectangle x:Name="ContainerHole"
                  Fill="Transparent"
                  Stroke="#40FFFFFF"
                  StrokeThickness="2"
                  StrokeDashArray="4 2"/>
   </ConfigurationMask>
   ```

2. **配置窗口控件**：
   - 容器名称（必填，默认"容器+ID"）
   - 容器描述（可选）
   - 模式选择（悬停/吸附）
   - 吸附方向（仅在吸附模式下显示）
   - 保存/取消按钮

3. **窗口位置智能计算**：
   ```csharp
   public Point CalculateBestWindowPosition(Rect containerRect, Size windowSize)
   {
       // 尝试在容器的四个方向放置窗口
       var positionsToTry = new[]
       {
           new Point(containerRect.Right + margin, containerRect.Top),    // 右侧
           new Point(containerRect.Left - windowSize.Width - margin, containerRect.Top), // 左侧
           new Point(containerRect.Left, containerRect.Top - windowSize.Height - margin), // 上方
           new Point(containerRect.Left, containerRect.Bottom + margin)    // 下方
       };
   }
   ```

4. **拖拽移动功能**：
   ```csharp
   private void MainBorder_MouseMove(object sender, MouseEventArgs e)
   {
       if (!_isDragging || !IsInConfigurationMode) return;
       
       var currentPoint = e.GetPosition(Parent as UIElement);
       var deltaX = currentPoint.X - _dragStartPoint.X;
       var deltaY = currentPoint.Y - _dragStartPoint.Y;
       
       // 更新容器位置
       Canvas.SetLeft(this, _originalPosition.X + deltaX);
       Canvas.SetTop(this, _originalPosition.Y + deltaY);
   }
   ```

**配置流程**：

1. **拖拽绘制**：用户在编辑模式下拖拽鼠标绘制容器区域
2. **自动进入配置**：松手后自动显示配置遮罩和配置窗口
3. **填写配置信息**：用户填写容器属性，选择模式和吸附方向
4. **拖拽调整位置**：在配置过程中可以拖拽容器到合适位置
5. **智能窗口定位**：窗口自动避开容器，选择最佳显示位置
6. **保存配置**：点击保存按钮完成配置，数据持久化到数据库
7. **取消配置**：点击取消或点击遮罩区域取消配置

**测试结果**：
- 配置流程完整流畅，用户体验良好
- 窗口智能定位准确，避免遮挡容器
- 拖拽移动功能正常，配置窗口自动跟随
- 数据验证和错误处理完善
- 配置界面美观，交互友好

#### 12.配置流程解耦重构

**问题分析**：
- MainWindow承担过多配置流程逻辑，存在严重耦合
- 配置遮罩、配置窗口、拖拽移动等逻辑混杂在UI层
- 状态管理复杂，职责不清晰
- 难以进行单元测试和维护

**重构方案**：

1. **创建配置服务**：
   - 新增`IConfigurationService`接口和`ConfigurationService`实现
   - 负责完整的配置流程管理
   - 使用事件机制通知UI层更新

2. **职责分离**：
   - MainWindow专注于UI事件处理和容器控件管理
   - ConfigurationService负责配置业务逻辑和流程控制
   - 各层职责清晰，便于维护和扩展

3. **事件驱动架构**：
   ```csharp
   // 配置完成事件
   _configurationService.ConfigurationCompleted += ConfigurationService_ConfigurationCompleted;
   
   // 配置取消事件
   _configurationService.ConfigurationCancelled += ConfigurationService_ConfigurationCancelled;
   ```

**重构后的架构**：
```
MainWindow (UI层)
    ↓ 事件驱动
ConfigurationService (业务逻辑层)
    ↓ 依赖注入
ContainerManagerService (数据服务层)
    ↓ 依赖注入
DockContainerService (数据访问层)
```

**关键改进**：

1. **可测试性**：
   ```csharp
   // 可以轻松进行单元测试
   var mockConfigService = new Mock<IConfigurationService>();
   var mainWindow = new MainWindow(desktopService, drawingService, mockConfigService.Object);
   ```

2. **可维护性**：
   - 配置流程逻辑集中管理，便于修改和扩展
   - 各组件职责明确，代码结构清晰
   - 错误处理和状态管理更加规范

3. **灵活性**：
   - 可以轻松替换配置流程实现
   - 支持不同的配置界面和交互方式
   - 便于添加新的配置功能

**技术实现细节**：

1. **配置服务接口设计**：
   ```csharp
   public interface IConfigurationService
   {
       void StartContainerConfiguration(DockContainer containerData, Canvas parentCanvas);
       void CancelConfiguration();
       event EventHandler<DockContainer> ConfigurationCompleted;
       event EventHandler ConfigurationCancelled;
       bool IsConfiguring { get; }
   }
   ```

2. **配置流程管理**：
   ```csharp
   public void StartContainerConfiguration(Models.DockContainer containerData, Canvas parentCanvas)
   {
       // 创建临时容器控件
       CreateTemporaryContainer(containerData);
       
       // 显示配置遮罩
       ShowConfigurationMask();
       
       // 显示配置窗口
       ShowConfigurationWindow();
   }
   ```

3. **事件处理机制**：
   ```csharp
   private async void ConfigurationService_ConfigurationCompleted(object? sender, Models.DockContainer containerData)
   {
       // 保存容器到数据库
       var savedContainer = await _containerManagerService.CreateContainerAsync(
           containerData.PositionX, containerData.PositionY, 
           containerData.Width, containerData.Height);
   }
   ```

**重构效果**：

**重构前（耦合严重）**：
- MainWindow代码行数：400+行
- 配置流程逻辑混杂在UI事件处理中
- 难以进行单元测试
- 代码维护困难

**重构后（职责清晰）**：
- MainWindow代码行数：200+行（减少50%）
- ConfigurationService独立管理配置流程
- 各层职责明确，便于测试和维护
- 代码结构更加清晰和可扩展

**测试结果**：
- 解耦重构成功，MainWindow代码大幅简化
- 配置流程功能正常，用户体验不受影响
- 事件驱动架构工作正常，组件间通信顺畅
- 编译通过，无错误无警告

#### 下一步计划
- 实现启动项管理功能
- 实现停留模式和吸附收起模式
- 实现容器内容管理（添加应用启动项）
- 优化用户界面交互体验
- 实现完整的依赖注入容器

---

### 2026-02-10

#### 1.配置窗口遮罩问题修复

**问题现象**：
- 主窗口为Topmost全屏透明窗口，配置遮罩在主窗口内显示
- 配置窗口弹出后被主窗口遮罩覆盖，无法点击
- 点击配置窗口位置时，事件落到遮罩上，导致直接取消配置流程

**修复方案**：
- 为配置窗口设置Owner为主窗口，确保其Z序在主窗口之上
- 将配置窗口设置为Topmost并在显示后Activate，保证交互优先级正确

**测试结果**：
- 配置窗口始终显示在遮罩之上，交互正常
- 点击配置窗口不会触发遮罩取消逻辑

#### 2.配置阶段容器虚线框与拖拽缩放

**功能需求**：
- 容器在保存前，以虚线方框呈现
- 四角显示圆点句柄，可拖拽改变容器大小
- 配置窗口与遮罩在容器移动/缩放时实时跟随更新

**技术实现**：
1. **配置态视觉样式**：
   - 新增虚线轮廓层（Rectangle）与四角句柄层（Ellipse）
   - 进入配置模式时切换为透明背景 + 虚线外框 + 显示句柄

2. **拖拽缩放交互**：
   - 支持四角句柄拖拽缩放（TopLeft/TopRight/BottomLeft/BottomRight）
   - 最小尺寸限制（80x80）与父Canvas边界限制，避免移出屏幕
   - 缩放时同步更新位置与尺寸，并触发布局变化事件

3. **配置UI跟随**：
   - 容器移动时更新遮罩提示区域与配置窗口位置
   - 容器缩放时更新遮罩提示区域与配置窗口位置，并保存最新宽高用于最终持久化

**测试结果**：
- 配置阶段容器以虚线方框显示，四角句柄可见且可拖拽缩放
- 移动/缩放过程中，配置窗口位置与遮罩提示同步更新
- 保存后容器以正常样式显示并成功持久化

#### 3.文档更新

**更新内容**：
- 在功能概述中补充配置阶段的拖拽移动与拖拽缩放行为说明
- 在开发日志中记录本次“配置窗口遮罩修复”和“配置阶段缩放句柄”实现细节

#### 4.主窗口置底显示与界面不可见问题修复

**功能需求**：
- 主窗口不再始终置顶（Topmost），而是尽可能处于所有应用窗口的下方
- 保持在桌面场景可见、可交互

**问题现象**：
- 将主窗口挂载到桌面宿主窗口（WorkerW/Progman）后，界面元素不可见（按钮栏/容器都看不到）
- 但仍可点击交互：按钮可点击、编辑模式可绘制、配置窗口可弹出

**原因分析**：
- WPF 透明窗口通常依赖分层窗口（layered window）进行合成渲染
- 将主窗口通过 SetParent 变为子窗口后，渲染与合成行为会出现异常，表现为“可交互但不可见”

**修复方案**：
- 恢复主窗口为顶层窗口（不再 SetParent 到桌面宿主）
- 使用 SetWindowPos(HWND_BOTTOM) 将主窗口放入 Z 序底部，同时保持可见渲染
- 主窗口设置 Topmost=False，配置窗口在配置期间保持 Topmost=True
- 为主窗口设置 ShowActivated=False，避免调试启动时抢占前台
- 在 SourceInitialized/Loaded/ContentRendered 等时机多次置底，并增加延迟置底以对抗启动阶段 Z 序抖动

**测试结果**：
- 主窗口界面可正常显示（按钮栏、容器可见）
- 主窗口在有其他应用窗口时处于更底层，不干扰正常使用

---

### 2026-02-11

#### 1. 从 EdgeDock（C# + WPF）向 DeskDock（C++/Qt）迁移：阶段 1 落地
- **迁移动机**：WPF 窗口在尝试 SetParent 到桌面宿主（WorkerW/Progman）后出现“可交互但不可见”的渲染异常，难以稳定实现真正的桌面化挂载。
- **迁移目标（对应 MigrationPlan 阶段 1）**：
  - ✅ 保留“桌面图标隐藏/恢复”的能力（以 Win32 API 方式实现）
  - ✅ 将 Qt 覆盖窗口真正挂载到桌面层级中（Progman/DefView/WorkerW 体系）
  - ✅ 解决 Win + D 导致窗口被隐藏的问题，使其具备“真正桌面化”属性
- **关键文件**：
  - Qt 入口与 keep-alive： [DeskDock.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.cpp)
  - 桌面挂载与保活/修复： [Win32Helper.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Utils/Win32Helper.cpp)

#### 2. 桌面宿主挂载（Qt + Win32）：从“挂上去”到“看得见”
- **窗口层级与设计**：
  - Qt 侧创建 `desktopRoot`（`Qt::WA_NativeWindow`），拿到真实 HWND。
  - Win32 侧创建 `DeskDockHostWindow` 作为中间 Host（子窗口），将 Qt HWND SetParent 到 Host，再将 Host 挂到桌面宿主（优先 `SHELLDLL_DefView`）。
- **不可见但可交互问题**：
  - 现象：右键拦截正常、鼠标事件命中正常，但界面像“透明”一样看不到。
  - 修复组合：
    - 选择正确的桌面宿主与父子关系（避免挂错 WorkerW 分支导致绘制被吞）
    - 强制刷新/重绘（UpdateWindow / RedrawWindow / InvalidateRect）
    - 清理会影响 DWM 合成的扩展样式（重点处理 `WS_EX_NOREDIRECTIONBITMAP`）
- **窗口样式策略**：
  - Qt HWND 去除 layered/transparent，避免透明分层路径带来的子窗口渲染异常
  - 维持 `WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE`，避免任务栏与激活干扰

#### 3. Win + D 兼容：避免被系统“显示桌面”隐藏
- **问题现象**：Win + D 后桌面层级发生重排，窗口可能被移到不可见区域或被隐藏。
- **修复策略**：
  - 键盘钩子拦截 Win + D 组合键，阻断“显示桌面”触发
  - keep-alive 定时器（250ms）周期调用 `ensureAttachedWindowVisible`：
    - 发现窗口被移到 Win + D 的典型 offscreen 坐标（约 -32000）时强制拉回
    - 发现窗口被置为不可见/最小化时强制恢复显示

#### 4. 覆盖范围修复：从局部可见到正确覆盖工作区
- **问题现象**：界面可见但无法覆盖完整桌面区域（不含任务栏），边缘出现“露底”。
- **修复点**：
  - Host 创建与调整时使用父窗口 ClientRect，避免使用错误的 WindowRect 导致缩放/边框误差
  - 在 keep-alive 中同步 Host 与 Qt HWND 的尺寸，抵抗 Explorer 动态调整宿主尺寸造成的抖动

#### 5. 右侧不知名缝隙（100%/125% 缩放均出现）排查与对抗
- **问题现象**：右侧出现约 12–14px 壁纸漏缝；同时该区域仍能正确拦截右键，表明命中区域覆盖但渲染存在缺口/裁剪。
- **排查结论**：
  - 仅靠“加宽窗口”无法判断根因；需要区分“几何未覆盖”与“覆盖但不绘制/被裁剪”两类问题。
  - 该问题与桌面宿主（DefView/ListView）裁剪、DPI 像素对齐、Qt 重定向合成行为都可能相关。
- **最终对抗方案（以工程稳定为优先）**：
  - Qt 覆盖窗口在保持左上对齐的前提下，增加“右侧安全外扩区域（bleedRight）”，将可能的未绘制尾部推到屏幕外。
  - `bleedRight` 改为随屏幕宽度动态计算（避免 4K/不同缩放下固定值失效）。
  - Qt 布局层同步增加右侧 margin 抵消外扩，避免右上角按钮等 UI 元素被“外扩宽度”带偏。
- **关键实现位置**：
  - `bleedRight` 计算与应用：[Win32Helper.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Utils/Win32Helper.cpp)
  - 布局 margin 抵消外扩：[DeskDock.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.cpp)

#### 6. 构建/调试过程问题
- **LNK1168**：链接失败（目标 exe 被占用）时，通过停止正在运行的 DeskDock 进程后恢复正常构建。

#### 7. 从 EdgeDock 迁移到 DeskDock：阶段 2（数据层与容器基础模型）落地
- **迁移目标（对应 MigrationPlan 阶段 2）**：
  - ✅ 应用启动时确保数据库存在（自动创建目录与 DB 文件）
  - ✅ 实现 `DockContainers` 表的最小可用结构（与 EdgeDock 已实现字段对齐）
  - ✅ 提供可复用的数据访问入口（Repository + Service + Manager），为阶段 3 UI 交互提供稳定依赖
  - ✅ 启动时能读取容器列表（即使暂未渲染 UI，也能完成数据闭环验证）

- **数据库路径策略**：
  - DeskDock 使用独立路径：`%APPDATA%\\DeskDock\\deskdock.db`
  - 说明：避免与 EdgeDock（WPF/EF Core）数据库产生读写冲突；后续如需复用 EdgeDock 数据，再通过迁移脚本/导入流程处理。
  - 关键实现： [AppDatabase.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Data/AppDatabase.cpp)

- **数据库初始化与建表**：
  - 使用 QtSql 的 `QSQLITE` 驱动打开数据库，并在启动阶段执行 `CREATE TABLE IF NOT EXISTS` 确保结构存在。
  - 当前仅落地最核心的 `DockContainers` 表，并增加 `ZIndex` 索引用于按层级加载：
    - 表结构定义： [AppDatabase.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Data/AppDatabase.cpp)
  - 字段映射（与 EdgeDock `DockContainer` 关键字段对齐）：
    - `Id`（TEXT, PK，对应 Guid）
    - `Name`、`Description`
    - `Mode`（INTEGER，对应 Hover/Dock）
    - `DockSide`（INTEGER NULL）
    - `PositionX/PositionY/Width/Height`（REAL）
    - `ZIndex`（INTEGER）
    - `BackgroundColor`（TEXT NULL）
    - `Opacity`（REAL）
    - `IsVisible`（INTEGER）
    - `CreatedAt/UpdatedAt`（TEXT，ISO 时间字符串）

- **数据模型（C++/Qt 等价结构）**：
  - 新增 `Models::DockContainer`、`ContainerMode`、`DockSide`，并注册 metatype 便于后续信号/槽传递：
    - [DockContainer.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Models/DockContainer.h)
    - metatype 注册位置： [main.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/main.cpp)

- **Repository + Service + Manager（最小闭环实现）**：
  - `DockContainerRepository`：负责 SQL 查询与 upsert/delete，输出 `QVector<Models::DockContainer>`，按 `ZIndex` 排序读取：
    - [DockContainerRepository.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Data/DockContainerRepository.h)
    - [DockContainerRepository.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Data/DockContainerRepository.cpp)
  - `DockContainerService`：封装 Repository，提供业务层入口（阶段 3 可直接依赖）：
    - [DockContainerService.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Services/DockContainerService.h)
    - [DockContainerService.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Services/DockContainerService.cpp)
  - `ContainerManagerService`：事件驱动的容器管理门面，提供 `containerCreated/containerDeleted` 信号，为后续 UI 层解耦预留结构：
    - [ContainerManagerService.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Services/ContainerManagerService.h)
    - [ContainerManagerService.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Services/ContainerManagerService.cpp)

- **工程集成与构建修复**：
  - 为引入 QtSql，项目 QtModules 增加 `sql`：
    - [DeskDock.vcxproj](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.vcxproj)
  - 修复 VS 工程加载错误：`ContainerManagerService.h` 同时出现在 `ClInclude` 与 `QtMoc` 项组的问题：
    - 方案：保留 `QtMoc`（需要生成 moc），移除 `ClInclude` 重复项。
    - 修复位置： [DeskDock.vcxproj](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.vcxproj)、[DeskDock.vcxproj.filters](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.vcxproj.filters)

- **启动验证结果（阶段 2 验收点）**：
  - Debug|x64 编译通过（0 warning / 0 error）。
  - 启动 DeskDock 后，数据库文件已生成/可打开：`%APPDATA%\\DeskDock\\deskdock.db`。
  - 启动时可完成 DockContainers 列表读取（当前以日志输出容器数量作为验证）。

#### 8. 从 EdgeDock 迁移到 DeskDock：阶段 3（容器交互 + 配置流程）落地
- **迁移目标（对应 MigrationPlan 阶段 3）**：
  - ✅ 在桌面画布上支持“划区创建容器”
  - ✅ 已创建容器支持拖拽移动、拖拽缩放
  - ✅ 引入“配置窗口”完成容器创建/编辑确认，并与数据库保存/加载打通
  - ✅ 保持 UI 层与数据层解耦（通过 Manager/Service 进行数据闭环）
  - ✅ 进入/退出编辑模式，避免日常使用时误触创建/拖动

- **画布与容器交互（Qt Widgets）**：
  - 画布层新增 `DesktopCanvasWidget`：负责容器 Widget 承载、编辑模式开关、绘制新容器预览框、对外抛出交互信号：
    - [DesktopCanvasWidget.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/DesktopCanvasWidget.h)
    - [DesktopCanvasWidget.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/DesktopCanvasWidget.cpp)
  - 容器视图新增 `DockContainerWidget`：负责容器渲染与交互（拖拽、缩放、命中测试、最小尺寸限制），并向画布层通知交互结束与配置/删除请求：
    - [DockContainerWidget.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/DockContainerWidget.h)
    - [DockContainerWidget.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/DockContainerWidget.cpp)
  - 绘制服务新增 `DrawingService`：将鼠标状态机（按下/移动/抬起）与画布解耦，集中处理选框绘制与完成判定：
    - [DrawingService.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Services/DrawingService.h)
    - [DrawingService.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Services/DrawingService.cpp)

- **配置窗口与定位策略**：
  - 引入 `ConfigurationWindowDialog` + `ConfigurationMaskWidget`：
    - 配置窗口负责容器名称/描述/模式等字段编辑，并在确认时产出完整模型用于保存
    - Mask 层用于引导配置态（避免误操作，同时突出当前被配置区域）
    - [ConfigurationWindowDialog.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/ConfigurationWindowDialog.h)
    - [ConfigurationWindowDialog.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/ConfigurationWindowDialog.cpp)
    - [ConfigurationMaskWidget.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/ConfigurationMaskWidget.h)
    - [ConfigurationMaskWidget.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/ConfigurationMaskWidget.cpp)
  - 配置窗口定位算法落地：优先在容器周边 4 个方向寻找“最不遮挡”位置，不满足则回退到屏幕边界内可见位置：
    - [WindowPositionService.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Services/WindowPositionService.h)
    - [WindowPositionService.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Services/WindowPositionService.cpp)
  - 通过 `ConfigurationService` 统一管理配置流程（begin/update/cancel/complete），降低主入口类的 UI 细节负担：
    - [ConfigurationService.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Services/ConfigurationService.h)
    - [ConfigurationService.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Services/ConfigurationService.cpp)

- **保存/加载闭环（阶段 2 数据层复用）**：
  - 启动时加载 DockContainers 并在画布层批量渲染；交互结束/配置确认后写回数据库并刷新内存缓存：
    - 主流程入口： [DeskDock.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.cpp)
    - 管理门面： [ContainerManagerService.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Services/ContainerManagerService.cpp)
    - SQL upsert： [DockContainerRepository.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Data/DockContainerRepository.cpp)

- **编辑模式与按钮交互**：
  - 右上角按钮栏 `ButtonContainerWidget` 发出编辑/设置/退出信号；编辑按钮提供可视切换状态，进入编辑模式后画布光标切换为 CrossCursor：
    - [ButtonContainerWidget.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/ButtonContainerWidget.h)
    - [ButtonContainerWidget.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/ButtonContainerWidget.cpp)
    - 编辑模式切换与联动： [DeskDock.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.cpp)

- **构建问题与修复记录**：
  - **MSBuild 版本错误（MSB4019）**：使用 `vswhere.exe` 定位 VS2022 的 MSBuild 路径并改用 `D:\\vs\\MSBuild\\Current\\Bin\\MSBuild.exe` 进行构建。
  - **类型未定义（C2027）**：补齐 `DeskDock.cpp` 中对 `DockContainerWidget` 的头文件包含，解决编译错误。

### 2026-02-12

#### 1. 右上角按钮栏：编辑模式按钮切换与过渡动画
- ✅ 进入编辑模式后，按钮栏从“编辑/设置/退出”切换为“添加容器/编辑容器/返回”，并提供简短的上移 + 渐变过渡动画。
- ✅ `addContainer` 的行为保持与原有逻辑一致：点击后进入绘制态并触发配置流程；点击前光标保持箭头，点击后按既有逻辑切换。
- ✅ `back` 按钮用于退出编辑模式并恢复初始按钮组。
- 关键实现：
  - 按钮组与动画： [ButtonContainerWidget.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/ButtonContainerWidget.cpp)
  - 编辑模式联动： [DeskDock.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.cpp)

#### 2. 图标视觉一致性：SVG 统一尺寸与统一配色
- ✅ 所有按钮 SVG 先渲染再进行“按有效像素裁剪 + 居中缩放”，解决不同 SVG 留白导致的视觉大小不一致问题。
- ✅ 图标配色统一为更用户友好的黑灰色系，并保持按钮 hover/背景风格一致。
- 关键实现： [ButtonContainerWidget.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/ButtonContainerWidget.cpp)

#### 3. 按钮栏收起/展开：内嵌半圆按钮 + 动画修复
- ✅ 增加“收起/展开”悬浮按钮，并放置于按钮栏内部下侧中间（圆形区域半覆盖在按钮栏底部）。
- ✅ 收起时按钮栏向上滑出屏幕顶部隐藏；展开时回到原位，整体动画更连贯。
- ✅ 重构定位方式：按钮栏通过布局锚定在右上角，仅动画 y 方向位移，降低对窗口尺寸/绝对坐标的耦合并修复动画中短暂的横向偏移。
- 关键实现： [DeskDock.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.cpp)

#### 4. 按钮栏收起/下拉：右下偏移问题定位与修复
- **现象**：收起与下拉过程中，按钮栏出现短暂“向右下方偏移”的视觉抖动；日志显示几何坐标（global x/y）未发生对应位移，偏移更像合成/重定向链路的瞬闪。
- **排查结论**：桌面挂载（WorkerW/Host）场景下，`QGraphicsOpacityEffect` 引入离屏渲染与混合，容易触发 DWM 重定向下的局部合成异常（视觉上像偏移，但控件几何不变）。
- ✅ **修复**：移除按钮栏相关的 `QGraphicsOpacityEffect` 与 opacity 动画，仅保留垂直方向位置动画后，偏移消失。
- ✅ **辅助定位**：加入收起/下拉日志输出到项目目录，并在动画期间仅记录横向漂移异常与 summary（便于判断“几何抖动 vs 合成瞬闪”）：
  - `d:\vsfiles\EdgeDock\DeskDock\DeskDock_ButtonAnimLog.txt`
- 关键实现：
  - 按钮栏动画与日志： [ButtonOverlayController.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/ButtonOverlayController.cpp)
  - 控制器声明： [ButtonOverlayController.h](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/ButtonOverlayController.h)

#### 5. 构建目录统一
- ✅ 构建输出统一使用 `d:\\vsfiles\\EdgeDock\\DeskDock\\build` 目录进行构建与验证（避免误输出到 `build-vs`）。

## 版本历史

### v0.1.0-alpha (2026-02-09)
**状态**：基础功能实现阶段

**新增功能**：
- 项目初始化和文档创建
- 透明全屏窗口实现
- 桌面图标隐藏/恢复功能
- 程序退出机制

**技术实现**：
- 完整的项目目录结构
- Win32 API 封装（Win32Helper 类）
- 桌面服务实现（IDesktopService 接口和 DesktopService 类）
- 透明无边框主窗口（MainWindow.xaml）

**已知问题**：
- 无

**待办事项**：
- 实现用户划区与区域管理
- 实现快捷方式管理
- 实现停留模式和吸附收起模式
- 实现小组件系统

---

### 2026-02-13

#### 13. 配置窗口输入框下沉问题修复

**问题描述**：
- 配置窗口中的输入框（QLineEdit）和下拉框（QComboBox）在获得焦点或鼠标悬停时，内容会向下偏移 1-2 像素（下沉）。
- 修复过程中曾出现输入框背景变黑、文字提示（Hint Text）丢失、下拉选项不可见等副作用。

**根本原因**：
- **下沉问题**：Qt 的 `Fusion` 风格在 `State_HasFocus` 或 `State_Sunken` 状态下，会根据 `PM_FocusFrameVMargin` 和 `PM_DefaultFrameWidth` 对内容区域进行微调。
- **背景变黑/文字消失**：
  - 移除 `setStyleSheet` 后，输入框使用了系统默认调色板，导致在透明窗口上显示黑色背景。
  - 使用 `background: transparent` 但未指定文本颜色时，若父控件或系统主题默认文本颜色不适合（如白色背景上的白色文字），导致文字不可见。

**解决方案**：

1. **样式代理 (StableInputStyle)**：
   - 继承 `QProxyStyle`，重写 `pixelMetric`，强制将焦点边距（FocusFrameMargin）和按钮偏移（ButtonShift）设为 0。
   - 重写 `drawControl`，拦截 `CE_ShapedFrame`，强制锁定绘制区域（`rect`）为控件几何大小，并移除导致位移的状态标志（如 `Sunken`）。

2. **结构优化**：
   - 引入 `FlatFieldFrame` 自定义控件，负责独立绘制圆角边框和背景，将输入框作为无边框子控件嵌入，实现“外观”与“行为”的物理分离。

3. **视觉修复**：
   - 恢复 `setStyleSheet`，但仅用于设置透明背景和无边框，防止样式表引擎干扰几何计算。
   - 显式设置输入框和下拉框的文本颜色（`color`）、选中背景色及光标颜色，修复文字不可见问题。
   - 清理了调试用的日志输出代码。

**测试结果**：
- 输入框和下拉框在点击、输入、悬停时均保持绝对静止，无任何像素级位移。
- 文字颜色正常显示，Placeholder 文本可见，下拉选项清晰。

---

### 2026-02-13

#### 14. 启动逻辑统一（应用/文件/目录/URL）

**目标**：
- 为容器项提供统一的“启动”能力，不区分 exe / 文件 / 目录 / URL，均走同一套 Win32 启动入口。
- 保持与数据库模型 `LaunchItem` 字段一致：`filePath / arguments / workingDirectory`。

**实现方案**：
- 在 Win32 工具层新增 `Win32Helper::shellOpen(...)`，统一使用 `ShellExecuteExW` 执行 `open` 动作。
- 启动参数与工作目录通过 `lpParameters / lpDirectory` 传入，保持可扩展（后续可做“以管理员身份运行”“启动后跟踪进程”等）。

**涉及文件**：
- `DeskDock/Utils/Win32Helper.h/.cpp`：新增 `shellOpen(const wchar_t* ...)` 与 `shellOpen(const QString& ...)` 的重载封装。

---

#### 15. 第一层应用发现（开始菜单 + UWP AppsFolder）

**目标**：
- 实现分层应用获取的第一层：开始菜单快捷方式（.lnk）与 UWP（`shell:AppsFolder`）枚举。
- 产出“可加入容器的候选项列表”，与数据库持久化解耦：发现阶段只生成候选项，不直接写库。

**实现方案**：
1. **Start Menu（.lnk）扫描**：
   - 扫描范围：当前用户与全局开始菜单 Programs 目录（`%APPDATA%` 与 `%PROGRAMDATA%`）。
   - 解析方式：使用 COM `IShellLinkW + IPersistFile` 解析目标路径、参数、工作目录与图标位置。

2. **UWP（AppsFolder）枚举**：
   - 枚举入口：`SHParseDisplayName(L"shell:AppsFolder")` + `IShellFolder::EnumObjects`。
   - 识别方式：通过 `IShellItem2` 的 `PKEY_AppUserModel_ID` 获取 AUMID，并用 `shell:AppsFolder\\<AUMID>` 作为可启动路径。

3. **候选项模型与去重**：
   - 新增 `Models::LaunchCandidate`，承载发现结果（name / filePath / arguments / workingDirectory / iconPath / source / sourceId）。
   - 在发现聚合处按 `filePath + arguments` 去重，并做字段补全合并（优先保留更完整的 name/icon/workingDirectory）。

**对外入口**：
- `AppDiscoveryService::discoverAll()`：返回合并后的第一层候选项列表。
- `AppDiscoveryService::discoverStartMenu()` / `discoverUwpAppsFolder()`：按来源分别获取。

**涉及文件**：
- `DeskDock/Models/LaunchCandidate.h`
- `DeskDock/Services/AppDiscoveryService.h/.cpp`
- `DeskDock/Utils/ShellLinkResolver.h/.cpp`
- `DeskDock/Utils/UwpAppsEnumerator.h/.cpp`

---

#### 16. 第二层应用发现（注册表）

**目标**：
- 实现分层应用获取的第二层：从注册表补全“已安装应用”的候选项来源。
- 与第一层一致：发现阶段只生成候选项列表，不直接写入数据库。

**实现方案**：
1. **App Paths（可启动路径优先）**：
   - 读取注册表 `...\\Microsoft\\Windows\\CurrentVersion\\App Paths`（HKCU / HKLM / WOW6432Node）。
   - 子键名通常为 `xxx.exe`，默认值为可执行文件绝对路径；存在时优先作为启动目标。

2. **Uninstall（补全名称/图标，谨慎取可执行路径）**：
   - 读取注册表 `...\\Microsoft\\Windows\\CurrentVersion\\Uninstall`（HKCU / HKLM / WOW6432Node）。
   - 主要用于获取 `DisplayName` 与 `DisplayIcon`。
   - 仅当 `DisplayIcon` 能解析出实际存在的 `.exe` 时，才生成可启动候选项，避免把卸载器/安装器误当作启动入口。

3. **候选项合并**：
   - 在 `AppDiscoveryService::discoverAll()` 中加入注册表来源并走同一套去重规则（`filePath + arguments`）。
   - `LaunchCandidate::source` 增加 `RegistryAppPaths / RegistryUninstall`，用于 UI 分层展示与后续策略调整。

**对外入口**：
- `AppDiscoveryService::discoverRegistry()`：返回注册表发现结果（App Paths + Uninstall）。

**涉及文件**：
- `DeskDock/Utils/RegistryAppsEnumerator.h/.cpp`
- `DeskDock/Services/AppDiscoveryService.h/.cpp`
- `DeskDock/Models/LaunchCandidate.h`

---

#### 17. 第三层启动项获取（用户手动添加）

**目标**：
- 支持用户手动添加 `exe / 文件 / 目录 / URL / .lnk`，并统一转为可持久化的 `LaunchItem` 数据结构。
- 与分层发现解耦：第三层不做“全量扫描”，而是对用户输入进行规范化与解析。

**实现方案**：
1. **统一入口（解析与规范化）**：
   - 新增 `UserLaunchItemImportService::tryCreateFromUserInput(...)`，输入为 `pathOrUrl` 与可选覆盖字段（name/args/cwd/icon）。
   - 判断 URL：只要存在非空 scheme 且不是本地文件，即作为 URL 启动项（后续启动直接走 `Win32Helper::shellOpen`）。

2. **路径类型处理**：
   - 目录：`filePath=绝对路径`，`workingDirectory=自身`，`name=文件夹名`。
   - 普通文件：`filePath=绝对路径`，`workingDirectory=父目录`，`name=文件名（无扩展）`。
   - 可执行文件：按普通文件处理（启动时由 Shell 决定行为），默认 `iconPath=自身路径`。

3. **.lnk 兼容**：
   - 若用户选择 `.lnk`，复用第一层的 `ShellLinkResolver` 解析目标路径/参数/工作目录/图标位置并生成 `LaunchItem`。
   - 支持用户传入覆盖字段优先级：覆盖字段优先，其次使用 `.lnk` 自带信息，最后回落到默认推断。

**对外入口**：
- `UserLaunchItemImportService::tryCreateFromUserInput(...)`

**涉及文件**：
- `DeskDock/Services/UserLaunchItemImportService.h/.cpp`

---

#### 18. 配置窗口向容器添加入口（选择 + 手动）与即时图标展示

**目标**：
- 在 Configure Window 中提供一个现代、美观、用户友好的“添加入口”界面。
- 允许用户两种方式添加：从系统发现列表选择 / 手动输入（exe、文件、目录、URL、.lnk）。
- 添加后图标应立即在容器中可见（编辑态预览），保存后落库并与容器关联。
- 暂不实现容器内入口删除。

**实现方案**：
1. **配置窗口 UI（两种添加方式）**：
   - 将原“添加入口（敬请期待）”占位按钮替换为 `QTabWidget`：
     - “从系统选择”：提供搜索框 + 列表，支持双击或点击“添加所选”加入。
     - “手动添加”：输入框 + “选择文件/选择目录/添加”按钮，输入支持路径或 URL，并兼容 `.lnk` 解析。

2. **发现候选项数据源**：
   - 配置窗口内部使用 `AppDiscoveryService::discoverAll()` 拉取候选项。
   - 列表支持按名称/路径关键字过滤（为避免 UI 卡顿，展示数量做了上限）。

3. **编辑态即时预览（容器内图标即时呈现）**：
   - 配置窗口维护 `existingItems + pendingItems`，每次添加都会触发 `previewLaunchItemsChanged(...)`。
   - `ConfigurationService` 转发预览信号（携带 containerId），由主窗口更新对应 `DockContainerWidget::setLaunchItems(...)`，实现容器实时刷新图标。

4. **保存落库与容器关联**：
   - 保存配置时，配置窗口仅回传“本次新增的 pendingLaunchItems”。
   - 主窗口在容器保存成功后：
     - `LaunchItemRepository::upsert(...)` 写入新增启动项；
     - `ContainerItemRepository::upsert(...)` 追加容器关联记录（按当前最大 DisplayOrder 递增）。
   - 保存完成后重新从数据库加载该容器的启动项，并刷新容器图标，确保 UI 与持久化一致。

5. **容器图标绘制**：
   - `DockContainerWidget` 新增 `setLaunchItems(...)` 并在 `paintEvent` 中绘制网格图标。
   - 采用 `QFileIconProvider` 从 `iconPath`（或回退 `filePath`）获取系统图标并缓存，支持 `path,index` 形式的图标路径。

**涉及文件**：
- `DeskDock/Controls/ConfigurationWindowDialog.h/.cpp`
- `DeskDock/Services/ConfigurationService.h/.cpp`
- `DeskDock/Controls/DockContainerWidget.h/.cpp`
- `DeskDock/DeskDock.cpp`

---

### 2026-04-09

#### 本轮整体更新摘要
- 应用图标获取与渲染可靠性增强：Steam 游戏、AppsFolder（如文件资源管理器）、常用 Shell 入口（回收站/此电脑/控制面板/网络）等场景的图标解析更完整。
- 添加应用入口体验增强：文件选择器默认显示“所有文件”，支持手动添加更多类型；图片入口支持以缩略图显示，并保持原始比例。
- 容器交互增强：编辑模式支持在容器内拖拽图标重新排序（带让位动画）；当内容超出容器范围时显示滚动条；右键菜单打开期间 Dock 容器不会因 hover 丢失而自动收起。
- 可配置项扩展：支持图标大小与水平/垂直间距设置，并为“显示名称”预留布局空间，避免开关名称导致密度变化。
- 新增布局导出：设置窗口提供“导出布局...”按钮，可将当前容器布局与入口关联导出为 JSON 供备份/迁移。

---

## 参考资源

### 官方文档
- [.NET 8.0 文档](https://docs.microsoft.com/dotnet/)
- [Win32 API 文档](https://docs.microsoft.com/windows/win32/api/)
- [Qt 文档](https://doc.qt.io/)

### 开源项目
- [Caliburn.Micro](https://caliburnmicro.com/) - MVVM 框架
- [MaterialDesignInXamlToolkit](https://github.com/MaterialDesignInXAML/MaterialDesignInXamlToolkit) - Material Design 风格
- [Prism](https://prismlibrary.com/) - MVVM 框架

### 工具和库
- [Microsoft.Extensions.DependencyInjection](https://docs.microsoft.com/dotnet/core/extensions/dependency-injection) - 依赖注入
- [Newtonsoft.Json](https://www.newtonsoft.com/json) - JSON 序列化
- [SQLite](https://www.sqlite.org/) - 轻量级数据库

---

*本文档将持续更新，记录项目开发过程中的所有重要信息。*
