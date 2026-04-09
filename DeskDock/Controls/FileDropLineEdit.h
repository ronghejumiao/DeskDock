#pragma once

#include <QLineEdit>
#include <functional>

class FileDropLineEdit : public QLineEdit
{
public:
    explicit FileDropLineEdit(QWidget* parent = nullptr);

    // Called after a local file is dropped onto the line edit (text has already been set).
    // Using a callback avoids requiring moc for this helper widget.
    void setOnFileDropped(std::function<void(const QString&)> cb);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    std::function<void(const QString&)> onFileDropped;
};
