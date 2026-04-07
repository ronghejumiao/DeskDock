# DeskDock 项目目录结构说明

## 目录结构概览

```
DeskDock/
├── App.xaml                          # 应用程序入口 XAML
├── App.xaml.cs                       # 应用程序入口代码
├── MainWindow.xaml                   # 主窗口 XAML
├── MainWindow.xaml.cs                # 主窗口代码
├── AssemblyInfo.cs                   # 程序集信息
├── EdgeDock.csproj                   # 项目文件
│
├── Controls/                         # 自定义控件层
│   ├── DockZone/                     # 抽屉区域控件
│   ├── WidgetContainer/              # 小组件容器控件
│   └── ShortcutItem/                  # 快捷方式项控件
│
├── Models/                           # 数据模型层
│   ├── DockZoneModel.cs              # 抽屉区域数据模型
│   ├── WidgetModel.cs                # 小组件数据模型
│   ├── ShortcutModel.cs              # 快捷方式数据模型
│   ├── SettingsModel.cs              # 设置数据模型
│   └── ScreenInfo.cs                 # 屏幕信息模型
│
├── ViewModels/                       # ViewModel 层（MVVM）
│   ├── MainViewModel.cs              # 主窗口 ViewModel
│   ├── DockZoneViewModel.cs          # 抽屉区域 ViewModel
│   ├── WidgetContainerViewModel.cs   # 小组件容器 ViewModel
│   └── SettingsViewModel.cs          # 设置 ViewModel
│
├── Services/                         # 服务层
│   ├── Interfaces/                   # 服务接口
│   │   ├── IDesktopService.cs       # 桌面服务接口
│   │   ├── IWindowService.cs        # 窗口服务接口
│   │   ├── IDataService.cs          # 数据服务接口
│   │   └── IAnimationService.cs      # 动画服务接口
│   ├── DesktopService.cs             # 桌面服务实现（隐藏/显示桌面图标）
│   ├── WindowService.cs              # 窗口服务实现（多显示器管理）
│   ├── DataService.cs                # 数据服务实现（配置读写）
│   └── AnimationService.cs           # 动画服务实现（吸附收起动画）
│
├── Utils/                            # 工具类
│   ├── Win32Helper.cs                # Win32 API 辅助类
│   ├── ScreenHelper.cs               # 屏幕辅助类（多显示器支持）
│   ├── IconHelper.cs                 # 图标辅助类（获取快捷方式图标）
│   └── FileHelper.cs                 # 文件辅助类
│
├── Converters/                       # WPF 转换器
│   ├── BoolToVisibilityConverter.cs  # 布尔值转可见性
│   ├── PositionConverter.cs          # 位置转换器
│   └── EnumToDescriptionConverter.cs # 枚举转描述
│
├── Behaviors/                        # 行为
│   ├── DragDropBehavior.cs           # 拖放行为
│   ├── ResizeBehavior.cs            # 调整大小行为
│   └── MouseHoverBehavior.cs         # 鼠标悬停行为
│
├── Commands/                         # 命令
│   ├── RelayCommand.cs               # 同步命令基类
│   └── AsyncRelayCommand.cs           # 异步命令基类
│
├── Resources/                        # 资源文件
│   ├── Styles/                       # 样式
│   │   ├── AppStyles.xaml            # 全局样式
│   │   ├── ControlStyles.xaml        # 控件样式
│   │   └── AnimationStyles.xaml      # 动画样式
│   ├── Templates/                    # 模板
│   │   └── DataTemplates.xaml       # 数据模板
│   ├── Icons/                        # 图标资源
│   └── Strings/                      # 本地化字符串
│       └── AppResources.resx
│
├── Widgets/                          # 小组件实现
│   ├── ClockWidget/                  # 时钟小组件
│   ├── TodoWidget/                   # 待办事项小组件
│   └── NewsWidget/                   # 新闻小组件
│
├── Data/                             # 数据层
│   ├── Repositories/                 # 数据仓库
│   │   ├── IDockZoneRepository.cs   # 抽屉区域仓库接口
│   │   ├── DockZoneRepository.cs     # 抽屉区域仓库实现
│   │   ├── IShortcutRepository.cs    # 快捷方式仓库接口
│   │   └── ShortcutRepository.cs     # 快捷方式仓库实现
│   ├── Context/                      # 数据库上下文
│   │   └── AppDbContext.cs           # 应用数据库上下文
│   └── Migrations/                   # 数据库迁移
│
├── Configuration/                    # 配置
│   ├── AppConfiguration.cs           # 应用配置类
│   └── DockZoneConfiguration.cs      # 抽屉区域配置类
│
└── Extensions/                       # 扩展方法
    ├── WindowExtensions.cs           # 窗口扩展方法
    ├── ControlExtensions.cs          # 控件扩展方法
    └── EnumerableExtensions.cs       # 枚举扩展方法
```

