#include "Utils/UwpAppsEnumerator.h"

#include <QDir>

#include <Windows.h>
#include <ShlObj.h>
#include <ShObjIdl.h>
#include <Shlwapi.h>
#include <propkey.h>
#include <propvarutil.h>
#include <QRegularExpression>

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

    QString getDisplayName(IShellFolder* folder, PCUITEMID_CHILD child)
    {
        if (!folder || !child)
            return QString();

        STRRET str{};
        if (FAILED(folder->GetDisplayNameOf(child, SHGDN_NORMAL, &str)))
            return QString();

        wchar_t buf[512]{};
        if (FAILED(StrRetToBufW(&str, child, buf, 512)))
            return QString();

        return QString::fromWCharArray(buf);
    }

    QString getAumid(IShellItem2* item)
    {
        if (!item)
            return QString();

        IPropertyStore* store = nullptr;
        HRESULT hr = item->GetPropertyStore(GPS_DEFAULT, IID_PPV_ARGS(&store));
        if (FAILED(hr) || !store)
            return QString();

        PROPVARIANT pv{};
        PropVariantInit(&pv);
        hr = store->GetValue(PKEY_AppUserModel_ID, &pv);
        store->Release();

        if (FAILED(hr))
        {
            PropVariantClear(&pv);
            return QString();
        }

        QString result;
        if (pv.vt == VT_LPWSTR && pv.pwszVal)
            result = QString::fromWCharArray(pv.pwszVal);

        PropVariantClear(&pv);
        return result;
    }

    QString getItemNameDisplay(IShellItem2* item)
    {
        if (!item)
            return QString();

        IPropertyStore* store = nullptr;
        HRESULT hr = item->GetPropertyStore(GPS_DEFAULT, IID_PPV_ARGS(&store));
        if (FAILED(hr) || !store)
            return QString();

        PROPVARIANT pv{};
        PropVariantInit(&pv);
        hr = store->GetValue(PKEY_ItemNameDisplay, &pv);
        store->Release();

        if (FAILED(hr))
        {
            PropVariantClear(&pv);
            return QString();
        }

        QString result;
        if (pv.vt == VT_LPWSTR && pv.pwszVal)
            result = QString::fromWCharArray(pv.pwszVal);

        PropVariantClear(&pv);
        return result;
    }

    bool looksLikeBadDisplayName(const QString& name)
    {
        const QString n = name.trimmed();
        if (n.isEmpty())
            return true;
        if (n.size() > 80)
            return true;
        if (n.startsWith(QStringLiteral("@")) || n.startsWith(QStringLiteral("ms-resource:"), Qt::CaseInsensitive))
            return true;
        if (n.contains(QRegularExpression(QStringLiteral("[，。！？]"))))
            return true;
        if (n.startsWith(QStringLiteral("在屏幕上实时显示")))
            return true;
        if (n.startsWith(QStringLiteral("帮助你与电脑交互")))
            return true;
        return false;
    }

    bool isLikelySystemUwp(const QString& aumid)
    {
        const QString id = aumid.trimmed();
        if (id.isEmpty())
            return true;

        static const QVector<QString> blocked = {
            QStringLiteral("Microsoft.AAD.BrokerPlugin"),
            QStringLiteral("Microsoft.AccountsControl"),
            QStringLiteral("Microsoft.BioEnrollment"),
            QStringLiteral("Microsoft.CredDialogHost"),
            QStringLiteral("Microsoft.ECApp"),
            QStringLiteral("Microsoft.LockApp"),
            QStringLiteral("Microsoft.MicrosoftEdgeDevToolsClient"),
            QStringLiteral("Microsoft.MicrosoftEdge"),
            QStringLiteral("Microsoft.Windows.SecHealthUI"),
            QStringLiteral("Microsoft.Windows.StartMenuExperienceHost"),
            QStringLiteral("Microsoft.Windows.Search"),
            QStringLiteral("Microsoft.Windows.ShellExperienceHost"),
            QStringLiteral("MicrosoftWindows.Client.CBS"),
            QStringLiteral("Windows.Internal"),
            QStringLiteral("windows.immersivecontrolpanel"),
        };

        for (const auto& b : blocked)
        {
            if (id.contains(b, Qt::CaseInsensitive))
                return true;
        }
        return false;
    }
}

QVector<Models::LaunchCandidate> Utils::enumerateUwpAppsFolder()
{
    QVector<Models::LaunchCandidate> out;

    ComScope com;
    if (!com.ok())
        return out;

    PIDLIST_ABSOLUTE pidl = nullptr;
    HRESULT hr = SHParseDisplayName(L"shell:AppsFolder", nullptr, &pidl, 0, nullptr);
    if (FAILED(hr) || !pidl)
        return out;

    IShellFolder* desktop = nullptr;
    hr = SHGetDesktopFolder(&desktop);
    if (FAILED(hr) || !desktop)
    {
        CoTaskMemFree(pidl);
        return out;
    }

    IShellFolder* appsFolder = nullptr;
    hr = desktop->BindToObject(pidl, nullptr, IID_PPV_ARGS(&appsFolder));
    CoTaskMemFree(pidl);
    if (FAILED(hr) || !appsFolder)
    {
        desktop->Release();
        return out;
    }

    IEnumIDList* enumerator = nullptr;
    hr = appsFolder->EnumObjects(nullptr, SHCONTF_FOLDERS | SHCONTF_NONFOLDERS, &enumerator);
    if (FAILED(hr) || !enumerator)
    {
        appsFolder->Release();
        desktop->Release();
        return out;
    }

    LPITEMIDLIST child = nullptr;
    ULONG fetched = 0;
    while (enumerator->Next(1, &child, &fetched) == S_OK && child)
    {
        QString name = getDisplayName(appsFolder, child);

        IShellItem2* item2 = nullptr;
        hr = SHCreateItemWithParent(nullptr, appsFolder, child, IID_PPV_ARGS(&item2));
        if (SUCCEEDED(hr) && item2)
        {
            QString aumid = getAumid(item2);
            const QString propName = getItemNameDisplay(item2);
            item2->Release();

            if (!aumid.isEmpty())
            {
                Models::LaunchCandidate c;
                const QString bestName = propName.trimmed().isEmpty() ? name.trimmed() : propName.trimmed();
                c.name = bestName.isEmpty() ? aumid : bestName;
                c.filePath = QStringLiteral("shell:AppsFolder\\") + aumid;
                c.source = Models::LaunchSource::UwpAppsFolder;
                c.sourceId = aumid;
                if (!isLikelySystemUwp(aumid) && !looksLikeBadDisplayName(c.name))
                    out.push_back(std::move(c));
            }
        }

        CoTaskMemFree(child);
        child = nullptr;
        fetched = 0;
    }

    enumerator->Release();
    appsFolder->Release();
    desktop->Release();

    return out;
}
