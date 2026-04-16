# 正在播放组件：零件化（Composable Parts）方案

本文档补充 `docs/WidgetsProposal.md` 中“正在播放（Now Playing）组件”的零件化架构：当用户选择添加正在播放组件时，不交付一个固定布局的成品，而是交付“可编辑容器 + 可选零件”，由用户自行拼装布局与样式。

## 1. 目标

- 强布局自定义：同一套数据源（播放状态/歌词）下，允许用户做出完全不同的 UI。
- 复用与演进：零件可复用到其它组件（例如“迷你播放器”“歌词条”“可视化条”），也便于后续新增零件而不破坏旧布局。
- 低学习成本：把“做一个播放器卡片”拆成“先放一个画布，再往里加积木”，符合现有容器编辑心智。

## 2. 概念与术语

- 外层容器（Container）：DeskDock 现有可拖动/可四角放缩的容器，负责桌面上的位置与尺寸。
- 组合式 Widget（Composite Widget）：例如 `WidgetType=now_playing`，本身只是“画布 + 数据源 + 零件管理”。
- 零件（Part）：组合式 Widget 内部的最小可视/可交互单元。每个零件独立拥有：
  - 布局：`rect`（在容器内的坐标与尺寸）
  - 样式：`style`（颜色/字体/圆角/透明度/间距等）
  - 行为/配置：`config`（例如是否显示专辑名、歌词行数、可视化模式等）

## 3. 零件清单（建议）

下列零件可作为第一版目标清单（不需要一次性全部实现，先把框架跑通）：

必选（启用条件）：
- `TransportControlsPart`：上一首 / 播放(暂停) / 下一首

可选：
- `CoverArtPart`：专辑封面（可选圆角/模糊背景/点击打开播放器）
- `TrackMetaPart`：歌曲名 + 作者名 + 专辑名（可配置显示字段与换行规则）
- `ProgressPart`：进度条（可拖动 seek / 可选显示已播与总时长）
- `LyricsPart`：歌词（行数、滚动方式、高亮样式、无歌词降级文案）
- `VisualizerPart`：可视化律动（频谱/波形/粒子等，允许不同宽高比的展示）

## 4. 启用规则（关键约束）

“正在播放（零件化）”组件是否可用，建议由以下规则决定：
- 当且仅当存在 `TransportControlsPart` 时，组件进入“可用态”：
  - 播放控制事件可触发（上一首/播放/下一首）
  - 播放状态订阅开始（或提升订阅频率）
- 若未放置 `TransportControlsPart`：
  - 组件显示“未完成配置”的引导态（提示添加播放控制零件）
  - 其它零件可继续放置与预览样式，但不保证实时刷新（避免后台无意义订阅）

## 5. 交互流程（建议）

### 5.1 添加组件

1) 用户选择 `正在播放（零件化）`
2) 进入“放置模式”：先画出一个容器位置与尺寸（可拖动/可四角放缩）
3) 创建 `WidgetType=now_playing` 记录并绑定到该容器
4) 自动进入该容器的“填充零件”模式（也可以在容器菜单中再次进入）

### 5.2 填充零件

- 添加零件：从“零件面板”选择零件 → 在容器内点击放置
- 编辑零件：选中零件后可拖动、缩放、调整层级（置顶/置底）
- 样式设置：每个零件独立设置样式；可提供“应用到同类零件”便捷操作
- 对齐辅助：吸附网格/参考线/间距提示（可后置）

## 6. 配置结构（建议）

建议将组合式 Widget 的配置统一放在 `Widgets.Configuration` 中（JSON，UTF-8），结构示例：

```json
{
  "version": 1,
  "updatedAt": "2026-04-10T00:00:00Z",
  "globalStyle": {
    "textColor": "#FFFFFF",
    "accentColor": "#4DA3FF"
  },
  "parts": [
    {
      "id": "p1",
      "type": "transport_controls",
      "rect": { "x": 16, "y": 16, "w": 220, "h": 56 },
      "style": { "iconSize": 24, "gap": 12 },
      "config": { "showPrevNext": true }
    },
    {
      "id": "p2",
      "type": "visualizer",
      "rect": { "x": 16, "y": 88, "w": 420, "h": 140 },
      "style": { "barColor": "#4DA3FF", "backgroundOpacity": 0.2 },
      "config": { "mode": "spectrum" }
    }
  ],
  "dataSource": {
    "provider": "windows_media_session",
    "lyricsProvider": "netease_optional"
  }
}
```

说明：
- `parts[].rect` 采用容器内坐标系；容器大小变化时可先做简单缩放适配（或只做 `SizeClass` 触发布局策略，后置实现约束布局）。
- `style` 与 `config` 字段应允许随零件类型演进；用 `version` + 迁移策略保证兼容。

## 7. 示例布局（用于产品表达）

示例 A（经典卡片）：
- 左：`CoverArtPart`
- 右上：`TrackMetaPart`
- 右中：`TransportControlsPart`
- 右下：`ProgressPart`
- 底部：`LyricsPart`

示例 B（高长条律动）：
- 上：`VisualizerPart`（高长宽比）
- 下：`TransportControlsPart`
- （可选）角落放一个 `TrackMetaPart` 作为提示

## 8. 迭代建议

- 先做“零件框架 + 1 个必选零件 + 1~2 个可选零件”，跑通“放置容器 → 填充零件 → 保存/恢复”闭环。
- 再逐步补齐歌词、可视化等复杂零件；复杂零件优先确保失败态与降级展示（例如无歌词、无频谱数据）。

