#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QtQml>
#include "BrowserWindow.h"
#include "CEFBridge.h"
#include "ExtensionManager.h"
#include "TabManager.h"
#include "HistoryManager.h"
#include "DevToolsManager.h"
#include "SettingsManager.h"
#include <QWindow>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    qmlRegisterType<BrowserWindow>("Sleek", 1, 0, "BrowserWindow");
    qmlRegisterType<ExtensionManager>("Sleek", 1, 0, "ExtensionManager");
    qmlRegisterType<TabManager>("Sleek", 1, 0, "TabManager");
    qmlRegisterType<HistoryManager>("Sleek", 1, 0, "HistoryManager");
    qmlRegisterType<BookmarkManager>("Sleek", 1, 0, "BookmarkManager");
    qmlRegisterType<DownloadManager>("Sleek", 1, 0, "DownloadManager");
    qmlRegisterType<SettingsManager>("Sleek", 1, 0, "SettingsManager");

    QQmlApplicationEngine engine;
    const QUrl url = QUrl::fromLocalFile(QStringLiteral("qml/Main.qml"));
    engine.load(url);
    if (engine.rootObjects().isEmpty())
        return -1;

    QObject *root = engine.rootObjects().first();
    QWindow *window = qobject_cast<QWindow*>(root);

    TabManager::instance();
    CEFBridge::instance()->initialize();
    DevToolsManager::instance()->start(9222);

    if (window) {
        void* handle = reinterpret_cast<void*>(window->winId());
        CEFBridge::instance()->createBrowserForWindow(handle);
    }

    HistoryManager::instance();
    BookmarkManager::instance();
    SettingsManager::instance();
    DownloadManager::instance();

    return app.exec();
}
