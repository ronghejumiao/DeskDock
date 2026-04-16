# DeskDock Widgets 方案（小组件系统）

本文档描述 DeskDock 内置“小组件（Widgets）”的目标、组件清单、统一 UI 规范、数据模型与落地步骤，便于后续按模块持续扩展。

## 1. 目标与边界

目标：
- 让用户能在现有 `container` 内添加“可交互的信息卡片/工具卡片”，例如歌词、天气、新闻、便签等。
- Widgets 与现有容器体系一致：支持拖动/缩放（取决于容器是否允许）、支持 Hover/Dock 两种容器模式下展示与收起。
- 小组件配置可持久化，重启后自动恢复。

边界（建议）：
- 第一阶段不做第三方脚本插件运行环境（避免安全风险与维护成本）。
- 第一阶段以“内置组件 + 可选 Provider（HTTP API）”为主。
- 网络型组件需要明确失败态与缓存策略（离线可用或降级显示）。

## 2. 建议组件清单（第一批）

优先级建议按“闭环难度”与“用户价值”综合排序。

第一批（推荐先做）：
- 便签：文本/Markdown，支持固定高度、自动保存、搜索。
- 天气：当前 + 3-5 日，支持固定城市/自动定位（可后置），支持刷新间隔。
- 新闻：RSS/Atom 订阅聚合，支持关键词过滤、已读状态（可后置）。
- 时钟/番茄钟：低风险，UI 反馈明显，便于验证 Widget 框架。

第二批：
- 网易云音乐桌面歌词：需要“播放状态来源”与“歌词来源 Provider”，适配成本更高。
- 正在播放（零件化/可组合）：不交付固定布局成品，而是交付“可编辑容器 + 可选零件”；至少包含 `上一首/播放/下一首` 零件才算可用，其余零件按需添加（封面/曲目信息/进度/歌词/可视化等）。
- 系统监控：CPU/RAM/网速（Windows 上采集方式需要评估，避免高频刷新耗电）。
- 剪贴板历史：Windows 剪贴板监听与权限问题需要评估。

第三批（偏扩展）：
- 日历/日程摘要（可接 CalDAV/Outlook）
- 轻量看板（TODO/习惯打卡）

## 3. 统一 UI 规范（Widgets 视觉与交互）

建议统一成“卡片”体系，确保整体一致性：
- 外观：半透明背景 + 圆角 + 轻描边；Hover 时提升不透明度与描边亮度。
- Header（固定高度）：左侧标题，右侧按钮 `刷新` / `设置` / `关闭`。
- Body（内容区）：按组件定制。
- Footer（可选）：状态/更新时间/错误提示。

交互规范：
- 错误态必须可读：例如网络错误显示“重试”按钮与最近缓存时间。
- 所有组件应支持“暂停刷新”或合理刷新间隔，避免后台高占用。
- 对于会触发外部行为的按钮（打开链接/播放/删除）需二次确认或提供撤销（视风险）。

容器内布局建议：
- 组件默认尺寸要“合适”，避免首次添加时过大遮挡。
- 如果允许在容器内放多个 widgets，建议采用网格或流式布局；否则先实现“一个容器一个主 widget + 辅助 widgets”。

## 4. 数据模型与存储建议

项目当前已有 `Widgets` 表（见 `docs/DatabaseDesign.md`），可直接承载：
- `WidgetType`：字符串，例如 `note`, `weather`, `rss`, `lyrics`
- `Configuration`：JSON 字符串（UTF-8），存储组件配置（城市、刷新间隔、订阅源等）
- `ContainerId`：所属容器
- `PositionX/Y/Width/Height`：组件布局（若做容器内多 widget）
- `IsEnabled`：是否启用

同时仍可继续使用 `QSettings` 存储“全局配置”（例如 API Key、默认刷新策略、隐私开关等）。

配置 JSON 建议规范：
- 必须包含 `version` 字段，便于后续迁移
- 必须包含 `updatedAt`（UTC ISO 字符串）便于排查
- 组件内部应提供“默认配置生成器”，避免空配置导致崩溃

## 5. 运行时架构建议（Widgets Host）

建议新增三层结构：

1) `Widget`（纯 UI 组件）
- 继承 `QWidget`
- 提供 `setConfiguration(json)`、`configuration()`、`refresh()`、`setReadonly(bool)`
- 发出 `requestOpenUrl(url)` 等信号交给上层统一处理（避免组件自己乱调用 Win32）

2) `WidgetController`（业务/数据）
- 管理网络请求、缓存、节流、失败重试
- 为 UI 提供 ViewModel 数据（或直接信号）

3) `WidgetHost`（容器内承载）
- 负责创建/销毁 widget
- 统一 header 样式与按钮
- 管理编辑模式下的边框/拖动/缩放（若需要）

与现有容器的关系：
- `DockContainerWidget` 目前主要渲染“LaunchItems 网格”。建议未来支持两种内容模式：
  - `LaunchGrid`：现有入口网格
  - `Widgets`：一个或多个 widgets
