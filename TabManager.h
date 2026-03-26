#pragma once

#include <QObject>
#include <QVariantList>
#include <QString>
#include <QMap>
#include <QJsonObject>

#if defined(HAVE_CEF)
#include <include/cef_browser.h>
#include <include/cef_client.h>
#endif

class TabManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList tabs READ tabs NOTIFY tabsChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentIndexChanged)
public:
    explicit TabManager(QObject *parent = nullptr);
    static TabManager* instance();

    Q_INVOKABLE int createTab(const QString &url = "about:blank");
    Q_INVOKABLE void closeTab(int index);
    Q_INVOKABLE void setCurrentTab(int index);
    Q_INVOKABLE void navigate(int index, const QString &url);
    Q_INVOKABLE void goBack(int index);
    Q_INVOKABLE void goForward(int index);

    int currentIndex() const { return m_currentIndex; }
    QVariantList tabs() const;

    void* getWindowHandle(int index);

signals:
    void tabsChanged();
    void currentIndexChanged();
    void titleChanged(int index, const QString &title);
    void urlChanged(int index, const QString &url);
    void loadStateChanged(int index, bool isLoading);

#if defined(HAVE_CEF)
    CefRefPtr<CefBrowser> getBrowser(int index);
#endif

private:
    static TabManager* s_instance;
    int m_currentIndex = 0;
    QList<int> m_tabIds;
    QMap<int, void*> m_windowHandles;

#if defined(HAVE_CEF)
    QMap<int, CefRefPtr<CefBrowser>> m_browsers;
#endif

    int generateTabId();
};

#if defined(HAVE_CEF)
class TabBrowserDelegate;
#endif