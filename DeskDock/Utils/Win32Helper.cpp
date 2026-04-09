#include "Utils/Win32Helper.h"
#include <Windows.h>
#include <Shellapi.h>
#include <algorithm>
#include <map>
#include <vector>
#include <QFileInfo>
#include <QDir>
#include <QDirIterator>
#include <QDebug>

namespace
{
    const wchar_t kDeskDockPropWorker[] = L"DeskDock_AttachWorker";
    const wchar_t kDeskDockPropHost[] = L"DeskDock_AttachHost";
    constexpr int kMinBleedRight = 20;
    constexpr int kMaxBleedRight = 160;
    int gLastBleedRight = kMinBleedRight;
    HWND gLastAttachedHwnd = nullptr;
    HWND gLastAttachedWorker = nullptr;
    HWND gLastAttachedHost = nullptr;
    int gEnsureWorkerFailures = 0;

    struct CaseInsensitiveLess
    {
        bool operator()(const std::wstring& a, const std::wstring& b) const
        {
            const size_t na = a.size();
            const size_t nb = b.size();
            const size_t n = (na < nb) ? na : nb;
            for (size_t i = 0; i < n; ++i)
            {
                wchar_t ca = a[i];
                wchar_t cb = b[i];
                if (ca >= L'A' && ca <= L'Z')
                    ca = wchar_t(ca - L'A' + L'a');
                if (cb >= L'A' && cb <= L'Z')
                    cb = wchar_t(cb - L'A' + L'a');
                if (ca < cb)
                    return true;
                if (ca > cb)
                    return false;
            }
            return na < nb;
        }
    };

    bool iequals(const std::wstring& a, const std::wstring& b)
    {
        if (a.size() != b.size())
            return false;
        for (size_t i = 0; i < a.size(); ++i)
        {
            wchar_t ca = a[i];
            wchar_t cb = b[i];
            if (ca >= L'A' && ca <= L'Z')
                ca = wchar_t(ca - L'A' + L'a');
            if (cb >= L'A' && cb <= L'Z')
                cb = wchar_t(cb - L'A' + L'a');
            if (ca != cb)
                return false;
        }
        return true;
    }

    // VSCode debug adapters can inject duplicate environment keys differing only by case (e.g. PATH and Path).
    // Some apps will crash immediately when enumerating environment variables. Build a sanitized env block for
    // CreateProcessW so the launched app gets a de-duplicated environment.
    std::vector<wchar_t> buildSanitizedEnvironmentBlock()
    {
        LPWCH env = GetEnvironmentStringsW();
        if (!env)
            return {};

        std::map<std::wstring, std::wstring, CaseInsensitiveLess> vars;
        std::wstring pathValue;
        bool sawCanonicalPath = false;

        for (LPWCH p = env; p && *p; )
        {
            const wchar_t* entry = p;
            const size_t len = wcslen(entry);
            p += len + 1;
            if (len == 0)
                continue;

            if (entry[0] == L'=')
            {
                // Preserve special drive mappings like "=C:=C:\...".
                vars[std::wstring(entry)] = std::wstring();
                continue;
            }

            const wchar_t* eq = wcschr(entry, L'=');
            if (!eq || eq == entry)
                continue;

            std::wstring key(entry, eq);
            std::wstring val(eq + 1);

            if (iequals(key, L"Path"))
            {
                // Prefer the canonical casing "Path" when present.
                if (key == L"Path")
                {
                    pathValue = std::move(val);
                    sawCanonicalPath = true;
                }
                else if (!sawCanonicalPath)
                {
                    pathValue = std::move(val);
                }
                continue;
            }

            vars[std::move(key)] = std::move(val);
        }

        FreeEnvironmentStringsW(env);

        std::vector<std::wstring> lines;
        lines.reserve(vars.size() + 1);
        for (const auto& kv : vars)
        {
            if (!kv.first.empty() && kv.first[0] == L'=')
            {
                lines.push_back(kv.first);
                continue;
            }
            lines.push_back(kv.first + L"=" + kv.second);
        }
        if (!pathValue.empty())
            lines.push_back(std::wstring(L"Path=") + pathValue);

        std::sort(lines.begin(), lines.end(), [](const std::wstring& a, const std::wstring& b)
        {
            CaseInsensitiveLess less;
            const size_t ea = a.find(L'=');
            const size_t eb = b.find(L'=');
            const std::wstring ka = (ea == std::wstring::npos) ? a : a.substr(0, ea);
            const std::wstring kb = (eb == std::wstring::npos) ? b : b.substr(0, eb);
            if (less(ka, kb))
                return true;
            if (less(kb, ka))
                return false;
            return a < b;
        });

        std::vector<wchar_t> block;
        size_t total = 1;
        for (const auto& line : lines)
            total += line.size() + 1;
        block.reserve(total);
        for (const auto& line : lines)
        {
            block.insert(block.end(), line.begin(), line.end());
            block.push_back(L'\0');
        }
        block.push_back(L'\0');
        return block;
    }

    bool getWindowSize(HWND hwnd, int& width, int& height)
    {
        width = 0;
        height = 0;
        if (!hwnd)
            return false;

        RECT r{};
        if (!GetWindowRect(hwnd, &r))
            return false;

        width = r.right - r.left;
        height = r.bottom - r.top;
        return true;
    }

    bool isReasonableDesktopHostSize(HWND hwnd)
    {
        if (!hwnd)
            return false;

        if (IsWindowVisible(hwnd) == FALSE)
            return false;

        if (IsIconic(hwnd) != FALSE)
            return false;

        int w = 0;
        int h = 0;
        if (!getWindowSize(hwnd, w, h))
            return false;

        if (w <= 0 || h <= 0)
            return false;

        if (w < 800 || h < 600)
            return false;

        return true;
    }

    bool isProbablyWinDOffscreen(HWND hwnd)
    {
        if (!hwnd)
            return false;

        RECT r{};
        if (!GetWindowRect(hwnd, &r))
            return false;

        if (r.left <= -30000 || r.top <= -30000)
            return true;

        return false;
    }

