#include "BackendClient.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHttpMultiPart>
#include <QJSEngine>
#include <QJsonArray>
#include <QNetworkReply>
#include <QProcessEnvironment>
#include <QUrl>
#include <QUuid>

#ifndef ASSETLIB_BACKEND_DIR
#define ASSETLIB_BACKEND_DIR ""
#endif

namespace {
constexpr int kMaxStartAttempts = 25;   // ~25 s for the backend to come up
const QString kDefaultUrl = QStringLiteral("http://127.0.0.1:8765");
}

BackendClient* BackendClient::instance()
{
    static BackendClient* client = new BackendClient(QCoreApplication::instance());
    return client;
}

BackendClient* BackendClient::create(QQmlEngine*, QJSEngine*)
{
    BackendClient* client = instance();
    QJSEngine::setObjectOwnership(client, QJSEngine::CppOwnership);
    return client;
}

BackendClient::BackendClient(QObject* parent)
    : QObject(parent)
    , m_status(tr("Connecting to the backend…"))
{
    const QString fromEnv = qEnvironmentVariable("ASSETLIB_BACKEND_URL");
    m_baseUrl = fromEnv.isEmpty() ? kDefaultUrl : fromEnv;
    while (m_baseUrl.endsWith(QLatin1Char('/')))
        m_baseUrl.chop(1);

    m_retry.setInterval(1000);
    m_retry.setSingleShot(true);
    connect(&m_retry, &QTimer::timeout, this, &BackendClient::checkHealth);
    QTimer::singleShot(0, this, &BackendClient::checkHealth);
}

BackendClient::~BackendClient()
{
    // Stop the backend we started (one that was already running is left alone)
    if (m_server && m_server->state() != QProcess::NotRunning) {
        m_server->terminate();
        if (!m_server->waitForFinished(3000))
            m_server->kill();
    }
}

bool BackendClient::isDatabaseId(const QString& id)
{
    return !QUuid::fromString(id).isNull();
}

QNetworkRequest BackendClient::request(const QString& path) const
{
    QNetworkRequest request(QUrl(m_baseUrl + path));
    request.setTransferTimeout(path.startsWith(QStringLiteral("/agent")) ? 90000 : 30000);
    return request;
}

// ---- Connecting -------------------------------------------------------------------------

void BackendClient::reconnect()
{
    m_attempts = 0;
    setOnline(false, tr("Connecting to the backend…"));
    checkHealth();
}

void BackendClient::checkHealth()
{
    QNetworkRequest health = request(QStringLiteral("/health"));
    health.setTransferTimeout(1500);
    QNetworkReply* reply = m_network.get(health);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() == QNetworkReply::NoError) {
            m_retry.stop();
            setOnline(true, tr("Connected to the backend"));
            refreshApiKey();
            return;
        }
        const bool serverRunning = m_server && m_server->state() != QProcess::NotRunning;
        if (m_attempts == 0 && !serverRunning && !startServer())
            return;     // startServer set the status
        if (++m_attempts < kMaxStartAttempts) {
            m_retry.start();
        } else {
            setOnline(false, tr("The backend did not start. Run Backend_py/main.py and check Backend_py/.env."));
        }
    });
}

bool BackendClient::startServer()
{
    const QUrl url(m_baseUrl);
    const QString host = url.host();
    if (host != QLatin1String("127.0.0.1") && host != QLatin1String("localhost")) {
        setOnline(false, tr("Can't reach the backend at %1").arg(m_baseUrl));
        return false;
    }
    const QDir dir(QStringLiteral(ASSETLIB_BACKEND_DIR));
#ifdef Q_OS_WIN
    const QString python = dir.filePath(QStringLiteral(".venv/Scripts/python.exe"));
#else
    const QString python = dir.filePath(QStringLiteral(".venv/bin/python"));
#endif
    if (!QFileInfo::exists(python) || !QFileInfo::exists(dir.filePath(QStringLiteral("main.py")))) {
        setOnline(false, tr("The backend isn't set up: in Backend_py run "
                            "\"python3 -m venv .venv\" and \".venv/bin/pip install -r requirements.txt\"."));
        return false;
    }

    if (m_server)
        m_server->deleteLater();
    m_server = new QProcess(this);
    connect(m_server, &QProcess::finished, this, [this](int exitCode) {
        if (m_online)
            return;
        m_retry.stop();
        setOnline(false, tr("The backend stopped (exit code %1). See the console, and check "
                            "Backend_py/.env and that Postgres is running.").arg(exitCode));
    });
    m_server->setWorkingDirectory(dir.absolutePath());
    m_server->setProcessChannelMode(QProcess::ForwardedChannels);   // its log shows in the app's console
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("BACKEND_HOST"), QStringLiteral("127.0.0.1"));
    environment.insert(QStringLiteral("BACKEND_PORT"), QString::number(url.port(8765)));
    m_server->setProcessEnvironment(environment);
    m_server->start(python, { QStringLiteral("main.py") });
    m_status = tr("Starting the backend…");
    emit onlineChanged();
    return true;
}

