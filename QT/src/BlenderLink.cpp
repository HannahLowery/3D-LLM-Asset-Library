#include "BlenderLink.h"

#include <QDesktopServices>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

#ifndef ASSETLIB_BACKEND_DIR
#define ASSETLIB_BACKEND_DIR ""
#endif

namespace {
const QString kNotRunning = QObject::tr(
    "Blender isn't running, or the Asset Library add-on isn't installed and enabled.");
}

BlenderLink::BlenderLink(QObject* parent)
    : QObject(parent)
    , m_status(tr("Not checked yet"))
{
    bool ok = false;
    const int port = qEnvironmentVariableIntValue("ASSETLIB_BLENDER_PORT", &ok);
    if (ok && port > 0 && port < 65536)
        m_port = port;
}

QString BlenderLink::addonFolder() const
{
    return QStringLiteral(ASSETLIB_BACKEND_DIR) + QStringLiteral("/blender_plugin");
}

QString BlenderLink::addonFile() const
{
    // the newest asset_library-<version>.zip
    const QFileInfoList zips = QDir(addonFolder()).entryInfoList({ QStringLiteral("asset_library-*.zip") },
                                                                 QDir::Files, QDir::Time);
    return zips.isEmpty() ? QString() : zips.first().absoluteFilePath();
}

void BlenderLink::showAddon() const
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(addonFolder()));
}

void BlenderLink::setStatus(bool connected, const QString& status)
{
    m_connected = connected;
    m_status = status;
    emit statusChanged();
}

void BlenderLink::check()
{
    if (m_checking)
        return;
    m_checking = true;
    emit statusChanged();
    QNetworkRequest request(QUrl(QStringLiteral("http://127.0.0.1:%1/ping").arg(m_port)));
    request.setTransferTimeout(2000);
    QNetworkReply* reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        m_checking = false;
        const QJsonObject body = QJsonDocument::fromJson(reply->readAll()).object();
        if (reply->error() == QNetworkReply::NoError && body.value(QStringLiteral("app")).toString() == QLatin1String("blender"))
            setStatus(true, tr("Connected to Blender %1").arg(body.value(QStringLiteral("blender")).toString()));
        else
            setStatus(false, kNotRunning);
    });
}

void BlenderLink::sendOutfit(const QString& characterId, const QStringList& itemIds)
{
    if (m_busy)
        return;
    if (characterId.isEmpty() && itemIds.isEmpty()) {
        emit message(tr("Nothing to send: load a character or put on some clothes first."), true);
        return;
    }
    QJsonObject body {
        { QStringLiteral("character_id"), characterId.isEmpty() ? QJsonValue() : QJsonValue(characterId) },
        { QStringLiteral("item_ids"), QJsonArray::fromStringList(itemIds) },
    };
    QNetworkRequest request(QUrl(QStringLiteral("http://127.0.0.1:%1/import").arg(m_port)));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setTransferTimeout(5000);
    m_busy = true;
    emit busyChanged();
    QNetworkReply* reply = m_network.post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    const int count = itemIds.size() + (characterId.isEmpty() ? 0 : 1);
    connect(reply, &QNetworkReply::finished, this, [this, reply, count]() {
        reply->deleteLater();
        m_busy = false;
        emit busyChanged();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 202) {
            if (!m_connected)
                check();
            emit message(tr("Sent to Blender: %n model(s) are being imported.", nullptr, count), false);
            return;
        }
        if (status == 0) {
            setStatus(false, kNotRunning);
            emit message(kNotRunning, true);
            return;
        }
        const QString detail = QJsonDocument::fromJson(reply->readAll()).object()
                                   .value(QStringLiteral("detail")).toString(reply->errorString());
        emit message(tr("Blender refused the outfit: %1").arg(detail), true);
    });
}
