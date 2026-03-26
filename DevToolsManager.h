#pragma once

#include <QObject>
#include <QString>
#include <QJsonObject>
#include <QJsonDocument>
#include <QWebSocketServer>
#include <QWebSocket>

#if defined(HAVE_CEF)
#include <include/cef_browser.h>
#include <include/cef_devtools_message_observer.h>
#include <include/cef_client.h>
#endif

class DevToolsManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool isConnected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(int port READ port CONSTANT)
public:
    explicit DevToolsManager(QObject *parent = nullptr);
    static DevToolsManager* instance();

    bool start(int preferredPort = 9222);
    void stop();

    bool isConnected() const { return m_connected; }
    int port() const { return m_port; }

    void attachToBrowser(void* browserHost);
    void sendCommand(const QString &command, const QJsonObject &params = QJsonObject());

signals:
    void connectionChanged();
    void messageReceived(const QString &message);
    void responseReceived(int id, const QJsonObject &response);
    void eventReceived(const QString &event, const QJsonObject &params);

public slots:
    void onNewConnection();
    void onTextMessageReceived(const QString &message);
    void onSocketDisconnected();

private:
    static DevToolsManager* s_instance;
    QWebSocketServer* m_server = nullptr;
    QWebSocket* m_client = nullptr;
    bool m_connected = false;
    int m_port = 9222;
    int m_nextMessageId = 1;
    QMap<int, QString> m_pendingCommands;

#if defined(HAVE_CEF)
    CefRefPtr<CefBrowser> m_targetBrowser;
#endif
};

#if defined(HAVE_CEF)
class CefDevToolsObserver : public CefDevToolsMessageObserver {
public:
    CefDevToolsObserver(DevToolsManager* manager) : m_manager(manager) {}

    void OnDevToolsMessage(CefRefPtr<CefBrowser> browser,
                          const void* message,
                          size_t message_size) override {
        Q_UNUSED(browser);
        QByteArray data(static_cast<const char*>(message), static_cast<int>(message_size));
        QString json = QString::fromUtf8(data);
        emit m_manager->messageReceived(json);
    }

    bool OnDevToolsMethod(CefRefPtr<CefBrowser> browser,
                         const CefString& method,
                         CefRefPtr<CefDictionaryValue> params) override {
        Q_UNUSED(browser);
        QJsonObject obj;
        obj["method"] = QString::fromStdString(method.ToString());
        emit m_manager->messageReceived(QJsonDocument(obj).toJson());
        return false;
    }

private:
    DevToolsManager* m_manager;
    IMPLEMENT_REFCOUNTING(CefDevToolsObserver);
};
#endif