    int computeBleedRightForWidth(int width)
    {
        if (width <= 0)
            return kMinBleedRight;

        int bleed = (width + 99) / 100;
        if (bleed < kMinBleedRight)
            bleed = kMinBleedRight;
        if (bleed > kMaxBleedRight)
            bleed = kMaxBleedRight;
        bleed = (bleed + 3) & ~3;
        return bleed;
    }


    void getVirtualScreenRect(int& x, int& y, int& width, int& height)
    {
        x = GetSystemMetrics(SM_XVIRTUALSCREEN);
        y = GetSystemMetrics(SM_YVIRTUALSCREEN);
        width = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    }

    bool getWorkAreaRectInParent(HWND parent, int& x, int& y, int& width, int& height)
    {
        x = 0;
        y = 0;
        width = 0;
        height = 0;

        if (!parent)
            return false;

        RECT workArea{};
        bool gotWorkArea = SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0) != FALSE;
        if (!gotWorkArea)
            return false;

        POINT pt{ workArea.left, workArea.top };
        if (ScreenToClient(parent, &pt) == FALSE)
            return false;

        x = pt.x;
        y = pt.y;
        width = workArea.right - workArea.left;
        height = workArea.bottom - workArea.top;
        return true;
    }

    bool isWindowClass(HWND hwnd, const wchar_t* expectedClass)
    {
        if (!hwnd || !expectedClass)
            return false;

        wchar_t className[256];
        className[0] = 0;
        if (GetClassNameW(hwnd, className, 256) == 0)
            return false;

        return wcscmp(className, expectedClass) == 0;
    }

    bool isChildAbove(HWND parent, HWND a, HWND b)
    {
        if (!parent || !a || !b)
            return false;

        for (HWND w = GetTopWindow(parent); w; w = GetWindow(w, GW_HWNDNEXT))
        {
            if (w == a)
                return true;
            if (w == b)
                return false;
        }

        return false;
    }

    void placeTopLevelAboveDesktop(HWND hwnd)
    {
        if (!hwnd)
            return;

        HWND shell = GetShellWindow();
        HWND progman = FindWindowW(L"Progman", L"Program Manager");
        HWND desktop = shell ? shell : progman;
        HWND aboveDesktop = desktop ? GetWindow(desktop, GW_HWNDPREV) : nullptr;

        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        style &= ~WS_CHILD;
        style |= WS_POPUP | WS_VISIBLE;
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);

        LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        exStyle |= WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
        exStyle &= ~WS_EX_APPWINDOW;
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exStyle);

        RECT workArea{};
        bool gotWorkArea = SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0) != FALSE;

        int x = gotWorkArea ? workArea.left : GetSystemMetrics(SM_XVIRTUALSCREEN);
        int y = gotWorkArea ? workArea.top : GetSystemMetrics(SM_YVIRTUALSCREEN);
        int width = gotWorkArea ? (workArea.right - workArea.left) : GetSystemMetrics(SM_CXVIRTUALSCREEN);
        int height = gotWorkArea ? (workArea.bottom - workArea.top) : GetSystemMetrics(SM_CYVIRTUALSCREEN);

        HWND insertAfter = aboveDesktop ? aboveDesktop : HWND_TOP;

        SetParent(hwnd, nullptr);
        SetWindowPos(hwnd, insertAfter, x, y, width, height,
                     SWP_SHOWWINDOW | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }

    struct DesktopHostCandidate
    {
        HWND hwnd;
        bool hasShell;
        bool visible;
        int width;
        int height;
    };

    void updateBestCandidate(DesktopHostCandidate& best, HWND hwnd, bool hasShell, bool visible, int width, int height)
    {
        if (!hwnd)
            return;
        if (width <= 0 || height <= 0)
            return;

        if (!best.hwnd)
        {
            best = { hwnd, hasShell, visible, width, height };
            return;
        }

        if (best.visible != visible)
        {
            if (visible)
                best = { hwnd, hasShell, visible, width, height };
            return;
        }

        long long areaNew = (long long)width * (long long)height;
        long long areaBest = (long long)best.width * (long long)best.height;
        if (areaNew > areaBest)
            best = { hwnd, hasShell, visible, width, height };
    }

    LRESULT CALLBACK HostWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        switch (msg)
        {
        case WM_CONTEXTMENU:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
        {
            PAINTSTRUCT ps{};
            BeginPaint(hwnd, &ps);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_WINDOWPOSCHANGING:
        {
            WINDOWPOS* pos = reinterpret_cast<WINDOWPOS*>(lParam);
            if (!pos)
                return 0;

            if ((pos->flags & SWP_HIDEWINDOW) != 0)
            {
                pos->flags &= ~SWP_HIDEWINDOW;
                pos->flags |= SWP_SHOWWINDOW;
            }

            if (pos->x <= -30000 || pos->y <= -30000)
            {
                int x = 0, y = 0, w = 0, h = 0;
                HWND parent = GetParent(hwnd);
                if (getWorkAreaRectInParent(parent, x, y, w, h))
                {
                    pos->x = x;
                    pos->y = y;
                    pos->cx = w;
                    pos->cy = h;
                    pos->flags &= ~(SWP_NOMOVE | SWP_NOSIZE);
                    pos->flags |= SWP_NOACTIVATE | SWP_SHOWWINDOW;
                }
            }
            return 0;
        }
        case WM_SHOWWINDOW:
            if (wParam == FALSE)
            {
                ShowWindow(hwnd, SW_SHOWNA);
                return 0;
            }
            break;
        case WM_SYSCOMMAND:
        {
            UINT cmd = (UINT)(wParam & 0xFFF0);
            if (cmd == SC_MINIMIZE)
                return 0;
            break;
        }
        case WM_DESTROY:
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        }

        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    HWND findDesktopListView()
    {
        HWND shellView = nullptr;

        EnumWindows(
            [](HWND hwnd, LPARAM lParam) -> BOOL
            {
                HWND shell = FindWindowExW(hwnd, nullptr, L"SHELLDLL_DefView", nullptr);
                if (shell)
                {
                    HWND* target = reinterpret_cast<HWND*>(lParam);
                    *target = shell;
                    return FALSE;
                }

                return TRUE;
            },
            reinterpret_cast<LPARAM>(&shellView));

        if (!shellView)
            return nullptr;

        HWND listView = FindWindowExW(shellView, nullptr, L"SysListView32", nullptr);
        if (!listView)
            listView = FindWindowExW(shellView, nullptr, L"SysListView32", L"FolderView");

        return listView;
    }

    void enforceDefViewZOrder(HWND defView, HWND host)
    {
        if (!defView || !host)
            return;

        SetWindowPos(host, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }

    struct DesktopHostContext
    {
        HWND workerHost;
        HWND progmanHost;
    };

    BOOL CALLBACK EnumDesktopHostProc(HWND hwnd, LPARAM lParam)
    {
        auto* ctx = reinterpret_cast<DesktopHostContext*>(lParam);
        if (!ctx)
            return TRUE;

        HWND shellView = FindWindowExW(hwnd, nullptr, L"SHELLDLL_DefView", nullptr);
        if (!shellView)
            return TRUE;

        wchar_t className[256];
        if (GetClassNameW(hwnd, className, 256) == 0)
            return TRUE;

        if (wcscmp(className, L"WorkerW") == 0)
        {
            if (!isReasonableDesktopHostSize(hwnd))
                return TRUE;
            ctx->workerHost = hwnd;

            return FALSE;
        }

        if (wcscmp(className, L"Progman") == 0)
        {
            if (!ctx->progmanHost)
            {
                ctx->progmanHost = hwnd;
            }

            return TRUE;
        }

        return TRUE;
    }

    HWND createHostWindow(HWND parent)
    {
        if (!parent)
            return nullptr;

        HINSTANCE instance = GetModuleHandleW(nullptr);
        if (!instance)
            return nullptr;

        const wchar_t className[] = L"DeskDockHostWindow";

        WNDCLASSW wc{};
        wc.lpfnWndProc = HostWndProc;
        wc.hInstance = instance;
        wc.lpszClassName = className;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);

        ATOM atom = RegisterClassW(&wc);
        if (!atom)
        {
            DWORD err = GetLastError();
            if (err != ERROR_CLASS_ALREADY_EXISTS)
                return nullptr;
        }

        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;

        RECT parentClient{};
        if (GetClientRect(parent, &parentClient))
        {
            width = (parentClient.right - parentClient.left);
            height = (parentClient.bottom - parentClient.top);
        }

        if (width <= 0 || height <= 0)
        {
            RECT parentRect{};
            if (!GetWindowRect(parent, &parentRect))
                return nullptr;

            width = (parentRect.right - parentRect.left);
            height = (parentRect.bottom - parentRect.top);
        }

        HWND host = CreateWindowExW(
            0,
            className,
            L"",
            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
            x,
            y,
            width,
            height,
            parent,
            nullptr,
            instance,
            nullptr);

        if (!host)
        {
            return nullptr;
        }

        LONG_PTR style = GetWindowLongPtrW(host, GWL_STYLE);
        if ((style & WS_CLIPSIBLINGS) != 0)
        {
            style &= ~WS_CLIPSIBLINGS;
            SetWindowLongPtrW(host, GWL_STYLE, style);
        }

        SetWindowPos(host, HWND_TOP, x, y, width, height, SWP_SHOWWINDOW | SWP_NOACTIVATE);

        return host;
    }

    HWND findDesktopWorkerW()
    {
        HWND progman = FindWindowW(L"Progman", L"Program Manager");
        if (progman)
        {
            SendMessageTimeoutW(progman, 0x052C, 0, 0, SMTO_NORMAL, 1000, nullptr);
            SendMessageTimeoutW(progman, 0x052C, 0x0000000D, 0, SMTO_NORMAL, 1000, nullptr);

            HWND defViewInProgman = FindWindowExW(progman, nullptr, L"SHELLDLL_DefView", nullptr);
            HWND workerInProgman = FindWindowExW(progman, nullptr, L"WorkerW", nullptr);
            if (defViewInProgman && workerInProgman)
            {
                ShowWindow(workerInProgman, SW_SHOWNA);
                UpdateWindow(workerInProgman);
                return workerInProgman;
            }
        }

        for (int attempt = 0; attempt < 10; attempt++)
        {
            struct BehindIconsContext
            {
                HWND shellHost;
                HWND behindWorker;
            };

            BehindIconsContext behind{};
            behind.shellHost = nullptr;
            behind.behindWorker = nullptr;

            EnumWindows(
                [](HWND hwnd, LPARAM lParam) -> BOOL
                {
                    auto* ctx = reinterpret_cast<BehindIconsContext*>(lParam);
                    if (!ctx)
                        return TRUE;

                    HWND shellView = FindWindowExW(hwnd, nullptr, L"SHELLDLL_DefView", nullptr);
                    if (!shellView)
                        return TRUE;

                    wchar_t className[256];
                    className[0] = 0;
                    GetClassNameW(hwnd, className, 256);

                    ctx->shellHost = hwnd;

                    HWND workerBehind = FindWindowExW(nullptr, hwnd, L"WorkerW", nullptr);
                    if (workerBehind)
                    {
                        ShowWindow(workerBehind, SW_SHOWNA);
                        UpdateWindow(workerBehind);
                        ctx->behindWorker = workerBehind;
                    }

                    int hostW = 0, hostH = 0;
                    getWindowSize(hwnd, hostW, hostH);
                    int behindW = 0, behindH = 0;
                    getWindowSize(workerBehind, behindW, behindH);

                    return ctx->behindWorker ? FALSE : TRUE;
                },
                reinterpret_cast<LPARAM>(&behind));

            if (behind.behindWorker && isReasonableDesktopHostSize(behind.behindWorker))
            {
                return behind.behindWorker;
            }

            struct CollectContext
            {
                DesktopHostCandidate bestWorkerWithoutShell;
                DesktopHostCandidate bestWorkerWithShell;
                DesktopHostCandidate bestProgman;
            };

            CollectContext collect{};
            collect.bestWorkerWithoutShell = { nullptr, false, false, 0, 0 };
            collect.bestWorkerWithShell = { nullptr, false, false, 0, 0 };
            collect.bestProgman = { nullptr, false, false, 0, 0 };

            EnumWindows(
                [](HWND w, LPARAM lParam) -> BOOL
                {
                    auto* collect = reinterpret_cast<CollectContext*>(lParam);
                    if (!collect)
                        return TRUE;

                    wchar_t className[256];
                    className[0] = 0;
                    if (GetClassNameW(w, className, 256) == 0)
                        return TRUE;

                    bool isProgman = wcscmp(className, L"Progman") == 0;
                    bool isWorkerW = wcscmp(className, L"WorkerW") == 0;
                    if (!isProgman && !isWorkerW)
                        return TRUE;

                    RECT r{};
                    if (!GetWindowRect(w, &r))
                        return TRUE;

                    int width = r.right - r.left;
                    int height = r.bottom - r.top;

                    bool hasShell = FindWindowExW(w, nullptr, L"SHELLDLL_DefView", nullptr) != nullptr;
                    bool visible = IsWindowVisible(w) != FALSE;

                    if (isWorkerW)
                    {
                        if (!hasShell)
                            updateBestCandidate(collect->bestWorkerWithoutShell, w, hasShell, visible, width, height);
                        else
                            updateBestCandidate(collect->bestWorkerWithShell, w, hasShell, visible, width, height);
                    }
                    else if (isProgman)
                    {
                        updateBestCandidate(collect->bestProgman, w, hasShell, visible, width, height);
                    }

                    return TRUE;
                },
                reinterpret_cast<LPARAM>(&collect));

            if (collect.bestWorkerWithoutShell.hwnd && isReasonableDesktopHostSize(collect.bestWorkerWithoutShell.hwnd))
            {
                return collect.bestWorkerWithoutShell.hwnd;
            }

            if (collect.bestWorkerWithShell.hwnd && isReasonableDesktopHostSize(collect.bestWorkerWithShell.hwnd))
            {
                return collect.bestWorkerWithShell.hwnd;
            }

            if (behind.shellHost && isReasonableDesktopHostSize(behind.shellHost))
            {
                continue;
            }

            if (collect.bestProgman.hwnd && isReasonableDesktopHostSize(collect.bestProgman.hwnd))
            {
                return collect.bestProgman.hwnd;
            }

            Sleep(50);
        }

        DesktopHostContext ctx{};
        ctx.workerHost = nullptr;
        ctx.progmanHost = nullptr;

        EnumWindows(EnumDesktopHostProc, reinterpret_cast<LPARAM>(&ctx));

        if (ctx.workerHost)
            return ctx.workerHost;

        if (ctx.progmanHost)
            return ctx.progmanHost;
        return nullptr;
    }
}

