#include "WindowControls.h"

#include <QScreen>
#include <QWindow>

#ifdef Q_OS_MACOS
#include "MacPresentation.h"
#endif

void WindowControls::fitToScreen(QWindow* window)
{
    if (!window || !window->screen())
        return;
    const QRect available = window->screen()->availableGeometry();
    const QSize size = window->size().boundedTo(available.size());
    window->resize(size);
    window->setPosition(available.x() + (available.width() - size.width()) / 2,
                        available.y() + (available.height() - size.height()) / 2);
}

void WindowControls::toggleMaximized(QWindow* window)
{
    if (!window || !window->screen())
        return;

#ifdef Q_OS_MACOS
    // macOS's own full screen mode does not work for frameless windows, so hide the
    // menu bar and Dock and size the window to the whole display ourselves.
    if (m_maximized) {
        setMacFullScreenPresentation(false);
        window->setGeometry(m_normalGeometry);
        m_maximized = false;
    } else {
        m_normalGeometry = window->geometry();
        setMacFullScreenPresentation(true);
        window->setGeometry(window->screen()->geometry());
        m_maximized = true;
    }
#else
    if (m_maximized) {
        window->showNormal();
        m_maximized = false;
    } else {
        window->showFullScreen();
        m_maximized = true;
    }
#endif
    emit maximizedChanged();
}
