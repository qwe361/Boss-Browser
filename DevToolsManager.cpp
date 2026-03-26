#include "DevToolsManager.h"
#include <QDebug>
#include <QJsonParseError>
#include <QJsonObject>
#include <QJsonArray>

#if defined(HAVE_CEF)
#include <include/cef_browser_host.h>
#include <include/cef_devtools_handler.h>
#endif

DevToolsManager* DevToolsManager::s_instance = nullptr;

DevToolsManager* DevToolsManager::instance()
{
    if (!s_instance)
        s_instance = new DevToolsManager();
    return s_instance;
}

DevToolsManager::DevToolsManager(QObject *parent)
    : QObject(parent)
{
}

bool DevToolsManager::start(int preferredPort)
{
    m_port = preferredPort;

#if defined(HAVE_CEF)
    m_server = new QWebSocketServer(QString("SleekBrowser DevTools"),
                                     QWebSocketServer::NonSecureMode, this);

    if (!m_server->listen(QHostAddress::LocalHost, m_port)) {
        qWarning() << "DevTools: Failed to listen on port" << m_port;
        for (int port = m_port + 1; port <= m_port + 10; ++port) {
            if (m_server->listen(QHostAddress::LocalHost, port)) {
                m_port = port;
                qWarning() << "DevTools: Listening on port" << port;
                break;
            }
        }
    }

    connect(m_server, &QWebSocketServer::newConnection,
            this, &DevToolsManager::onNewConnection);

    qDebug() << "DevTools: Server started on port" << m_port;
    return true;
#else
    qDebug() << "DevTools: Stub server started on port" << m_port;
    return true;
#endif
}

void DevToolsManager::stop()
{
    if (m_client) {
        m_client->close();
        m_client->deleteLater();
        m_client = nullptr;
    }
    if (m_server) {
        m_server->close();
        m_server->deleteLater();
        m_server = nullptr;
    }
    m_connected = false;
    emit connectionChanged();
}

void DevToolsManager::onNewConnection()
{
    QWebSocket* socket = m_server->nextPendingConnection();
    if (m_client) {
        socket->close();
        socket->deleteLater();
        return;
    }

    m_client = socket;
    m_connected = true;
    emit connectionChanged();

    connect(m_client, &QWebSocket::textMessageReceived,
            this, &DevToolsManager::onTextMessageReceived);
    connect(m_client, &QWebSocket::disconnected,
            this, &DevToolsManager::onSocketDisconnected);

    qDebug() << "DevTools: Client connected";
}

void DevToolsManager::onTextMessageReceived(const QString &message)
{
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "DevTools: Invalid JSON:" << err.errorString();
        return;
    }

    QJsonObject obj = doc.object();
    if (obj.contains("id")) {
        int id = obj["id"].toInt();
        emit responseReceived(id, obj);
    } else if (obj.contains("method")) {
        QString method = obj["method"].toString();
        QJsonObject params;
        if (obj.contains("params"))
            params = obj["params"].toObject();
        emit eventReceived(method, params);
    }
}

void DevToolsManager::onSocketDisconnected()
{
    m_connected = false;
    m_client = nullptr;
    emit connectionChanged();
    qDebug() << "DevTools: Client disconnected";
}

void DevToolsManager::sendCommand(const QString &command, const QJsonObject &params)
{
    if (!m_client || !m_connected)
        return;

    int id = m_nextMessageId++;
    QJsonObject obj;
    obj["id"] = id;
    obj["method"] = command;
    if (!params.isEmpty())
        obj["params"] = params;

    m_pendingCommands[id] = command;
    m_client->sendTextMessage(QJsonDocument(obj).toJson());
}

#if defined(HAVE_CEF)
void DevToolsManager::attachToBrowser(void* browserHost)
{
    qDebug() << "DevTools: Attaching to browser host";
}
#endif