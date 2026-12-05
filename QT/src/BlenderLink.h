#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

// "Send to Blender": talks to the Asset Library add-on running inside Blender
// (AssetLibrary/Backend_py/blender_plugin). The add-on listens on 127.0.0.1:8766 and, given
// model ids, downloads the files from the backend and imports them. Only ids are sent, never
// files or paths. Port: ASSETLIB_BLENDER_PORT, default 8766 (the add-on's preferences match).
class BlenderLink : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Blender)
    QML_SINGLETON

    Q_PROPERTY(bool connected READ connected NOTIFY statusChanged)
    Q_PROPERTY(bool checking READ checking NOTIFY statusChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(int port READ port CONSTANT)
    // The add-on zip to install in Blender (empty if it hasn't been built)
    Q_PROPERTY(QString addonFile READ addonFile CONSTANT)

public:
    explicit BlenderLink(QObject* parent = nullptr);

    // Is Blender running with the add-on? Updates connected / status.
    Q_INVOKABLE void check();
    // Imports the character (may be empty) and the clothes into Blender
    Q_INVOKABLE void sendOutfit(const QString& characterId, const QStringList& itemIds);
    // Opens the add-on's folder in Finder / Explorer
    Q_INVOKABLE void showAddon() const;

    bool connected() const { return m_connected; }
    bool checking() const { return m_checking; }
    QString status() const { return m_status; }
    bool busy() const { return m_busy; }
    int port() const { return m_port; }
    QString addonFile() const;

signals:
    void statusChanged();
    void busyChanged();
    // For the toast: "Sent to Blender" or what went wrong
    void message(const QString& text, bool isError);

private:
    void setStatus(bool connected, const QString& status);
    QString addonFolder() const;

    QNetworkAccessManager m_network;
    int m_port = 8766;
    bool m_connected = false;
    bool m_checking = false;
    bool m_busy = false;
    QString m_status;
};
