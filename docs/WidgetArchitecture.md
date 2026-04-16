# DeskDock 小组件架构总览

本文档用于统一管理 DeskDock 所有小组件（Widgets）的架构设计、编号、分层、生命周期与接入规范。

当前约定：
- 小组件按能力域编号
- 每个小组件必须遵循统一的宿主、状态、Provider、配置与编辑流程
- 本文档只定义“总架构”
- 各小组件的详细设计单独拆文档维护

---

## 1. 目标

DeskDock 的小组件系统需要同时满足以下目标：

- 与现有 container 系统深度结合，而不是另起一套窗口系统
- 支持“桌面直接排布 + 轻量配置面板”的编辑方式
- 支持不同播放器、不同数据源、不同外部服务的统一接入
- 支持后续持续增加新的小组件，而不破坏已有结构
- 支持零件化组件与普通单体组件两种形态

---

## 2. 统一分层

所有小组件统一采用以下五层：

### 2.1 Widget Host 层

负责把小组件挂载到 DeskDock 的 container 中。

职责：
- 管理 container 与 widget 的绑定关系
- 管理编辑态、mask、配置面板、保存/取消
- 管理 widget 的创建、销毁、恢复
- 向 widget 下发尺寸变化、编辑状态、交互状态

在当前项目中：
- container 仍然由 `DockContainerWidget` 承载
- widget 由 `Widgets` 表驱动恢复
- 编辑入口由桌面右键或总编辑模式触发

### 2.2 Widget View 层

负责纯 UI 渲染。

职责：
- 只接收统一状态，不直接访问播放器或外部接口
- 渲染组件本体或内部零件
- 响应拖拽、缩放、选中、样式变化

要求：
- 不直接访问数据库
- 不直接调用系统播放器接口
- 不直接承担数据轮询

### 2.3 Widget Controller 层

负责 widget 的运行时协调。

职责：
- 订阅 Provider 数据
- 维护统一状态
- 把状态分发给 View
- 接收用户操作并转成控制命令

### 2.4 Provider 层

负责外部数据源接入。

职责：
- 对接系统 API、播放器 API、网络服务、系统状态
- 输出统一数据模型
- 隐藏不同来源的差异

### 2.5 Persistence 层

负责配置与运行状态持久化。

职责：
- 保存小组件配置
- 保存零件布局与样式
- 保存每类小组件的版本号与迁移信息

---

## 3. 小组件分类

DeskDock 小组件分为两类：

### 3.1 单体组件

特点：
- 一个 widget 对应一个完整 UI
- 适合天气、RSS、便签、时钟等

### 3.2 零件化组件

特点：
- 一个 widget 内部由多个 part 组成
- 零件可单独增删、拖动、缩放、改样式
- 适合播放器、系统监控面板、可视化卡片等

当前：
- `正在播放` 作为第一个零件化组件

---

## 4. 统一数据模型约束

每个小组件至少应包含：

- `widgetType`
- `version`
- `updatedAt`
- `configuration`

零件化组件额外包含：

- `designSize`
- `resizeMode`
- `parts[]`

每个 `part` 至少包含：

- `id`
- `type`
- `rect`
- `style`
- `config`

---

## 5. 统一编辑流程

所有小组件后续都应尽量复用同一套编辑流程：

1. 用户进入某个 container 的编辑会话
2. container 进入“编辑锁定态”
3. 该 container 禁止再次右键打开自己的菜单
4. widget 在 container 内直接编辑
5. 右侧或悬浮轻量面板只负责配置，不负责主排布
6. 保存时写回数据库
7. 取消时回滚到进入编辑前的配置

说明：
- “编辑锁定态”只作用于当前 container
- 不能因为进入某个 container 的编辑，就影响其他 container 的正常右键行为

---

## 6. 编号体系

后续所有小组件按编号登记。

### 1. 播放器组件（正在播放）

类型：
- 零件化组件

目标：
- 兼容不同播放器软件
- 通过统一状态驱动零件渲染
- 支持播放控制、进度、封面、元信息、歌词、可视化等能力

对应详设：
- `docs/NowPlayingComposableWidget.md`

---

## 7. 1号组件：播放器组件总体方案

### 7.1 定位

1号组件不是“某个播放器专用组件”，而是“统一播放器状态组件”。

也就是说：
- UI 层不直接绑定 Spotify / 网易云 / QQ 音乐 / Foobar
- UI 只绑定一份统一的 `NowPlayingState`
- 不同播放器通过 Provider 适配到统一状态

### 7.2 推荐总体架构

建议采用四段式：

1. `INowPlayingProvider`
2. `NowPlayingProviderManager`
3. `NowPlayingSessionController`
4. `NowPlayingComposableWidget`

#### `INowPlayingProvider`

每个播放器或数据源一个 provider。