bool Win32Helper::shellOpen(const wchar_t* fileOrUrl,
                            const wchar_t* parameters,
                            const wchar_t* workingDirectory,
                            const wchar_t* verb,
                            int showCmd)
{
    if (!fileOrUrl || fileOrUrl[0] == L'\0')
        return false;

    const std::wstring target(fileOrUrl);
    if (target.rfind(L"shell:AppsFolder\\", 0) == 0)
    {
        SHELLEXECUTEINFOW explorerSei{};
        explorerSei.cbSize = sizeof(explorerSei);
        explorerSei.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOCLOSEPROCESS;
        explorerSei.hwnd = nullptr;
        explorerSei.lpVerb = verb;
        explorerSei.lpFile = L"explorer.exe";
        explorerSei.lpParameters = target.c_str();
        explorerSei.lpDirectory = (workingDirectory && workingDirectory[0] != L'\0') ? workingDirectory : nullptr;
        explorerSei.nShow = showCmd;

        if (ShellExecuteExW(&explorerSei) != FALSE)
        {
            if (explorerSei.hProcess)
                CloseHandle(explorerSei.hProcess);
            return true;
        }
    }

    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOCLOSEPROCESS;
    sei.hwnd = nullptr;
    sei.lpVerb = verb;
    sei.lpFile = fileOrUrl;
    sei.lpParameters = (parameters && parameters[0] != L'\0') ? parameters : nullptr;
    sei.lpDirectory = (workingDirectory && workingDirectory[0] != L'\0') ? workingDirectory : nullptr;
    sei.nShow = showCmd;

    BOOL ok = ShellExecuteExW(&sei);
    if (ok == FALSE)
        return false;

    // Some edge cases can report success but immediately exit; treat that as a launch failure so higher
    // layers can fall back to alternate strategies.
    if (sei.hProcess)
    {
        DWORD exitCode = STILL_ACTIVE;
        Sleep(200);
        if (GetExitCodeProcess(sei.hProcess, &exitCode) != FALSE && exitCode != STILL_ACTIVE)
        {
            CloseHandle(sei.hProcess);
            return false;
        }
        CloseHandle(sei.hProcess);
    }
    return true;
}