## 目录说明

### Controls（自定义控件层）
封装可复用的 UI 组件，包括抽屉区域控件、小组件容器控件和快捷方式项控件。遵循 MVVM 模式，每个控件都有对应的 ViewModel。

### Models（数据模型层）
定义应用程序的数据结构，包括抽屉区域模型、小组件模型、快捷方式模型、设置模型和屏幕信息模型。使用 INotifyPropertyChanged 实现属性变更通知。

### ViewModels（ViewModel 层）
连接 View 和 Model，处理业务逻辑。包括主窗口 ViewModel、抽屉区域 ViewModel、小组件容器 ViewModel 和设置 ViewModel。

### Services（服务层）
提供应用程序的核心功能服务，包括桌面服务（管理桌面图标的隐藏和显示）、窗口服务（管理多显示器窗口）、数据服务（管理配置的读写）和动画服务（管理动画效果）。

### Utils（工具类）
提供通用的辅助方法，包括 Win32 API 辅助类、屏幕辅助类、图标辅助类和文件辅助类。

### Converters（转换器）
在数据绑定时转换数据类型，包括布尔值转可见性转换器、位置转换器和枚举转描述转换器。

### Behaviors（行为）
为控件添加交互行为，包括拖放行为、调整大小行为和鼠标悬停行为。

### Commands（命令）
提供命令基类，包括同步命令基类和异步命令基类。

### Resources（资源文件）
管理应用程序的资源，包括样式、模板、图标资源和本地化字符串。

### Widgets（小组件）
实现具体的小组件功能，包括时钟小组件、待办事项小组件和新闻小组件。每个小组件是一个独立的 UserControl，支持插件化架构。

### Data（数据层）
管理数据持久化，包括数据仓库、数据库上下文和数据库迁移脚本。使用 Repository 模式，支持多种数据源。

### Configuration（配置）
管理应用程序配置，包括应用配置类和抽屉区域配置类。使用强类型配置，支持配置的序列化和反序列化。

### Extensions（扩展方法）
为现有类型添加扩展方法，包括窗口扩展方法、控件扩展方法和枚举扩展方法。

## 架构原则

### MVVM 模式
- View（XAML）只负责 UI 呈现
- ViewModel 负责业务逻辑和数据绑定
- Model 负责数据结构

### 依赖注入
- 使用接口定义服务契约
- 通过构造函数注入依赖
- 便于测试和维护

### 单一职责原则
- 每个类只负责一个功能
- 方法应该短小精悍
- 避免大而全的类

### 开闭原则
- 对扩展开放，对修改关闭
- 使用接口和抽象类
- 插件化架构

### 依赖倒置原则
- 高层模块不依赖低层模块
- 都依赖于抽象
- 接口隔离

## 命名规范

### 文件命名
- XAML 文件：PascalCase，如 `DockZone.xaml`
- 代码文件：PascalCase，如 `DockZone.xaml.cs`
- 资源文件：PascalCase，如 `AppStyles.xaml`

### 命名空间
- 遵循目录结构
- 使用 PascalCase
- 示例：`DeskDock.Controls.DockZone`

### 类命名
- 控件：以 Control 结尾，如 `DockZoneControl`
- ViewModel：以 ViewModel 结尾，如 `DockZoneViewModel`
- Model：以 Model 结尾，如 `DockZoneModel`
- Service：以 Service 结尾，如 `DesktopService`
- Helper：以 Helper 结尾，如 `Win32Helper`
- Converter：以 Converter 结尾，如 `BoolToVisibilityConverter`
- Behavior：以 Behavior 结尾，如 `DragDropBehavior`

### 方法命名
- 使用 PascalCase
- 动词开头，如 `GetIcon`、`HideDesktop`
- 异步方法以 Async 结尾，如 `LoadDataAsync`

### 属性命名
- 使用 PascalCase
- 名词或名词短语，如 `Position`、`IsVisible`
- 布尔属性以 Is 开头，如 `IsEnabled`

## 扩展性考虑

### 插件架构
- 定义插件接口
- 使用反射加载插件
- 插件隔离和沙盒执行

### 主题系统
- 支持亮色/暗色主题
- 自定义主题
- 主题热切换

### 多语言支持
- 使用资源文件管理字符串
- 运行时切换语言
- 支持从右到左的语言

### AI 集成
- 定义 AI 服务接口
- 支持多种 AI 提供商
- 本地缓存和云同步

## 总结

这个目录结构遵循了 WPF + MVVM 的最佳实践，具有良好的可维护性、可扩展性和可测试性。通过清晰的分层和模块化设计，可以有效地组织代码，降低耦合度，提高开发效率。