- 中期可以支持“混排”（上方 widgets，下方入口），但第一阶段可以先做“单一模式”降低复杂度。

## 6. Provider 与网络策略（天气/新闻/歌词）

建议把所有外部数据源抽象成 Provider，组件只依赖接口，不依赖具体服务：
- WeatherProvider：Open-Meteo（免 Key）/ OpenWeather / WeatherAPI
- NewsProvider：RSS/Atom（推荐）或自定义 API
- LyricsProvider：网易云/本地 LRC/其它音乐源

缓存策略建议：
- 缓存放 SQLite（Widgets 配置 JSON 内存 `lastCache` 也可以，但不建议过大）
- 每个组件设置独立刷新间隔，默认 15-30 分钟（天气/新闻），歌词实时由播放器驱动

### 6.1 组合式 Widget（零件化）：以“正在播放”为例

对于“正在播放”这类强定制、强布局的组件，建议采用“零件化（Parts）”而不是交付一个固定 UI 的成品卡片：
- 用户先画出一个容器（可拖动/可四角放缩）作为组件画布，再向内部填充零件。
- 每个零件可独立拖动、缩放与修改样式，从而实现“完全自定义”的最终效果。

核心约束（建议）：
- “正在播放”组件至少需要 `上一首/播放/下一首` 零件才能启用（没有该零件则视为未完成配置，可提示用户补齐）。
- 其余零件为可选：专辑封面、歌曲名/作者名/专辑名、进度条、歌词、可视化律动等；用户可以只放“可视化 + 播放控制”，也可以拼出“封面-歌名-播放-进度-歌词”的经典卡片。

实现落地（建议）：
- 把“正在播放（零件化）”视为一个特殊的 `WidgetType=now_playing`：外层仍由现有容器承载；内部再维护一个 `parts[]` 列表（每个零件包含 `type/rect/style/config`）。
- 零件的外观/排版配置尽量独立（每个零件一套样式），同时允许提供“全局主题”作为默认值。

更完整的零件清单、交互流程与配置结构建议见：`docs/NowPlayingComposableWidget.md`。

## 7. 分阶段落地建议（最小可用到完整）

Phase 1：Widget 框架最小闭环
- 在配置窗口里支持“添加 Widget（便签）”
- Widget 保存配置到 `Widgets` 表
- 重启恢复渲染

Phase 2：网络型组件（天气/RSS）
- 增加 `QNetworkAccessManager` 封装与统一错误态
- 完整的刷新间隔与缓存

Phase 3：歌词与高级交互
- 播放状态采集（本地播放器/媒体会话 API）
- 歌词来源 Provider + LRC 渲染

## 8. 组件 UI 草案（建议）

便签（Note）
- Header：标题可编辑（可选）
- Body：Markdown 编辑器或纯文本
- Footer：字数/最后保存时间

天气（Weather）
- Header：城市 + 刷新
- Body：当前温度大字 + 图标 + 风/湿度；下方 3 日
- Footer：数据源与更新时间

新闻（RSS）
- Header：源选择/刷新
- Body：列表（标题+时间），点击打开系统浏览器
- Footer：关键词过滤状态

歌词（Lyrics）
- Header：歌曲名/锁定
- Body：当前行高亮 + 下一行弱化（或横向滚动单行）

## 9. 组件范式补充（容器分离 + 高解耦接入）

本节用于补充一套“可批量生产”的 Widgets 范式：每个组件用一致的方法产出（目录结构/注册/样式/配置/数据流），并与 DeskDock 现有容器（container）体系高度解耦。

### 9.1 容器分离策略（Widget Container 与 Launch Container 分开）

目标：让“承载应用入口（LaunchGrid）”与“承载小组件（Widget）”的容器在概念与实现上分离，避免同一容器混排导致的复杂度飙升。

建议做法：
- 在 `DockContainers` 增加字段（例如 `ContentType` / `ContainerKind`）：
  - `0 = Launch`：现有容器（保持当前渲染与交互）
  - `1 = Widget`：小组件容器（只承载 Widget）
- `Widgets.ContainerId` 只绑定到 `ContentType=Widget` 的容器。

迁移建议：
- 当前数据库初始化使用 `CREATE TABLE IF NOT EXISTS`，不会自动升级旧表结构；需在启动时做一次轻量迁移：
  - 检测 `DockContainers` 是否存在 `ContentType` 列；不存在则 `ALTER TABLE DockContainers ADD COLUMN ContentType INTEGER NOT NULL DEFAULT 0`。

运行时渲染建议：
- 保留现有 `DockContainerWidget` 仅用于 `Launch` 容器；
- 新增 `WidgetContainerWidget` 专用于 `Widget` 容器（承载 1 个主 Widget，后续再扩展多 widget 布局）。

### 9.2 强制三层结构（View / Controller / Host）