void BackendClient::setOnline(bool online, const QString& status)
{
    if (online == m_online && status == m_status)
        return;
    m_online = online;
    m_status = status;
    emit onlineChanged();
}

// ---- Requests -----------------------------------------------------------------------------

QString BackendClient::errorText(QNetworkReply* reply, const QByteArray& body)
{
    // FastAPI errors: {"detail": "..."} or {"detail": [{"msg": "..."}, ...]}
    const QJsonValue detail = QJsonDocument::fromJson(body).object().value(QStringLiteral("detail"));
    if (detail.isString())
        return detail.toString();
    if (detail.isArray()) {
        QStringList messages;
        for (const QJsonValue& entry : detail.toArray())
            messages << entry.toObject().value(QStringLiteral("msg")).toString();
        return messages.join(QStringLiteral("; "));
    }
    return reply->errorString();
}

void BackendClient::handleJson(QNetworkReply* reply, JsonHandler done)
{
    connect(reply, &QNetworkReply::finished, this, [this, reply, done]() {
        reply->deleteLater();
        const QByteArray body = reply->readAll();
        if (reply->error() == QNetworkReply::NoError) {
            done(true, QJsonDocument::fromJson(body), QString());
            return;
        }
        if (reply->error() == QNetworkReply::ConnectionRefusedError) {
            setOnline(false, tr("Lost the connection to the backend"));
            m_attempts = 0;
            m_retry.start();
        }
        done(false, QJsonDocument(), errorText(reply, body));
    });
}

void BackendClient::getJson(const QString& path, JsonHandler done)
{
    handleJson(m_network.get(request(path)), std::move(done));
}

void BackendClient::sendJson(const QByteArray& verb, const QString& path, const QJsonObject& body, JsonHandler done)
{
    QNetworkRequest req = request(path);
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    const QByteArray data = body.isEmpty() && verb == "DELETE" ? QByteArray()
                                                               : QJsonDocument(body).toJson(QJsonDocument::Compact);
    handleJson(m_network.sendCustomRequest(req, verb, data), std::move(done));
}

void BackendClient::uploadFiles(const QString& path, const QList<Upload>& files, JsonHandler done)
{
    auto* multipart = new QHttpMultiPart(QHttpMultiPart::FormDataType);
    auto textPart = [multipart](const QString& field, const QString& value) {
        QHttpPart part;
        part.setHeader(QNetworkRequest::ContentDispositionHeader,
                       QStringLiteral("form-data; name=\"%1\"").arg(field));
        part.setBody(value.toUtf8());
        multipart->append(part);
    };
    for (const Upload& upload : files) {
        auto* file = new QFile(upload.path, multipart);
        if (!file->open(QIODevice::ReadOnly)) {
            delete multipart;
            done(false, QJsonDocument(), tr("Can't read %1").arg(upload.path));
            return;
        }
        QHttpPart part;
        QString fileName = QFileInfo(upload.name).fileName();
        fileName.replace(QLatin1Char('"'), QLatin1Char('_'));
        part.setHeader(QNetworkRequest::ContentDispositionHeader,
                       QStringLiteral("form-data; name=\"files\"; filename=\"%1\"").arg(fileName));
        part.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/octet-stream"));
        part.setBodyDevice(file);
        multipart->append(part);
        textPart(QStringLiteral("names"), upload.name);
        textPart(QStringLiteral("roles"), upload.role);
        textPart(QStringLiteral("texture_types"), upload.textureType);
    }
    QNetworkRequest req = request(path);
    req.setTransferTimeout(300000);
    QNetworkReply* reply = m_network.post(req, multipart);
    multipart->setParent(reply);
    handleJson(reply, std::move(done));
}

void BackendClient::download(const QString& path, const QString& saveAs,
                             std::function<void(bool ok, const QString& error)> done)
{
    QNetworkRequest req = request(path);
    req.setTransferTimeout(300000);
    QNetworkReply* reply = m_network.get(req);
    connect(reply, &QNetworkReply::finished, this, [reply, saveAs, done]() {
        reply->deleteLater();
        const QByteArray body = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            done(false, errorText(reply, body));
            return;
        }
        QDir().mkpath(QFileInfo(saveAs).absolutePath());
        QFile file(saveAs);
        if (!file.open(QIODevice::WriteOnly) || file.write(body) != body.size()) {
            done(false, tr("Can't write %1").arg(saveAs));
            return;
        }
        done(true, QString());
    });
}