bool Win32Helper::shellOpen(const QString& fileOrUrl,
                            const QString& parameters,
                            const QString& workingDirectory,
                            const QString& verb,
                            int showCmd)
{
    auto stripOuterQuotes = [](QString s) -> QString
    {
        s = s.trimmed();
        if (s.size() >= 2 && s.startsWith('"') && s.endsWith('"'))
            s = s.mid(1, s.size() - 2).trimmed();
        return s;
    };

    auto expandEnvVars = [](const std::wstring& in) -> std::wstring
    {
        if (in.empty())
            return in;
        DWORD needed = ExpandEnvironmentStringsW(in.c_str(), nullptr, 0);
        if (needed == 0)
            return in;
        std::wstring out;
        out.resize(size_t(needed));
        DWORD written = ExpandEnvironmentStringsW(in.c_str(), out.data(), needed);
        if (written == 0)
            return in;
        if (!out.empty() && out.back() == L'\0')
            out.pop_back();
        return out;
    };

    const std::vector<wchar_t> sanitizedEnv = buildSanitizedEnvironmentBlock();
    LPVOID envBlock = sanitizedEnv.empty() ? nullptr : (LPVOID)sanitizedEnv.data();

    auto createProcessFallback = [envBlock](const std::wstring& exe,
                                           const std::wstring& args,
                                           const std::wstring& cwd,
                                           int show,
                                           DWORD* outErr = nullptr,
                                           DWORD* outPid = nullptr) -> bool
    {
        if (exe.empty())
            return false;

        std::wstring cmdLine = L"\"" + exe + L"\"";
        if (!args.empty())
        {
            cmdLine += L" ";
            cmdLine += args;
        }

        STARTUPINFOW si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = static_cast<WORD>(show);

        PROCESS_INFORMATION pi{};
        // CreateProcessW requires a mutable, null-terminated command line buffer.
        // Avoid relying on std::wstring::data() being null-terminated (depends on language mode / STL).
        std::vector<wchar_t> cmdBuf;
        cmdBuf.reserve(cmdLine.size() + 1);
        cmdBuf.insert(cmdBuf.end(), cmdLine.begin(), cmdLine.end());
        cmdBuf.push_back(L'\0');
        DWORD flags = CREATE_UNICODE_ENVIRONMENT;
        // If the parent is running inside a Job object with restrictive limits, child GUI apps can fail to launch
        // or be immediately terminated. Best-effort: try to break away; if not permitted, fall back.
        flags |= CREATE_BREAKAWAY_FROM_JOB;

        BOOL ok = CreateProcessW(
            exe.c_str(),
            cmdBuf.empty() ? nullptr : cmdBuf.data(),
            nullptr,
            nullptr,
            FALSE,
            flags,
            envBlock,
            (cwd.empty() ? nullptr : cwd.c_str()),
            &si,
            &pi);

        if (ok == FALSE && GetLastError() == ERROR_ACCESS_DENIED)
        {
            flags &= ~CREATE_BREAKAWAY_FROM_JOB;
            ok = CreateProcessW(
                exe.c_str(),
                cmdBuf.empty() ? nullptr : cmdBuf.data(),
                nullptr,
                nullptr,
                FALSE,
                flags,
                envBlock,
                (cwd.empty() ? nullptr : cwd.c_str()),
                &si,
                &pi);
        }

        if (ok == FALSE)
        {
            if (outErr)
                *outErr = GetLastError();
            return false;
        }

        if (outPid)
            *outPid = pi.dwProcessId;

        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return true;
    };

    QString cleaned = fileOrUrl.trimmed();
    const bool isShellLike = cleaned.startsWith(QStringLiteral("shell:"), Qt::CaseInsensitive) ||
                             cleaned.startsWith(QStringLiteral("::{"), Qt::CaseInsensitive);
    if (!isShellLike)
        cleaned = stripOuterQuotes(cleaned);

    auto looksLikeLocalPath = [](const QString& s) -> bool
    {
        const QString t = s.trimmed();
        if (t.startsWith(QStringLiteral("\\\\")))
            return true;
        if (t.size() >= 3 && t[1] == QLatin1Char(':') && (t[2] == QLatin1Char('\\') || t[2] == QLatin1Char('/')))
            return true;
        return false;
    };

    struct SquirrelResolution
    {
        QString realExePath;
        QString baseDir;
        QString updateExePath;
        QString exeName;
    };

    auto resolveSquirrel = [](const QString& originalExePath, const QString& workingDir) -> SquirrelResolution
    {
        SquirrelResolution out;
        QFileInfo orig(originalExePath);
        if (!orig.exists() || !orig.isFile())
            return out;

        out.exeName = orig.fileName();

        // Case 1: caller already has a working directory like "...\\app-3.5.7". Prefer "<cwd>\\<exeName>" if present.
        const QString wd = workingDir.trimmed();
        if (!wd.isEmpty())
        {
            QDir wdDir(wd);
            const QString candidate = QDir::toNativeSeparators(wdDir.absoluteFilePath(out.exeName));
            QFileInfo cfi(candidate);
            if (cfi.exists() && cfi.isFile())
                out.realExePath = cfi.absoluteFilePath();
        }

        // Case 2: scan siblings for "app-*" folders containing the exe; pick the most recently modified.
        QDir baseDir(orig.absolutePath());
        out.baseDir = baseDir.absolutePath();
        const QString updateCandidate = QDir::toNativeSeparators(baseDir.absoluteFilePath(QStringLiteral("Update.exe")));
        if (QFileInfo(updateCandidate).exists())
            out.updateExePath = QFileInfo(updateCandidate).absoluteFilePath();

        if (!out.realExePath.isEmpty())
            return out;

        const QStringList apps = baseDir.entryList(QStringList() << QStringLiteral("app-*"),
                                                   QDir::Dirs | QDir::NoDotAndDotDot,
                                                   QDir::Time);
        for (const auto& sub : apps)
        {
            const QString candidate = QDir::toNativeSeparators(baseDir.absoluteFilePath(sub + QLatin1Char('\\') + out.exeName));
            QFileInfo cfi(candidate);
            if (cfi.exists() && cfi.isFile())
            {
                out.realExePath = cfi.absoluteFilePath();
                return out;
            }
        }

        return out;
    };

    if (!isShellLike && looksLikeLocalPath(cleaned))
        cleaned = QDir::toNativeSeparators(cleaned);

    std::wstring file = expandEnvVars(cleaned.toStdWString());
    std::wstring args = parameters.trimmed().toStdWString();

    QString cwdQ = workingDirectory.trimmed();
    if (!cwdQ.isEmpty())
        cwdQ = stripOuterQuotes(cwdQ);
    if (!cwdQ.isEmpty() && looksLikeLocalPath(cwdQ))
        cwdQ = QDir::toNativeSeparators(cwdQ);

    // If caller didn't specify cwd and target is a local file, default to its directory.
    if (cwdQ.isEmpty() && !cleaned.isEmpty() && !isShellLike)
    {
        QFileInfo fi(cleaned);
        if (fi.exists() && fi.isFile())
            cwdQ = fi.absolutePath();
    }

    std::wstring cwd = expandEnvVars(cwdQ.toStdWString());
    const std::wstring v = verb.trimmed().toStdWString();

    // Prefer direct process creation for local executables. This matches Explorer behavior more closely
    // and avoids edge cases where ShellExecuteEx returns success but nothing is launched.
    if (!isShellLike && !cleaned.isEmpty())
    {
        QFileInfo fi(cleaned);
        const QString ext = fi.suffix().toLower();
        if (fi.exists() && fi.isFile() && (ext == QStringLiteral("exe") || ext == QStringLiteral("com")))
        {
            const QString stubExePathQ = fi.absoluteFilePath();
            QString exePathQ = stubExePathQ;
            const SquirrelResolution sq = resolveSquirrel(stubExePathQ, cwdQ);
            if (!sq.realExePath.isEmpty() && sq.realExePath != exePathQ)
            {
                exePathQ = sq.realExePath;
            }

            // If this looks like a Squirrel install, prefer launching via Update.exe, which is how its shortcuts work.
            // This avoids cases where directly running app-<ver>\\*.exe immediately exits.
            if (!sq.updateExePath.isEmpty() && !sq.exeName.isEmpty())
            {
                const QString updateQ = sq.updateExePath;
                std::wstring updateExe = expandEnvVars(updateQ.toStdWString());

                // Squirrel supports both quoted and unquoted exeName; prefer unquoted to reduce parsing edge cases.
                std::wstring updateArgs = L"--processStart " + sq.exeName.toStdWString();
                if (!args.empty())
                {
                    // Squirrel expects the raw argument string as a single value.
                    updateArgs += L" --process-start-args \"" + args + L"\"";
                }

                const std::wstring baseCwd = expandEnvVars(QDir::toNativeSeparators(sq.baseDir).toStdWString());
                DWORD err = 0;
                DWORD updatePid = 0;
                if (createProcessFallback(updateExe, updateArgs, baseCwd, showCmd, &err, &updatePid))
                    return true;
            }

            const std::wstring exe = expandEnvVars(exePathQ.toStdWString());
            const std::wstring cwd2 = expandEnvVars(QFileInfo(exePathQ).absolutePath().toStdWString());
            DWORD err = 0;
            const std::wstring primaryCwd = cwd.empty() ? cwd2 : cwd;
            if (createProcessFallback(exe, args, primaryCwd, showCmd, &err, nullptr))
                return true;

            // Retry with the executable directory as cwd (Explorer's default), even if a different cwd was provided.
            if (primaryCwd != cwd2)
            {
                err = 0;
                if (createProcessFallback(exe, args, cwd2, showCmd, &err, nullptr))
                    return true;
            }
        }
    }

    // ShellExecuteEx path for non-exe targets (URLs, folders, shell: parsing names, etc.)
    const bool shellOk = shellOpen(file.c_str(),
                                   args.empty() ? nullptr : args.c_str(),
                                   cwd.empty() ? nullptr : cwd.c_str(),
                                   v.empty() ? nullptr : v.c_str(),
                                   showCmd);
    if (shellOk)
        return true;

    // Diagnostic fallback: use ShellExecuteW to get a meaningful error code (<= 32).
    if (!isShellLike)
    {
        HINSTANCE h = ShellExecuteW(nullptr,
                                    v.empty() ? nullptr : v.c_str(),
                                    file.c_str(),
                                    args.empty() ? nullptr : args.c_str(),
                                    cwd.empty() ? nullptr : cwd.c_str(),
                                    showCmd);
        const intptr_t code = reinterpret_cast<intptr_t>(h);
        if (code > 32)
            return true;
    }

    return false;
}

