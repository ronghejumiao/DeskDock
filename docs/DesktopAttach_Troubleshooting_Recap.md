# DeskDock：Win + D 隐藏、桌面挂载不可见与右侧缝隙问题复盘

日期：2026-02-11  


---

## 1. 背景：为什么要从 C# / WPF 迁移到 C++ / Qt

项目现状：
- **EdgeDock（C# + WPF）**：已实现“容器划区 + 持久化 + 桌面图标隐藏/恢复”的核心闭环，但在尝试将 WPF 主窗口 `SetParent` 挂到桌面宿主（WorkerW/Progman）后，出现稳定性问题。
- **DeskDock（C++ + Qt）**：目标是用 Qt 负责 UI，用 Win32 API 做桌面层挂载，获得可控的窗口层级与绘制行为。

迁移动机（关键结论）：
- WPF 的透明/合成渲染路径在“变为子窗口（SetParent）”后容易出现异常：**鼠标命中/交互正常，但内容不可见**（典型表现）。
- 因此迁移到 Qt，并将“桌面挂载”作为阶段 1 的优先事项（见 MigrationPlan 阶段 1）。

相关参考：
- 迁移计划：[MigrationPlan.md](file:///d:/vsfiles/EdgeDock/MigrationPlan.md)

---

## 2. 目标：真正桌面化（可挂载、可见、抗 Win + D）

本轮我们把“真正桌面化”的验收拆成三条硬指标：
- **可挂载**：窗口层级正确进入桌面体系（Progman / DefView / WorkerW）。
- **可见**：不仅能命中，还要稳定绘制，不能出现“可点但看不见”。
- **抗 Win + D**：系统“显示桌面”不会把 DeskDock 一起隐藏或移出屏幕。

---

## 3. 关键实现：Qt + Win32 的桌面挂载结构

核心实现文件：
- Qt 侧创建覆盖窗口与 keep-alive：[DeskDock.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.cpp)
- Win32 侧查找宿主、创建 Host、挂载与保活：[Win32Helper.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Utils/Win32Helper.cpp)

推荐理解方式：把最终结构看成两层
- **Qt 的真正 HWND**（`desktopRoot`，`Qt::WA_NativeWindow`）
- **中间 Host HWND**（`DeskDockHostWindow`），用于吸收桌面父窗口的特殊行为、便于统一 `SetWindowPos/Redraw` 与保活

典型层级（实际会随系统版本有所差异）：
- `Progman`（Program Manager）
  - `SHELLDLL_DefView`
    - `DeskDockHostWindow`
      - `Qt...QWindowIcon`（Qt 顶层窗口 HWND）
    - `SysListView32` / `FolderView`（桌面图标）

---

## 4. 问题 1：Win + D 后窗口被隐藏 / 移出屏幕

### 4.1 现象
- 按下 Win + D 后，DeskDock 不再可见，或者被移动到不可见区域（典型 offscreen 坐标在 -32000 附近）。

### 4.2 解决策略

双保险方案：
- **拦截 Win + D**：键盘钩子捕获 Win 键 + D 组合，阻断系统“显示桌面”。
- **保活修复**：定时调用 `ensureAttachedWindowVisible`：
  - 发现 offscreen（Win + D 典型位置）→ 拉回并重设位置/尺寸
  - 发现窗口被隐藏或最小化 → 立即恢复显示

对应实现入口：
- Win + D 键盘钩子与保活逻辑：[Win32Helper.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Utils/Win32Helper.cpp)
- keep-alive 定时器：[DeskDock.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.cpp)

---

## 5. 问题 2：真正挂载后“不可见但可交互”

### 5.1 现象
- 右键被正确拦截、鼠标事件命中正常（说明窗口几何覆盖与输入链路正常）
- 但桌面上看不到任何 UI（说明绘制/合成链路出了问题）

### 5.2 关键排查点（按优先级）
- **挂载到了哪个桌面宿主**：WorkerW 分支很多，挂错会导致被遮挡或被裁剪。
- **父子窗口关系是否正确**：Qt HWND 是否确实成为 Host 子窗口，Host 是否确实成为 DefView 子窗口。
- **是否存在影响 DWM 合成的扩展样式**：
  - `WS_EX_LAYERED` / `WS_EX_TRANSPARENT` 常导致“命中/绘制不一致”
  - `WS_EX_NOREDIRECTIONBITMAP` 会改变 DWM 重定向策略，可能导致局部区域不合成
- **强制重绘是否有效**：`InvalidateRect` / `UpdateWindow` / `RedrawWindow`

### 5.3 本轮采取的核心修复组合
- 明确桌面宿主选择策略，并在 attach 与 keep-alive 中持续校正。
- 创建中间 Host 窗口吸收宿主行为，并对 Host 与 Qt HWND 做尺寸同步。
- 清理 Qt HWND 扩展样式：去除 layered/transparent，并在保活中持续清除 `WS_EX_NOREDIRECTIONBITMAP`。

关键实现位置：
- attach 主流程：[Win32Helper::attachWindowToDesktopHost](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Utils/Win32Helper.cpp)
- keep-alive 修复：[Win32Helper::ensureAttachedWindowVisible](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Utils/Win32Helper.cpp)

---

## 6. 问题 3：覆盖范围不完整（底部/右侧露底）

### 6.1 现象
- 窗口可见，但未覆盖完整桌面区域（不含任务栏），某些区域能看到壁纸。
- 在“露出来”的区域，右键仍可能被正确拦截，提示问题可能不是纯几何覆盖。

### 6.2 修复方向
- Host 创建与同步尺寸时优先使用 **父窗口 ClientRect**，避免 WindowRect / DPI / 边框带来的误差。
- keep-alive 中对 Host 和 Qt HWND 做持续的几何同步，抵抗 Explorer 动态调整父窗口尺寸造成的错位。

对应实现位置：
- Host 创建与尺寸策略：[Win32Helper.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Utils/Win32Helper.cpp)

---

## 7. 问题 4：右侧不知名缝隙（约 12–14px，100%/125% 都存在）

### 7.1 现象特征（决定排障方向）
- 右侧出现 12–14px 壁纸漏缝。
- 日志显示 Host/Qt 的 windowRect 已经“盖过”右边界，但仍能看见漏缝。
- 同时该区域依旧能拦截右键：**命中覆盖 ≠ 绘制覆盖**。

这意味着：仅靠“把窗口再往右加宽”并不等价于解决问题，因为根因可能是：
- 桌面宿主（DefView / ListView）对子窗口的裁剪 region
- Qt 在该层级下出现的合成/重定向缺口（尤其涉及 `NOREDIRECTIONBITMAP` / DPI 对齐）

### 7.2 最终对抗方案：右侧安全外扩（bleedRight）+ UI 布局抵消

目标：把“可能不绘制/不合成的尾部区域”推到屏幕外，同时保证 UI 不被外扩宽度带偏。

做法：
- Win32 层：
  - Qt HWND 宽度 = 桌面宽度 + `bleedRight`
  - `bleedRight` 动态计算：按桌面宽度的 1%（带最小/最大阈值），避免 4K 与不同缩放下固定值失效
- Qt 布局层：
  - 画布保持铺满（不缩小绘制区域）；仅对“右上角按钮 overlay”增加右内边距 = `bleedRight` 进行视觉抵消
  - 这样既能把潜在的尾部缺口推到屏幕外，又不会让按钮区域整体右移或挤压绘制区域

关键实现位置：
- `bleedRight` 计算与应用：[Win32Helper.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Utils/Win32Helper.cpp)
- 布局 margin 抵消：[DeskDock.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.cpp)

---

## 8. 问题 5：绘制/配置遮罩（Mask）右侧出现缝隙，且缝隙无法起笔绘制

### 8.1 现象
- 进入编辑/绘制流程后，Mask 右侧出现一条与之前“右侧缝隙”类似的空白带。
- 无法从该空白带区域起笔绘制容器；但从可绘制区域起笔拖拽时，矩形可以延伸到空白带附近，超出部分不可见/像被裁剪。

### 8.2 根因
- 为了对抗桌面挂载下的“右侧缝隙”，Win32 层将 Qt 顶层窗口宽度扩展为 `桌面宽度 + bleedRight`，把“可能不绘制/不合成的尾部”推到屏幕外。
- 但 Qt 侧如果用 `layout contentsMargins.right = bleedRight` 直接抵消外扩，会导致画布/遮罩实际可用区域变窄：可视屏幕右侧对应到“画布以外的区域”，从而出现 Mask 缝隙与绘制受限。

### 8.3 修复方案
- **画布/遮罩必须铺满**：`rootLayout` 不再使用 `bleedRight` 缩小画布；保持内容边距为 0，确保 `DesktopCanvasWidget` 与 `ConfigurationMaskWidget` 覆盖整个窗口（含可视屏幕区域）。
- **只对 UI 叠层做抵消**：将右上角按钮区域单独作为 overlay 容器，通过 overlay 的右内边距增加 `bleedRight`，把按钮视觉位置“拉回”到真实桌面右边界。

关键实现位置：
- 画布/遮罩覆盖： [DeskDock.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/DeskDock.cpp)
- Mask 逻辑： [ConfigurationMaskWidget.cpp](file:///d:/vsfiles/EdgeDock/DeskDock/DeskDock/Controls/ConfigurationMaskWidget.cpp)

---

## 9. 过程中遇到的工程问题

- **LNK1168**：链接失败（DeskDock.exe 被占用）。处理方式：停止运行中的 DeskDock 进程后重新构建。

---

## 10. 复用建议：以后遇到类似问题怎么排查

建议按“先命中、再绘制、最后抗系统行为”的顺序：
- **命中**：先确认窗口层级与几何是否覆盖到目标区域（Spy++ / 日志 windowRect）。
- **绘制**：若命中正常但不可见，优先检查扩展样式（layered/transparent/noredirection）与 DWM 行为，并加入强制重绘。
- **抗系统行为**：Win + D / Explorer 重排要靠保活与校正机制对抗，不能只依赖一次性 attach。
