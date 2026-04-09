#include "Utils/IconDecodeHelper.h"

#include <Windows.h>
#include <ShlObj.h>
#include <ShObjIdl.h>
#include <wincodec.h>

#include <QImage>
#include <QImageReader>
#include <QDir>
#include <QFileInfo>
#include <QPainter>

#pragma comment(lib, "Ole32.lib")
#pragma comment(lib, "Shell32.lib")

namespace
{
    struct ScopedComInit
    {
        HRESULT hr = E_FAIL;
        bool shouldUninit = false;
        ScopedComInit()
        {
            // Prefer STA for shell APIs. If COM is already initialized in a different mode,
            // CoInitializeEx returns RPC_E_CHANGED_MODE, which is fine (we just must not uninitialize).
            hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            if (hr == RPC_E_CHANGED_MODE)
                hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            shouldUninit = SUCCEEDED(hr);
        }
        ~ScopedComInit()
        {
            if (shouldUninit)
                CoUninitialize();
        }
    };

    QImage qimageFromHicon(HICON hIcon)
    {
        if (!hIcon)
            return {};

        ICONINFO info{};
        if (!GetIconInfo(hIcon, &info))
            return {};

        BITMAP bm{};
        HBITMAP color = info.hbmColor;
        HBITMAP mask = info.hbmMask;

        const bool hasColor = (color != nullptr);
        const HBITMAP src = hasColor ? color : mask;
        if (!src)
        {
            if (info.hbmColor)
                DeleteObject(info.hbmColor);
            if (info.hbmMask)
                DeleteObject(info.hbmMask);
            return {};
        }

        if (GetObject(src, sizeof(bm), &bm) == 0 || bm.bmWidth <= 0 || bm.bmHeight == 0)
        {
            if (info.hbmColor)
                DeleteObject(info.hbmColor);
            if (info.hbmMask)
                DeleteObject(info.hbmMask);
            return {};
        }

        const int width = bm.bmWidth;
        const int height = hasColor ? bm.bmHeight : (bm.bmHeight / 2);

        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = width;
        bi.bmiHeader.biHeight = -height; // top-down
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;

        QImage img(width, height, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        HDC dc = GetDC(nullptr);
        void* bits = nullptr;
        HBITMAP dib = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (dib && bits)
        {
            HDC mem = CreateCompatibleDC(dc);
            HGDIOBJ old = SelectObject(mem, dib);

            // Draw icon into DIB section.
            RECT r{ 0, 0, width, height };
            FillRect(mem, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
            DrawIconEx(mem, 0, 0, hIcon, width, height, 0, nullptr, DI_NORMAL);

            // Copy bits to QImage.
            memcpy(img.bits(), bits, size_t(width) * size_t(height) * 4);

            SelectObject(mem, old);
            DeleteDC(mem);
            DeleteObject(dib);
        }
        ReleaseDC(nullptr, dc);

        if (info.hbmColor)
            DeleteObject(info.hbmColor);
        if (info.hbmMask)
            DeleteObject(info.hbmMask);

        return img;
    }

    bool isImageSuffixLower(const QString& suffixLower)
    {
        // Common raster formats users may add as "entries" (open with default viewer).
        // Keep this conservative to avoid surprising thumbnails for arbitrary file types.
        static const QStringList k = {
            QStringLiteral("png"),
            QStringLiteral("jpg"),
            QStringLiteral("jpeg"),
            QStringLiteral("bmp"),
            QStringLiteral("gif"),
            QStringLiteral("webp"),
            QStringLiteral("tif"),
            QStringLiteral("tiff"),
        };
        return k.contains(suffixLower);
    }

    QPixmap makeSquareThumbnail(const QImage& src, int sizePx)
    {
        if (src.isNull() || sizePx <= 0)
            return {};

        // Always return a square canvas. Many UI surfaces (QIcon/QList) assume square icon slots and
        // will stretch non-square pixmaps. We keep aspect ratio by letterboxing with transparency.
        QImage canvas(sizePx, sizePx, QImage::Format_ARGB32_Premultiplied);
        canvas.fill(Qt::transparent);

        const QImage scaled = src.scaled(sizePx, sizePx, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        const int x = (sizePx - scaled.width()) / 2;
        const int y = (sizePx - scaled.height()) / 2;

        QPainter p(&canvas);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawImage(QPoint(x, y), scaled);
        p.end();

        return QPixmap::fromImage(canvas);
    }

    QImage qimageFromHbitmap(HBITMAP hbmp)
    {
        if (!hbmp)
            return {};

        BITMAP bm{};
        if (GetObject(hbmp, sizeof(bm), &bm) == 0 || bm.bmWidth <= 0 || bm.bmHeight == 0)
            return {};

        const int width = bm.bmWidth;
        const int height = bm.bmHeight;

        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = width;
        bi.bmiHeader.biHeight = -height; // top-down
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;

        QImage img(width, height, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        HDC dc = GetDC(nullptr);
        if (!dc)
            return {};

        // GetDIBits returns BGRA on little-endian for 32-bit BI_RGB; this matches Qt's ARGB32 memory layout on Windows.
        const int lines = GetDIBits(dc, hbmp, 0, height, img.bits(), &bi, DIB_RGB_COLORS);
        ReleaseDC(nullptr, dc);

        if (lines <= 0)
            return {};

        return img;
    }

    template <typename T>
    void safeRelease(T*& p)
    {
        if (p)
        {
            p->Release();
            p = nullptr;
        }
    }
}

namespace Utils
{
    QPixmap decodeRasterWithWic(const QByteArray& bytes, int sizePx)
    {
        if (bytes.isEmpty())
            return {};

        ScopedComInit com;
        // If COM is initialized in a different mode, WIC might still work. Best effort.

        IWICImagingFactory* factory = nullptr;
        HRESULT hr = CoCreateInstance(
            CLSID_WICImagingFactory,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(&factory));
        if (FAILED(hr) || !factory)
            return {};

        IWICStream* stream = nullptr;
        hr = factory->CreateStream(&stream);
        if (FAILED(hr) || !stream)
        {
            safeRelease(factory);
            return {};
        }

        hr = stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(bytes.data())), bytes.size());
        if (FAILED(hr))
        {
            safeRelease(stream);
            safeRelease(factory);
            return {};
        }

        IWICBitmapDecoder* decoder = nullptr;
        hr = factory->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnLoad, &decoder);
        if (FAILED(hr) || !decoder)
        {
            safeRelease(stream);
            safeRelease(factory);
            return {};
        }

        IWICBitmapFrameDecode* frame = nullptr;
        hr = decoder->GetFrame(0, &frame);
        if (FAILED(hr) || !frame)
        {
            safeRelease(decoder);
            safeRelease(stream);
            safeRelease(factory);
            return {};
        }

        IWICFormatConverter* conv = nullptr;
        hr = factory->CreateFormatConverter(&conv);
        if (FAILED(hr) || !conv)
        {
            safeRelease(frame);
            safeRelease(decoder);
            safeRelease(stream);
            safeRelease(factory);
            return {};
        }

        hr = conv->Initialize(frame, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
        if (FAILED(hr))
        {
            safeRelease(conv);
            safeRelease(frame);
            safeRelease(decoder);
            safeRelease(stream);
            safeRelease(factory);
            return {};
        }

        UINT w = 0, h = 0;
        conv->GetSize(&w, &h);
        if (w == 0 || h == 0)
        {
            safeRelease(conv);
            safeRelease(frame);
            safeRelease(decoder);
            safeRelease(stream);
            safeRelease(factory);
            return {};
        }

        QImage img(int(w), int(h), QImage::Format_ARGB32_Premultiplied);
        const UINT stride = UINT(img.bytesPerLine());
        const UINT bufSize = stride * h;
        hr = conv->CopyPixels(nullptr, stride, bufSize, img.bits());

        safeRelease(conv);
        safeRelease(frame);
        safeRelease(decoder);
        safeRelease(stream);
        safeRelease(factory);

        if (FAILED(hr))
            return {};

        QPixmap pix = QPixmap::fromImage(img);
        if (pix.isNull())
            return {};

        if (sizePx > 0)
            pix = pix.scaled(sizePx, sizePx, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        return pix;
    }

    QPixmap extractFileIconPixmap(const QString& absolutePath, int sizePx)
    {
        const QString path = QDir::toNativeSeparators(absolutePath.trimmed());
        if (path.isEmpty())
            return {};

        // For image files, prefer a real thumbnail rather than a generic "image file type" icon.
        const QFileInfo fileInfo(path);
        const QString suffixLower = fileInfo.suffix().toLower();
        if (isImageSuffixLower(suffixLower))
        {
            // Fast, reliable path: decode the image itself and downscale to a thumbnail.
            // This avoids shell thumbnail cache quirks and works even when the system thumbnail provider is disabled.
            if (fileInfo.exists() && fileInfo.isFile())
            {
                QImageReader reader(fileInfo.absoluteFilePath());
                reader.setAutoTransform(true);

                if (sizePx > 0)
                {
                    const QSize src = reader.size();
                    if (src.isValid() && src.width() > 0 && src.height() > 0)
                    {
                        const qreal s = qreal(sizePx) / qreal(qMax(src.width(), src.height()));
                        const int w = qMax(1, int(qRound(src.width() * s)));
                        const int h = qMax(1, int(qRound(src.height() * s)));
                        reader.setScaledSize(QSize(w, h));
                    }
                }

                const QImage img = reader.read();
                if (!img.isNull())
                    return makeSquareThumbnail(img, sizePx);
            }

            ScopedComInit com;

            IShellItem* item = nullptr;
            HRESULT hr = SHCreateItemFromParsingName(reinterpret_cast<LPCWSTR>(path.utf16()), nullptr, IID_PPV_ARGS(&item));
            if (SUCCEEDED(hr) && item)
            {
                IShellItemImageFactory* factory = nullptr;
                hr = item->QueryInterface(IID_PPV_ARGS(&factory));
                item->Release();

                if (SUCCEEDED(hr) && factory)
                {
                    HBITMAP hbmp = nullptr;
                    const SIZE sz{ sizePx, sizePx };
                    hr = factory->GetImage(sz, SIIGBF_THUMBNAILONLY | SIIGBF_BIGGERSIZEOK, &hbmp);
                    factory->Release();

                    if (SUCCEEDED(hr) && hbmp)
                    {
                        QImage img = qimageFromHbitmap(hbmp);
                        DeleteObject(hbmp);
                        if (!img.isNull())
                            return makeSquareThumbnail(img, sizePx);
                    }
                }
            }
        }

        // Prefer PrivateExtractIconsW for better size control.
        HICON hIcon = nullptr;
        UINT read = PrivateExtractIconsW(
            reinterpret_cast<LPCWSTR>(path.utf16()),
            0,
            sizePx,
            sizePx,
            &hIcon,
            nullptr,
            1,
            LR_DEFAULTCOLOR);

        if (read == 0 || !hIcon)
        {
            // Fallback: shell.
            SHFILEINFOW sfi{};
            if (SHGetFileInfoW(reinterpret_cast<LPCWSTR>(path.utf16()), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON))
                hIcon = sfi.hIcon;
        }

        if (!hIcon)
            return {};

        QImage img = qimageFromHicon(hIcon);
        DestroyIcon(hIcon);

        if (img.isNull())
            return {};

        QPixmap pix = QPixmap::fromImage(img);
        if (pix.isNull())
            return {};

        if (sizePx > 0)
            pix = pix.scaled(sizePx, sizePx, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        return pix;
    }

    QPixmap extractAppsFolderIconPixmap(const QString& appsFolderTarget, int sizePx)
    {
        QString t = appsFolderTarget.trimmed();
        if (t.isEmpty())
            return {};

        // Normalize slashes for "shell:AppsFolder/" inputs.
        t.replace(QLatin1Char('/'), QLatin1Char('\\'));

        static const QString prefix = QStringLiteral("shell:AppsFolder\\");
        QString parsingName = t;
        if (t.startsWith(prefix, Qt::CaseInsensitive))
        {
            // SHCreateItemInKnownFolder expects the parsing name inside AppsFolder (AUMID or child id).
            parsingName = t.mid(prefix.size());
        }

        parsingName = parsingName.trimmed();
        if (parsingName.isEmpty())
            return {};

        ScopedComInit com;

        IShellItem* item = nullptr;
        HRESULT hr = SHCreateItemInKnownFolder(FOLDERID_AppsFolder, KF_FLAG_DEFAULT, reinterpret_cast<LPCWSTR>(parsingName.utf16()), IID_PPV_ARGS(&item));
        if (FAILED(hr) || !item)
            return {};

        IShellItemImageFactory* factory = nullptr;
        hr = item->QueryInterface(IID_PPV_ARGS(&factory));
        item->Release();
        if (FAILED(hr) || !factory)
            return {};

        HBITMAP hbmp = nullptr;
        const SIZE sz{ sizePx, sizePx };
        // ICONONLY: request icon-style bitmap. BIGGERSIZEOK: allow fetching a bigger asset and scale down for quality.
        hr = factory->GetImage(sz, SIIGBF_ICONONLY | SIIGBF_BIGGERSIZEOK, &hbmp);
        factory->Release();
        if (FAILED(hr) || !hbmp)
            return {};

        QImage img = qimageFromHbitmap(hbmp);
        DeleteObject(hbmp);
        if (img.isNull())
            return {};

        QPixmap pix = QPixmap::fromImage(img);
        if (pix.isNull())
            return {};

        if (sizePx > 0)
            pix = pix.scaled(sizePx, sizePx, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        return pix;
    }

    QPixmap extractShellParsingNameIconPixmap(const QString& parsingName, int sizePx)
    {
        const QString raw = parsingName.trimmed();
        if (raw.isEmpty())
            return {};

        QString pn = raw;
        pn.replace(QLatin1Char('/'), QLatin1Char('\\'));

        ScopedComInit com;

        PIDLIST_ABSOLUTE pidl = nullptr;
        ULONG eaten = 0;
        DWORD attribs = 0;
        HRESULT hr = SHParseDisplayName(reinterpret_cast<LPCWSTR>(pn.utf16()), nullptr, &pidl, 0, &attribs);
        if (FAILED(hr) || !pidl)
            return {};

        // First try IShellItemImageFactory for high quality.
        IShellItem* item = nullptr;
        hr = SHCreateItemFromIDList(pidl, IID_PPV_ARGS(&item));
        if (SUCCEEDED(hr) && item)
        {
            IShellItemImageFactory* factory = nullptr;
            hr = item->QueryInterface(IID_PPV_ARGS(&factory));
            item->Release();
            if (SUCCEEDED(hr) && factory)
            {
                HBITMAP hbmp = nullptr;
                const SIZE sz{ sizePx, sizePx };
                hr = factory->GetImage(sz, SIIGBF_ICONONLY | SIIGBF_BIGGERSIZEOK, &hbmp);
                factory->Release();
                if (SUCCEEDED(hr) && hbmp)
                {
                    QImage img = qimageFromHbitmap(hbmp);
                    DeleteObject(hbmp);
                    if (!img.isNull())
                    {
                        CoTaskMemFree(pidl);
                        QPixmap pix = QPixmap::fromImage(img);
                        if (!pix.isNull())
                        {
                            if (sizePx > 0)
                                pix = pix.scaled(sizePx, sizePx, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                            return pix;
                        }
                    }
                }
            }
            else if (item)
            {
                item->Release();
            }
        }

        // Fallback: ask the shell for an HICON via SHGetFileInfoW using PIDL.
        SHFILEINFOW sfi{};
        if (SHGetFileInfoW(reinterpret_cast<LPCWSTR>(pidl),
                           0,
                           &sfi,
                           sizeof(sfi),
                           SHGFI_PIDL | SHGFI_ICON | SHGFI_LARGEICON))
        {
            QImage img = qimageFromHicon(sfi.hIcon);
            DestroyIcon(sfi.hIcon);
            CoTaskMemFree(pidl);

            if (img.isNull())
                return {};

            QPixmap pix = QPixmap::fromImage(img);
            if (pix.isNull())
                return {};

            if (sizePx > 0)
                pix = pix.scaled(sizePx, sizePx, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            return pix;
        }

        CoTaskMemFree(pidl);
        return {};
    }
}
