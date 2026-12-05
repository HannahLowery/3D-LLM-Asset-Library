#pragma once

#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QQmlEngine;
class QJSEngine;
class QNetworkReply;

// Talks to the FastAPI backend in AssetLibrary/Backend_py (http://127.0.0.1:8765).
// Starts it with Backend_py/.venv when it isn't already running, and stops it on exit.
//
// QML uses it as `Backend` for the API key (Settings) and the agent (chat);
// AssetStore uses the request helpers to keep the closet in the database.
class BackendClient : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Backend)
    QML_SINGLETON

    Q_PROPERTY(bool online READ online NOTIFY onlineChanged)
    Q_PROPERTY(QString status READ status NOTIFY onlineChanged)
    Q_PROPERTY(bool apiKeyConfigured READ apiKeyConfigured NOTIFY apiKeyChanged)
    Q_PROPERTY(QString apiKeyHint READ apiKeyHint NOTIFY apiKeyChanged)
    Q_PROPERTY(bool agentBusy READ agentBusy NOTIFY agentBusyChanged)

public:
    struct Upload
    {
        QString path;   // local file
        QString name;   // name kept in the database (a relative path for glTF companions)
        QString role;   // geometry | material | texture
        QString textureType = {};   // diffuse | specular for a texture picked in Upload Model
    };
    using JsonHandler = std::function<void(bool ok, const QJsonDocument& body, const QString& error)>;

    static BackendClient* instance();
    static BackendClient* create(QQmlEngine*, QJSEngine*);

    // ---- For QML ----
    // The key goes straight to the local backend, which encrypts it (AES-GCM); it is not kept here
    Q_INVOKABLE void saveApiKey(const QString& key);
    Q_INVOKABLE void clearApiKey();
    Q_INVOKABLE void refreshApiKey();
    Q_INVOKABLE void reconnect();
    // Ids that aren't database ids (not uploaded yet) are left out
    Q_INVOKABLE void sendAgentCommand(const QString& text, const QString& characterId, const QStringList& selectedIds);
    // A Classify drawing: strokes [{ color, color_name, points: [[x, y], ...] }] measured against
    // the character's box. The backend turns it into structured JSON, then the agent matches it
    Q_INVOKABLE void sendSketch(const QVariantList& strokes, const QString& characterId, const QStringList& selectedIds);

    // ---- For AssetStore ----
    void getJson(const QString& path, JsonHandler done);
    void sendJson(const QByteArray& verb, const QString& path, const QJsonObject& body, JsonHandler done);
    void uploadFiles(const QString& path, const QList<Upload>& files, JsonHandler done);
    void download(const QString& path, const QString& saveAs, std::function<void(bool ok, const QString& error)> done);

    static bool isDatabaseId(const QString& id);

    bool online() const { return m_online; }
    QString status() const { return m_status; }
    bool apiKeyConfigured() const { return m_apiKeyConfigured; }
    QString apiKeyHint() const { return m_apiKeyHint; }
    bool agentBusy() const { return m_agentBusy; }

signals:
    void onlineChanged();
    void apiKeyChanged();
    void apiKeySaved(bool ok, const QString& message);
    void agentBusyChanged();
    // action: select | deselect | none. reply is empty unless the agent found nothing
    // sendToBlender: the user asked for the outfit in Blender (after the action is applied)
    void agentFinished(const QString& action, const QStringList& ids, const QString& reply, bool sendToBlender);
    void agentFailed(const QString& message);
    // What the drawing was understood as: a one-line summary and the full structured JSON
    void sketchDescribed(const QString& summary, const QString& json);

private:
    explicit BackendClient(QObject* parent = nullptr);
    ~BackendClient() override;

    QNetworkRequest request(const QString& path) const;
    void handleJson(QNetworkReply* reply, JsonHandler done);
    void checkHealth();
    bool startServer();
    void setOnline(bool online, const QString& status);
    void postAgent(const QString& path, const QJsonObject& body);
    void applyApiKeyStatus(const QJsonObject& status);
    static QString errorText(QNetworkReply* reply, const QByteArray& body);

    QNetworkAccessManager m_network;
    QString m_baseUrl;
    QProcess* m_server = nullptr;
    QTimer m_retry;
    int m_attempts = 0;
    bool m_online = false;
    QString m_status;
    bool m_apiKeyConfigured = false;
    QString m_apiKeyHint;
    bool m_agentBusy = false;
};
