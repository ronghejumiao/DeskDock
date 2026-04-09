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

