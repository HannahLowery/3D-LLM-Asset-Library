#pragma once

#include <QObject>
#include <QRect>
#include <QtQml/qqmlregistration.h>

#include <QWindow>

// Placement for our frameless main window.
// macOS does not keep frameless windows below the menu bar, so the window is
// fitted to the screen's available area, and "maximize" fills the whole display
// with the menu bar and Dock hidden.
class WindowControls : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool maximized READ maximized NOTIFY maximizedChanged)

public:
    explicit WindowControls(QObject* parent = nullptr) : QObject(parent) {}

    // Shrinks the window to fit the usable screen area and centers it
    Q_INVOKABLE void fitToScreen(QWindow* window);
    // Switches between normal size and full screen
    Q_INVOKABLE void toggleMaximized(QWindow* window);

    bool maximized() const { return m_maximized; }

signals:
    void maximizedChanged();

private:
    bool m_maximized = false;
    QRect m_normalGeometry;
};
