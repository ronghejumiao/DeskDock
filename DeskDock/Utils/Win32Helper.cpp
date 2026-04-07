#include "Utils/Win32Helper.h"
#include <Windows.h>
#include <Shellapi.h>
#include <QFileInfo>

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
        explorerSei.fMask = SEE_MASK_FLAG_NO_UI;
        explorerSei.hwnd = nullptr;
        explorerSei.lpVerb = verb;
        explorerSei.lpFile = L"explorer.exe";
        explorerSei.lpParameters = target.c_str();
        explorerSei.lpDirectory = (workingDirectory && workingDirectory[0] != L'\0') ? workingDirectory : nullptr;
        explorerSei.nShow = showCmd;

        if (ShellExecuteExW(&explorerSei) != FALSE)
            return true;
    }

    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_FLAG_NO_UI;
    sei.hwnd = nullptr;
    sei.lpVerb = verb;
    sei.lpFile = fileOrUrl;
    sei.lpParameters = (parameters && parameters[0] != L'\0') ? parameters : nullptr;
    sei.lpDirectory = (workingDirectory && workingDirectory[0] != L'\0') ? workingDirectory : nullptr;
    sei.nShow = showCmd;

    BOOL ok = ShellExecuteExW(&sei);
    return ok != FALSE;
}

bool Win32Helper::shellOpen(const QString& fileOrUrl,
                            const QString& parameters,
                            const QString& workingDirectory,
                            const QString& verb,
                            int showCmd)
{
    const std::wstring file = fileOrUrl.toStdWString();
    const std::wstring args = parameters.toStdWString();
    const std::wstring cwd = workingDirectory.toStdWString();
    const std::wstring v = verb.toStdWString();

    return shellOpen(file.c_str(),
                     args.empty() ? nullptr : args.c_str(),
                     cwd.empty() ? nullptr : cwd.c_str(),
                     v.empty() ? nullptr : v.c_str(),
                     showCmd);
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
