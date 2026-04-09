# Steam 游戏图标获取与解析（DeskDock）

本文档说明 DeskDock 在 Windows 上为 Steam 游戏解析“清晰、透明正确”的图标时，采用的优先级策略、数据来源和回退路径。

## 背景与问题

Steam 游戏在系统里常以多种形式出现，例如：

- `shell:AppsFolder\\steam://rungameid/<appid>`（常见于“添加应用窗口”的 AppsFolder 枚举结果）
- `steam.exe -applaunch <appid>` 或 `steam://rungameid/<appid>`（快捷方式/启动项的不同写法）
- 游戏真实安装目录下的 `<Game>.exe`（例如 `E:\\SteamLibrary\\steamapps\\common\\...\\Game.exe`）

如果只从 Steam 的 `appcache\\librarycache\\<appid>` 读取资源，通常会遇到两类体验问题：

1. 透明区域显示为黑色
   - librarycache 里经常是 `jpg`（不支持 alpha 透明），或是用于商店/库展示的平面图，并非系统图标素材。
2. 小尺寸图标模糊
   - 横幅/封面类图片缩放到 48/64px 会丢失细节；而真正的 `.ico` 或 exe 内嵌图标通常带多尺寸并针对小尺寸优化。

因此 DeskDock 对 Steam 游戏图标采用“优先使用 ico / exe 提取，最后再回退到 librarycache”的策略。

## 图标解析优先级（从高到低）

当候选项可解析出 `appid`（例如 `413150`）后，按以下顺序尝试：

### 1) 从 Steam 桌面 `.url` 快捷方式建立 appid -> ico 映射（推荐）

Steam 生成的桌面快捷方式常为 `.url` 文件，内容通常同时包含：

```ini
[InternetShortcut]
URL=steam://rungameid/620
IconFile=D:\Steam\steam\games\0121f85746c30090f72e2ba7eb5528fdfffa70b6.ico
IconIndex=0
```

这意味着 `.url` 自带了最可靠的本地映射：

- `appid`（来自 `URL=steam://rungameid/<appid>`）
- `ico` 文件路径（来自 `IconFile=...\\steam\\games\\<hash>.ico`）

DeskDock 的行为：

- 扫描用户桌面与公共桌面中的 `*.url`
- 解析 `URL=` 得到 appid
- 解析 `IconFile=` 得到 `.ico` 的绝对路径
- 若该 `.ico` 存在，直接将候选项的 `iconPath` 指向该 `.ico`

优点：

- 图标清晰、透明正确（.ico）
- 解析成本低，不依赖外部网络

注意：

- 仅凭 `steam\\games\\<hash>.ico` 的文件名通常无法反推 appid；`.url` 是关键的“绑定来源”。

### 2) 解析 Steam 库路径与 appmanifest，定位游戏安装目录，从游戏 exe 提取图标

如果没有对应 `.url`（或用户没有创建桌面快捷方式），DeskDock 会尝试定位游戏安装目录并从游戏 exe 提取内嵌 icon：

1. 获取 Steam root（多来源）：
   - 注册表 `HKCU\\Software\\Valve\\Steam` 的 `SteamPath/InstallPath`
   - 若候选项的 `filePath/iconPath` 中可见 `steam.exe`，则使用 `steam.exe` 所在目录作为 root
2. 从 `steamapps\\libraryfolders.vdf` 读取所有库路径（包含跨盘库）
3. 读取对应库路径下的 `steamapps\\appmanifest_<appid>.acf`，解析 `"installdir"`（例如 `Stardew Valley`）
4. 拼出安装目录：
   - `<libraryRoot>\\steamapps\\common\\<installdir>`
5. 在安装目录下递归扫描 `*.exe`（有上限），用启发式规则挑选最可能的“主程序 exe”，然后将 `iconPath` 指向该 exe
6. UI 层使用 Win32 提取（`PrivateExtractIconsW`/`SHGetFileInfoW`）得到清晰 icon

优点：

- 不依赖 Steam 缓存图片
- 透明与清晰度通常优于 librarycache

限制：

- 对一些复杂目录结构的游戏，启发式可能选到非主 exe（但通常仍有可用图标）

### 3) 回退：从 `appcache\\librarycache\\<appid>` 读取图片字节（jpg/png）

当以上两种方式均失败时，DeskDock 才会回退到 Steam 缓存图片：

- `<steamRoot>\\appcache\\librarycache\\<appid>\\...`

DeskDock 会优先尝试一些常见文件名（如 `logo.png`、`header.jpg` 等），以及哈希命名的 `*.jpg/*.png`。

说明：

- 该回退路径能“保证有图”，但可能会出现“透明发黑”和“缩放模糊”的体验问题，因此优先级最低。

## 关键实现点（代码位置）

主要逻辑集中在：

- `DeskDock/Services/AppDiscoveryService.cpp`
  - `tryExtractSteamAppId(...)`：从 `steam://...`、`shell:AppsFolder\\steam://...`、`-applaunch <id>` 等解析 appid
  - `discoverUwpAppsFolder()`：对 AppsFolder 枚举结果也执行 Steam 图标填充
  - `tryResolveSteamIconFromDesktopUrlShortcuts(...)`：从桌面 `.url` 解析 `IconFile`
  - `steamLibraryRootsFromLibraryFoldersVdf(...)` + `appmanifest_<appid>.acf`：定位安装目录
  - `tryResolveSteamGameExeForIcon(...)`：挑选 exe 并用于提取 icon

UI 渲染侧的补充：

- `.ico` 也被纳入“高质量提取”分支（与 exe/dll 同级），以避免 `QFileIconProvider` 在部分环境下返回白/不透明图标。

## 常见问题与排查

1. 仍然显示 Steam 的通用图标（steam.exe）
   - 说明候选项没有解析出 appid，或 `.url`/安装目录/缓存图片均未命中。
   - 检查候选项的 `filePath/arguments` 是否包含 `steam://rungameid/<id>` 或 `-applaunch <id>`。

2. 仍然黑底或模糊
   - 通常表示最终回退到了 librarycache（jpg/png）。
   - 建议在 Steam 中为该游戏生成一次桌面快捷方式（.url），或确保 `libraryfolders.vdf` 与 `appmanifest_<appid>.acf` 可读取。

3. 用户 Steam 安装盘与库盘不同
   - DeskDock 通过 `libraryfolders.vdf` 支持跨盘库路径。
   - 如果 Steam root 未能从注册表获取，会尝试从候选项中出现的 `steam.exe` 路径推断 root。