namespace Win32Helper
{
    bool hideDesktopIcons()
    {
        HWND listView = findDesktopListView();
        if (!listView)
            return false;

        ShowWindow(listView, SW_HIDE);
        return true;
    }

    bool showDesktopIcons()
    {
        HWND listView = findDesktopListView();
        if (!listView)
            return false;

        ShowWindow(listView, SW_SHOW);
        return true;
    }

    int recommendedRightBleed(int desktopWidth)
    {
        return computeBleedRightForWidth(desktopWidth);
    }

    int lastRightBleed()
    {
        return gLastBleedRight;
    }

    void attachWindowToDesktopHost(unsigned long long windowId)
    {
        HWND hwnd = reinterpret_cast<HWND>(static_cast<ULONG_PTR>(windowId));
        if (!hwnd)
            return;

        HWND existingWorker = reinterpret_cast<HWND>(GetPropW(hwnd, kDeskDockPropWorker));
        HWND existingHost = reinterpret_cast<HWND>(GetPropW(hwnd, kDeskDockPropHost));
        if (existingWorker && IsWindow(existingWorker) && existingHost && IsWindow(existingHost))
        {
            LONG_PTR exStyleBefore = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
            LONG_PTR exStyle = exStyleBefore;
            exStyle &= ~(WS_EX_LAYERED | WS_EX_TRANSPARENT);
            exStyle &= ~(WS_EX_APPWINDOW);
            exStyle &= ~(WS_EX_NOREDIRECTIONBITMAP);
            exStyle |= WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
            if (exStyle != exStyleBefore)
                SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exStyle);

            HWND currentParent = GetParent(hwnd);
            if (currentParent != existingHost)
            {
                SetParent(hwnd, existingHost);
            }

            HWND hostParent = GetParent(existingHost);
            if (hostParent)
            {
                RECT pr{};
                if (GetClientRect(hostParent, &pr))
                {
                    int pw = (pr.right - pr.left);
                    int ph = (pr.bottom - pr.top);
                    if (pw > 0 && ph > 0)
                    {
                        gLastBleedRight = computeBleedRightForWidth(pw);
                        SetWindowPos(existingHost, HWND_TOP, 0, 0, pw, ph, SWP_SHOWWINDOW | SWP_NOACTIVATE);
                    }
                }
            }

            RECT workerClient{};
            GetClientRect(existingHost, &workerClient);
            int hostW = (workerClient.right - workerClient.left);
            int hostH = (workerClient.bottom - workerClient.top);
            gLastBleedRight = computeBleedRightForWidth(hostW);
            int width = hostW + gLastBleedRight;
            int height = hostH;
            SetWindowPos(hwnd, HWND_TOP, 0, 0, width, height,
                         SWP_SHOWWINDOW | SWP_NOACTIVATE | SWP_FRAMECHANGED);
            ShowWindow(hwnd, SW_SHOWNA);
            UpdateWindow(hwnd);
            return;
        }

