#pragma once

#include <QByteArray>
#include <QPixmap>
#include <QString>

namespace Utils
{
    // Decode common raster formats (png/jpg/webp/...) using Windows WIC.
    // This avoids relying on Qt imageformat plugins at runtime.
    QPixmap decodeRasterWithWic(const QByteArray& bytes, int sizePx);

    // Extract a crisp application icon from an executable/dll using Win32 APIs.
    // Returns null pixmap if no icon can be extracted.
    QPixmap extractFileIconPixmap(const QString& absolutePath, int sizePx);

    // Extract an icon for a "shell:AppsFolder\<AUMID>" target (AppsFolder / UWP / Shell link style).
    // `appsFolderTarget` may be either:
    // - "shell:AppsFolder\<AUMID>"
    // - "shell:AppsFolder/<AUMID>" (normalized internally)
    // - "<AUMID>" (treated as AppsFolder parsing name)
    //
    // Returns null pixmap if the item can't be resolved.
    QPixmap extractAppsFolderIconPixmap(const QString& appsFolderTarget, int sizePx);

    // Extract an icon for a general Shell parsing name (e.g. "shell:RecycleBinFolder", "shell:MyComputerFolder",
    // or CLSID parsing like "::{645FF040-5081-101B-9F08-00AA002F954E}").
    QPixmap extractShellParsingNameIconPixmap(const QString& parsingName, int sizePx);
}
