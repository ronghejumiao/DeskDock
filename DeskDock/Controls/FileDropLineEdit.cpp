#include "Controls/FileDropLineEdit.h"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QUrl>
#include <QDir>

FileDropLineEdit::FileDropLineEdit(QWidget* parent)
    : QLineEdit(parent)
{
    setAcceptDrops(true);
}

void FileDropLineEdit::setOnFileDropped(std::function<void(const QString&)> cb)
{
    onFileDropped = std::move(cb);
}

void FileDropLineEdit::dragEnterEvent(QDragEnterEvent* event)
{
    if (event && event->mimeData() && event->mimeData()->hasUrls())
    {
        event->acceptProposedAction();
        return;
    }
    QLineEdit::dragEnterEvent(event);
}

void FileDropLineEdit::dropEvent(QDropEvent* event)
{
    if (!event || !event->mimeData() || !event->mimeData()->hasUrls())
    {
        QLineEdit::dropEvent(event);
        return;
    }

    const auto urls = event->mimeData()->urls();
    if (urls.isEmpty())
    {
        QLineEdit::dropEvent(event);
        return;
    }

    const QUrl url = urls.first();
    const QString local = url.isLocalFile() ? QDir::toNativeSeparators(url.toLocalFile()) : QString();
    if (!local.trimmed().isEmpty())
    {
        setText(local);
        if (onFileDropped)
            onFileDropped(local);
        event->acceptProposedAction();
        return;
    }

    QLineEdit::dropEvent(event);
}