        HWND worker = findDesktopWorkerW();
        if (!worker)
            return;

        HWND progman = FindWindowW(L"Progman", L"Program Manager");
        HWND defView = progman ? FindWindowExW(progman, nullptr, L"SHELLDLL_DefView", nullptr) : nullptr;

        HWND hostParent = (progman && defView) ? defView : worker;
        if (progman && defView && GetParent(worker) == progman && isWindowClass(worker, L"WorkerW"))
        {
            SetWindowPos(worker, HWND_TOP, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            SetWindowPos(defView, worker, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);

            if (!isChildAbove(progman, worker, defView))
                SetWindowPos(defView, HWND_TOP, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);

            SetWindowRgn(defView, nullptr, TRUE);
        }

        HWND host = createHostWindow(hostParent);
        HWND attachParent = host ? host : hostParent;

        if (progman && defView && hostParent == defView && host)
            enforceDefViewZOrder(defView, host);

        SetPropW(hwnd, kDeskDockPropWorker, hostParent);
        if (host)
            SetPropW(hwnd, kDeskDockPropHost, host);

        gLastAttachedHwnd = hwnd;
        gLastAttachedWorker = hostParent;
        gLastAttachedHost = host;

        LONG_PTR styleBefore = GetWindowLongPtrW(hwnd, GWL_STYLE);
        LONG_PTR exStyleBefore = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);