// ---- API key ------------------------------------------------------------------------------

void BackendClient::applyApiKeyStatus(const QJsonObject& status)
{
    m_apiKeyConfigured = status.value(QStringLiteral("configured")).toBool();
    m_apiKeyHint = status.value(QStringLiteral("hint")).toString();
    emit apiKeyChanged();
}

void BackendClient::refreshApiKey()
{
    getJson(QStringLiteral("/settings/api-key"), [this](bool ok, const QJsonDocument& body, const QString&) {
        if (ok)
            applyApiKeyStatus(body.object());
    });
}

void BackendClient::saveApiKey(const QString& key)
{
    if (!m_online) {
        emit apiKeySaved(false, tr("The backend isn't running, so the key can't be saved yet."));
        return;
    }
    sendJson("PUT", QStringLiteral("/settings/api-key"), QJsonObject { { QStringLiteral("api_key"), key.trimmed() } },
             [this](bool ok, const QJsonDocument& body, const QString& error) {
                 if (ok)
                     applyApiKeyStatus(body.object());
                 emit apiKeySaved(ok, ok ? tr("API key saved (encrypted on this computer).") : error);
             });
}

void BackendClient::clearApiKey()
{
    sendJson("DELETE", QStringLiteral("/settings/api-key"), {},
             [this](bool ok, const QJsonDocument& body, const QString& error) {
                 if (ok)
                     applyApiKeyStatus(body.object());
                 emit apiKeySaved(ok, ok ? tr("API key removed.") : error);
             });
}

// ---- Agent --------------------------------------------------------------------------------

void BackendClient::sendAgentCommand(const QString& text, const QString& characterId, const QStringList& selectedIds)
{
    if (!m_online) {
        emit agentFailed(tr("The backend isn't running. %1").arg(m_status));
        return;
    }
    QJsonArray selected;
    for (const QString& id : selectedIds)
        if (isDatabaseId(id))
            selected.append(id);
    const QJsonObject body {
        { QStringLiteral("message"), text },
        { QStringLiteral("character_id"), isDatabaseId(characterId) ? QJsonValue(characterId) : QJsonValue() },
        { QStringLiteral("selected_ids"), selected },
    };

    postAgent(QStringLiteral("/agent/command"), body);
}

void BackendClient::sendSketch(const QVariantList& strokes, const QString& characterId, const QStringList& selectedIds)
{
    if (!m_online) {
        emit agentFailed(tr("The backend isn't running. %1").arg(m_status));
        return;
    }
    QJsonArray selected;
    for (const QString& id : selectedIds)
        if (isDatabaseId(id))
            selected.append(id);
    const QJsonObject body {
        { QStringLiteral("strokes"), QJsonArray::fromVariantList(strokes) },
        { QStringLiteral("character_id"), isDatabaseId(characterId) ? QJsonValue(characterId) : QJsonValue() },
        { QStringLiteral("selected_ids"), selected },
    };
    postAgent(QStringLiteral("/agent/sketch"), body);
}

void BackendClient::postAgent(const QString& path, const QJsonObject& body)
{
    m_agentBusy = true;
    emit agentBusyChanged();
    sendJson("POST", path, body,
             [this](bool ok, const QJsonDocument& response, const QString& error) {
                 m_agentBusy = false;
                 emit agentBusyChanged();
                 if (!ok) {
                     emit agentFailed(error);
                     return;
                 }
                 const QJsonObject result = response.object();
                 const QJsonObject sketch = result.value(QStringLiteral("sketch")).toObject();
                 if (!sketch.isEmpty()) {
                     const QString json = QString::fromUtf8(QJsonDocument(sketch).toJson(QJsonDocument::Indented));
                     qInfo().noquote() << "Sketch JSON:" << json;
                     emit sketchDescribed(sketch.value(QStringLiteral("summary")).toString(), json);
                 }
                 QStringList ids;
                 for (const QJsonValue& id : result.value(QStringLiteral("model_ids")).toArray())
                     ids << id.toString();
                 emit agentFinished(result.value(QStringLiteral("action")).toString(), ids,
                                    result.value(QStringLiteral("reply")).toString(),
                                    result.value(QStringLiteral("send_to_blender")).toBool());
             });
}
