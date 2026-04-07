#include "Utils/ShellLinkResolver.h"

#include <QDir>

#include <Windows.h>
#include <ShObjIdl.h>
#include <ShlObj.h>

namespace
{
    class ComScope
    {
    public:
        ComScope()
        {
            hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        }

        ~ComScope()
        {
            if (hr == S_OK || hr == S_FALSE)
                CoUninitialize();
        }

        bool ok() const
        {
            return hr == S_OK || hr == S_FALSE;
        }

    private:
        HRESULT hr = E_FAIL;
    };

    QString normalizePathForShell(const QString& path)
    {
        QString p = QDir::toNativeSeparators(path);
        return p;
    }
}

std::optional<Utils::ShellLinkTarget> Utils::resolveShellLink(const QString& lnkPath)
{
    if (lnkPath.isEmpty())
        return std::nullopt;

    ComScope com;
    if (!com.ok())
        return std::nullopt;

    const QString nativePath = normalizePathForShell(lnkPath);
    const std::wstring wPath = nativePath.toStdWString();

    IShellLinkW* link = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link));
    if (FAILED(hr) || !link)
        return std::nullopt;

    IPersistFile* persist = nullptr;
    hr = link->QueryInterface(IID_PPV_ARGS(&persist));
    if (FAILED(hr) || !persist)
    {
        link->Release();
        return std::nullopt;
    }

    hr = persist->Load(wPath.c_str(), STGM_READ);
    if (FAILED(hr))
    {
        persist->Release();
        link->Release();
        return std::nullopt;
    }

    Utils::ShellLinkTarget out;

    wchar_t target[MAX_PATH]{};
    WIN32_FIND_DATAW wfd{};
    hr = link->GetPath(target, MAX_PATH, &wfd, SLGP_RAWPATH);
    if (SUCCEEDED(hr) && target[0] != 0)
        out.targetPath = QString::fromWCharArray(target);

    wchar_t args[2048]{};
    hr = link->GetArguments(args, 2048);
    if (SUCCEEDED(hr) && args[0] != 0)
        out.arguments = QString::fromWCharArray(args);

    wchar_t cwd[MAX_PATH]{};
    hr = link->GetWorkingDirectory(cwd, MAX_PATH);
    if (SUCCEEDED(hr) && cwd[0] != 0)
        out.workingDirectory = QString::fromWCharArray(cwd);

    wchar_t icon[MAX_PATH]{};
    int iconIndex = 0;
    hr = link->GetIconLocation(icon, MAX_PATH, &iconIndex);
    if (SUCCEEDED(hr) && icon[0] != 0)
    {
        out.iconPath = QString::fromWCharArray(icon);
        out.iconIndex = iconIndex;
    }

    wchar_t desc[2048]{};
    hr = link->GetDescription(desc, 2048);
    if (SUCCEEDED(hr) && desc[0] != 0)
        out.description = QString::fromWCharArray(desc);

    persist->Release();
    link->Release();

    if (out.targetPath.isEmpty())
        return std::nullopt;

    return out;
}