        LONG_PTR style = styleBefore;
        style |= WS_CHILD;
        style &= ~(WS_POPUP | WS_CAPTION | WS_THICKFRAME | WS_MINIMIZE | WS_MAXIMIZE | WS_SYSMENU);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);

        LONG_PTR exStyle = exStyleBefore;
        exStyle &= ~(WS_EX_APPWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT);
        exStyle &= ~(WS_EX_NOREDIRECTIONBITMAP);
        exStyle |= WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exStyle);

        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);

        ShowWindow(hostParent, SW_SHOWNA);
        if (host)
            ShowWindow(host, SW_SHOWNA);

        SetParent(hwnd, attachParent);

        RECT workerClient{};
        GetClientRect(attachParent, &workerClient);
        int baseW = (workerClient.right - workerClient.left);
        int baseH = (workerClient.bottom - workerClient.top);

        if (baseW < 50 || baseH < 50)
        {
            int ww = 0;
            int wh = 0;
            if (getWindowSize(hostParent, ww, wh))
            {
                if (ww > baseW)
                    baseW = ww;
                if (wh > baseH)
                    baseH = wh;
            }
        }

        if (baseW < 50 || baseH < 50)
        {
            int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
            int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
            if (vw > 0 && vh > 0)
            {
                baseW = vw;
                baseH = vh;
            }
        }

        gLastBleedRight = computeBleedRightForWidth(baseW);
        int width = baseW + gLastBleedRight;
        int height = baseH;
        SetWindowPos(hwnd, HWND_TOP, 0, 0, width, height,
                     SWP_SHOWWINDOW | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        ShowWindow(hwnd, SW_SHOWNA);
        SetWindowRgn(hwnd, nullptr, TRUE);
        InvalidateRect(hwnd, nullptr, TRUE);
        UpdateWindow(hwnd);
    }

    void ensureAttachedWindowVisible(unsigned long long windowId)
    {
        static ULONGLONG sLastReattachTick = 0;

        HWND hwnd = reinterpret_cast<HWND>(static_cast<ULONG_PTR>(windowId));
        if (!hwnd)
            return;

        if (gLastAttachedHwnd && gLastAttachedHwnd != hwnd && IsWindow(gLastAttachedHwnd))
        {
            SetPropW(hwnd, kDeskDockPropWorker, reinterpret_cast<HANDLE>(gLastAttachedWorker));
            if (gLastAttachedHost)
                SetPropW(hwnd, kDeskDockPropHost, reinterpret_cast<HANDLE>(gLastAttachedHost));
            gLastAttachedHwnd = hwnd;
        }

        HWND worker = reinterpret_cast<HWND>(GetPropW(hwnd, kDeskDockPropWorker));
        HWND host = reinterpret_cast<HWND>(GetPropW(hwnd, kDeskDockPropHost));

        LONG_PTR exStyleBefore = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        if ((exStyleBefore & (WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOREDIRECTIONBITMAP)) != 0)
        {
            LONG_PTR exStyle = exStyleBefore;
            exStyle &= ~(WS_EX_LAYERED | WS_EX_TRANSPARENT);
            exStyle &= ~(WS_EX_APPWINDOW);
            exStyle &= ~(WS_EX_NOREDIRECTIONBITMAP);
            exStyle |= WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
            SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exStyle);
            SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }

        ULONGLONG now = GetTickCount64();
        if ((!worker || !IsWindow(worker)) && gLastAttachedWorker && IsWindow(gLastAttachedWorker))
        {
            worker = gLastAttachedWorker;
            SetPropW(hwnd, kDeskDockPropWorker, worker);
        }

        if ((!host || !IsWindow(host)) && gLastAttachedHost && IsWindow(gLastAttachedHost))
        {
            host = gLastAttachedHost;
            SetPropW(hwnd, kDeskDockPropHost, host);
        }

        if (now - sLastReattachTick >= 2000)
        {
            HWND parent = GetParent(hwnd);
            bool hostBroken = (host && IsWindow(host) == FALSE);
            bool workerBroken = (worker && IsWindow(worker) == FALSE);
            bool parentUnexpected = false;
            if (parent)
                parentUnexpected = (host && parent != host) && (worker && parent != worker);

            if (hostBroken || workerBroken || parentUnexpected)
            {
                sLastReattachTick = now;
                attachWindowToDesktopHost(windowId);
                return;
            }
        }

        if ((!worker || !IsWindow(worker)) && (!host || !IsWindow(host)))
        {
            HWND refreshed = findDesktopWorkerW();
            if (refreshed && IsWindow(refreshed))
            {
                worker = refreshed;
                gLastAttachedWorker = worker;
                SetPropW(hwnd, kDeskDockPropWorker, worker);
            }
        }

        bool changed = false;
        bool workerHealthy = false;

        if (worker)
        {
            if (isWindowClass(worker, L"SHELLDLL_DefView") && host && IsWindow(host))
                enforceDefViewZOrder(worker, host);

            HWND progman = FindWindowW(L"Progman", L"Program Manager");
            if (progman && GetParent(worker) == progman && isWindowClass(worker, L"WorkerW"))
            {
                HWND defView = FindWindowExW(progman, nullptr, L"SHELLDLL_DefView", nullptr);
                SetWindowPos(worker, HWND_TOP, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
                if (defView)
                    SetWindowPos(defView, worker, 0, 0, 0, 0,
                                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            }

            if (IsWindowVisible(worker) == FALSE)
            {
                ShowWindow(worker, SW_SHOWNA);
                changed = true;
            }
            if (IsIconic(worker) != FALSE)
            {
                ShowWindow(worker, SW_RESTORE);
                ShowWindow(worker, SW_SHOWNA);
                changed = true;
            }

            if (isProbablyWinDOffscreen(worker))
            {
                int x = 0, y = 0, w = 0, h = 0;
                getVirtualScreenRect(x, y, w, h);
                SetWindowPos(worker, HWND_BOTTOM, x, y, w, h, SWP_SHOWWINDOW | SWP_NOACTIVATE);
                ShowWindow(worker, SW_SHOWNA);
                changed = true;
            }

            if (!host || GetParent(host) == worker)
            {
                SetWindowPos(worker, HWND_TOP, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            }

            workerHealthy = (IsWindowVisible(worker) != FALSE) && (IsIconic(worker) == FALSE) && !isProbablyWinDOffscreen(worker);
        }

        if (host)
        {
            if (IsWindowVisible(host) == FALSE)
            {
                ShowWindow(host, SW_SHOWNA);
                changed = true;
            }

            HWND hostParent = GetParent(host);
            if (hostParent)
            {
                RECT pr{};
                RECT hr{};
                if (GetClientRect(hostParent, &pr) && GetClientRect(host, &hr))
                {
                    int pw = (pr.right - pr.left);
                    int ph = (pr.bottom - pr.top);
                    int hw = hr.right - hr.left;
                    int hh = hr.bottom - hr.top;
                    if (pw > 0 && ph > 0 && (hw != pw || hh != ph))
                    {
                        gLastBleedRight = computeBleedRightForWidth(pw);
                        SetWindowPos(host, HWND_TOP, 0, 0, pw, ph, SWP_SHOWWINDOW | SWP_NOACTIVATE);
                        changed = true;
                    }
                }
            }

            if (isProbablyWinDOffscreen(host))
            {
                int x = 0, y = 0, w = 0, h = 0;
                HWND parent = GetParent(host);
                if (getWorkAreaRectInParent(parent, x, y, w, h))
                {
                    SetWindowPos(host, HWND_TOP, x, y, w, h, SWP_SHOWWINDOW | SWP_NOACTIVATE);
                    changed = true;
                }
            }
            else
            {
                SetWindowPos(host, HWND_TOP, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            }
        }

        HWND sizeParent = host ? host : worker;
        if (sizeParent)
        {
            RECT pr{};
            if (GetClientRect(sizeParent, &pr))
            {
                int pw = pr.right - pr.left;
                int ph = pr.bottom - pr.top;
                int bleedRight = computeBleedRightForWidth(pw);
                gLastBleedRight = bleedRight;
                int desiredW = pw + bleedRight;
                int desiredH = ph;

                RECT wr{};
                if (GetWindowRect(hwnd, &wr))
                {
                    int ww = wr.right - wr.left;
                    int wh = wr.bottom - wr.top;

                    if (desiredW > 0 && desiredH > 0 && (ww != desiredW || wh != desiredH))
                    {
                        SetWindowPos(hwnd, HWND_TOP, 0, 0, desiredW, desiredH,
                                     SWP_SHOWWINDOW | SWP_NOACTIVATE | SWP_FRAMECHANGED);
                        SetWindowRgn(hwnd, nullptr, TRUE);
                        InvalidateRect(hwnd, nullptr, TRUE);
                        UpdateWindow(hwnd);
                        changed = true;
                    }
                }
            }
        }

        if (IsWindowVisible(hwnd) == FALSE)
        {
            ShowWindow(hwnd, SW_SHOWNA);
            changed = true;
        }

        if (IsIconic(hwnd) != FALSE)
        {
            ShowWindow(hwnd, SW_RESTORE);
            ShowWindow(hwnd, SW_SHOWNA);
            changed = true;
        }

        if (changed)
        {
            if (host && IsWindow(host))
                RedrawWindow(host, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
            else
                RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
        }

        if (worker && !workerHealthy)
            gEnsureWorkerFailures++;
        else
            gEnsureWorkerFailures = 0;

        if (gEnsureWorkerFailures >= 4)
        {
            placeTopLevelAboveDesktop(hwnd);
            RemovePropW(hwnd, kDeskDockPropWorker);
            RemovePropW(hwnd, kDeskDockPropHost);
            gLastAttachedWorker = nullptr;
            gLastAttachedHost = nullptr;
            gEnsureWorkerFailures = 0;
        }
    }

}