为保证“高解耦 + 可扩展 + 可测试”，建议对每个 Widget 强制采用三层结构：

1) `WidgetView`（纯 UI）
- 继承 `QWidget`（或 Qt UI 组件）
- 只负责渲染与交互，不直接访问 Win32/网络/数据库
- 通过 `setViewModel(...)` / `setState(...)` 更新显示

2) `WidgetController`（业务/数据）
- 负责配置解析、配置迁移、数据获取（Provider）、缓存、节流、失败重试
- 与 UI 通过 Qt 信号/槽通信（或轻量 ViewModel 对象）

3) `WidgetHost`（卡片宿主）
- 统一 Header（标题、刷新/设置/关闭按钮）
- 统一错误态（重试、最近缓存时间、降级文案）
- 统一外部动作出口（例如 `requestOpenUrl(url)` 由 Host 上抛，避免 Widget 内部直接调用系统 API）

### 9.3 统一注册/工厂（生产范式的关键）

建议引入 `WidgetRegistry`（注册表）与 `WidgetFactory`（工厂）：

`WidgetDescriptor`（元数据）至少包含：
- `typeId`：如 `note` / `weather` / `rss` / `now_playing`
- `displayName`：用于“添加组件”弹窗展示
- `defaultSize`：默认放置尺寸（用于放置预览框）
- `configVersion`：配置版本（配合迁移）
- `capabilities`：是否支持 `refresh/settings/close`

`WidgetFactory`（创建器）至少包含：
- `defaultConfig()`：返回带 `version/updatedAt` 的默认 JSON
- `migrateConfig(oldJson)`：配置升级策略
- `createController(...)`
- `createView(...)`

接入流程（新增组件时的“固定动作”）：
1) 新建 `Widgets/<TypeId>/...` 目录
2) 实现 View + Controller +（可选）SettingsDialog
3) 在 `WidgetRegistry` 注册 `WidgetDescriptor + Factory`
4) 自动出现在“添加组件”弹窗中，无需改动其他模块

### 9.4 统一样式与响应式（WidgetCard + SizeClass）

为实现“每个组件风格一致、响应式一致”，建议由 Host 提供统一的 `WidgetCard` 视觉与布局：
- 外观：半透明背景、圆角、轻描边；Hover 时提升不透明度与描边亮度（与第 3 节一致）
- 布局：Header / Body / Footer
- 交互：按钮热区、禁用态、加载态、错误态统一

响应式建议：引入 `SizeClass`
- Host 根据容器宽高计算 `S/M/L`（或 2 档 `Compact/Regular`）
- Host 将 `SizeClass` 下发给 View（例如 `setSizeClass(SizeClass)`）
- 每个 Widget 至少提供 `Compact/Regular` 两套布局策略

## 10. 编辑模式交互补充（添加组件 → 放置到桌面）

目标：编辑模式下提供稳定、可复制的“组件放置”流程。

建议流程：
- 进入编辑模式后，从左至右三个按钮：`添加容器`、`添加组件`、`返回`
- 点击 `添加组件`：
  1) 弹出 `WidgetPickerDialog`（组件列表来自 `WidgetRegistry`）
  2) 选择组件后进入“放置模式”：鼠标跟随一个半透明预览框（使用 `WidgetDescriptor.defaultSize`）
  3) 用户在桌面点击一次确定位置 → 创建 `ContentType=Widget` 的 DockContainer 并保存
  4) 同时创建一条 `Widgets` 记录，绑定到新容器的 `ContainerId`，写入默认配置 JSON
  5) 退出放置模式（若该组件为“组合式/零件化”，则可直接进入容器内的“填充零件”编辑引导）

实现建议：
- “放置模式”的交互建议由 `DesktopCanvasWidget` 负责（光标、预览框、点击落点、取消放置）
- 数据落库由 Service 层完成（容器保存 + widget 保存）
- UI 渲染通过刷新容器列表/增量添加容器实现

## 11. 第三方复用策略（何时迁移成熟项目，何时自研）

### 11.1 推荐复用的类型（通常坑多、边界多）
- Windows 系统集成类：媒体会话（系统播放信息/播放控制）、系统监控（CPU/RAM/网速）、剪贴板历史等
  - 原因：涉及 Win32/WinRT/权限/多设备边界，迁移成熟实现更稳

### 11.2 推荐自研的类型（协议简单、可降级、可控）
- RSS/Atom 新闻聚合：用 Qt 的 XML/网络能力自研通常成本低，且便于做“失败态 + 缓存 + 降级”
- 天气 Provider：HTTP+JSON，按 Provider 抽象实现即可

### 11.3 复用项目评估清单（落地前必须过一遍）
- License：优先 MIT/BSD/Apache-2.0；避免强传染许可证影响桌面分发
- 维护活跃度：近一年提交/issue 响应
- 体积与构建：是否易于用 CMake 集成；是否引入过重依赖
- 安全与合规：是否涉及版权/抓取/账号登录等灰区能力