统一职责：
- 探测当前是否可用
- 输出统一播放状态
- 执行上一首/播放暂停/下一首/跳转

#### `NowPlayingProviderManager`

负责统一管理多个 provider。

职责：
- 注册所有 provider
- 选择当前活跃 provider
- 在多个播放器同时存在时决定优先级
- 对外只暴露一个统一活动会话

#### `NowPlayingSessionController`

负责把 provider 数据变成 UI 可直接使用的运行时状态。

职责：
- 对外输出统一状态
- 接收 UI 控制命令
- 做节流、去抖、状态合并、错误处理

#### `NowPlayingComposableWidget`

负责最终渲染。

职责：
- 根据 `NowPlayingState` 刷新各零件
- 在编辑态支持零件拖动、缩放、样式修改
- 在运行态负责纯展示和交互

---

## 8. 1号组件统一状态模型

建议统一为 `NowPlayingState`：

- `playerId`
- `playerName`
- `isAvailable`
- `isPlaying`
- `title`
- `artist`
- `album`
- `artwork`
- `positionMs`
- `durationMs`
- `canPlayPause`
- `canPrevious`
- `canNext`
- `canSeek`
- `lyrics`
- `lastUpdatedAt`

后续可扩展：
- `shuffleEnabled`
- `repeatMode`
- `volume`
- `audioLevel`
- `spectrum`

---

## 9. 1号组件 Provider 适配策略

为了适配不同播放器，建议按优先级接入：

### 第一层：系统媒体会话 Provider

作为第一优先级主方案。

原因：
- 能兼容大量现代播放器
- 能拿到基础播放信息和控制能力
- 最适合作为“第一个打通版本”

至少要支持：
- 曲目名称
- 作者
- 专辑
- 封面
- 播放状态
- 上一首 / 播放暂停 / 下一首
- 进度与时长

### 第二层：播放器专用 Provider

用于补强系统媒体会话拿不到的能力。

例如：
- 歌词
- 更稳定的封面
- 更完整的播放列表状态
- 专有播放器的高级控制

### 第三层：兜底 Provider

仅在前两层失败时使用。

用途：
- 尝试基于窗口标题、进程信息做最基础识别

注意：
- 兜底 Provider 不适合作为正式完整功能来源

---

## 10. 1号组件零件绑定方式

各零件只绑定统一状态，不绑定具体播放器。

建议映射：

- `cover_art` → `artwork`
- `track_meta` → `title / artist / album`
- `transport_controls` → `previous / playPause / next`
- `progress` → `positionMs / durationMs / seekTo`
- `lyrics` → `lyrics`
- `visualizer` → `audioLevel / spectrum`

---

## 11. 1号组件完整打通方案

建议分四个阶段推进。

### 阶段 A：打通最小闭环

目标：
- 能显示真实播放器状态
- 能控制播放
- 能驱动现有零件化 UI

范围：
- 实现 `SystemMediaSessionProvider`
- 实现统一 `NowPlayingState`
- 让 `NowPlayingSessionController` 真正从 provider 取数据，而不是仅停留在占位数据
- 打通以下零件：
  - `transport_controls`
  - `track_meta`
  - `cover_art`
  - `progress`

完成标志：
- 至少一个真实播放器可以显示和控制

### 阶段 B：打通多播放器选择

目标：
- 支持多个播放器共存

范围：
- 引入 `NowPlayingProviderManager`
- 实现 active provider 选择规则
- 增加默认播放器或自动跟随策略

完成标志：
- 系统里多个播放器同时存在时，组件行为稳定可预期

### 阶段 C：打通歌词与增强信息

目标：
- 提升“内容完整度”

范围：
- 增加歌词 provider
- 将歌词接入 `lyrics` 零件
- 做无歌词降级态

### 阶段 D：打通可视化与高级能力

目标：
- 提升表现力

范围：
- 接入音频幅度或频谱数据
- 驱动 `visualizer` 零件
- 增加更多样式和动画模式

---

## 12. 对当前项目的直接落地建议

当前最应该先做的，不是继续扩充 UI，而是把运行链路先打穿：

1. 定义 `NowPlayingState`
2. 定义 `INowPlayingProvider`
3. 先实现一个 `SystemMediaSessionProvider`
4. 让 `NowPlayingSessionController` 改为真正消费 provider
5. 让现有零件绑定真实状态
6. 跑通一个真实播放器
7. 再考虑歌词与可视化

---

## 13. 后续文档约定

后续每个小组件建议单独新增一份详细设计文档，命名建议：

- `docs/Widget_01_NowPlaying.md`
- `docs/Widget_02_Weather.md`
- `docs/Widget_03_RSS.md`

当前：
- 1号组件详细方案暂由 `docs/NowPlayingComposableWidget.md` 承载

