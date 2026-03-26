#include "TabManager.h"
#include "CEFBridge.h"
#include <QDebug>
#include <QJsonObject>

#if defined(HAVE_CEF)
#include <include/cef_browser.h>
#include <include/cef_browser_host.h>
#include <include/cef_frame.h>
#include <include/cef_load_handler.h>
#include <include/cef_life_span_handler.h>
#include <include/cef_client.h>
#endif

TabManager* TabManager::s_instance = nullptr;

TabManager* TabManager::instance()
{
    if (!s_instance)
        s_instance = new TabManager();
    return s_instance;
}

TabManager::TabManager(QObject *parent)
    : QObject(parent)
{
}

int TabManager::generateTabId()
{
    static int nextId = 1;
    return nextId++;
}

#if defined(HAVE_CEF)

class TabBrowserDelegate : public CefClient,
                           public CefLifeSpanHandler,
                           public CefLoadHandler,
                           public CefDisplayHandler {
public:
    explicit TabBrowserDelegate(int tabId, TabManager* manager)
        : m_tabId(tabId), m_manager(manager) {}

    CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override { return this; }
    CefRefPtr<CefLoadHandler> GetLoadHandler() override { return this; }
    CefRefPtr<CefDisplayHandler> GetDisplayHandler() override { return this; }

    void OnLoadStart(CefRefPtr<CefBrowser> browser,
                     CefRefPtr<CefFrame> frame,
                     CefLoadHandler::TransitionType transition_type) override {
        Q_UNUSED(browser);
        Q_UNUSED(transition_type);
        QString url = QString::fromStdString(frame->GetURL().ToString());
        emit m_manager->loadStateChanged(m_tabId, true);
        qDebug() << "Tab" << m_tabId << "load start:" << url;
    }

    void OnLoadEnd(CefRefPtr<CefBrowser> browser,
                   CefRefPtr<CefFrame> frame,
                   int httpStatusCode) override {
        Q_UNUSED(browser);
        Q_UNUSED(httpStatusCode);
        QString url = QString::fromStdString(frame->GetURL().ToString());
        emit m_manager->loadStateChanged(m_tabId, false);
        emit m_manager->urlChanged(m_tabId, url);
        qDebug() << "Tab" << m_tabId << "load end:" << url;
    }

    void OnLoadError(CefRefPtr<CefBrowser> browser,
                     CefRefPtr<CefFrame> frame,
                     CefLoadHandler::ErrorCode errorCode,
                     const CefString& errorText,
                     const CefString& failedUrl) override {
        Q_UNUSED(browser);
        qDebug() << "Tab" << m_tabId << "load error:" << errorCode 
                 << errorText.ToString().c_str();
    }

    void OnTitleChange(CefRefPtr<CefBrowser> browser,
                       const CefString& title) override {
        QString titleStr = QString::fromStdString(title.ToString());
        emit m_manager->titleChanged(m_tabId, titleStr);
    }

    void OnAfterCreated(CefRefPtr<CefBrowser> browser) override {
        qDebug() << "Tab" << m_tabId << "browser created";
    }

    bool OnBeforePopup(CefRefPtr<CefBrowser> browser,
                       CefRefPtr<CefFrame> frame,
                       const CefString& target_url,
                       const CefString& target_frame_name,
                       CefLifeSpanHandler::WindowOpenDisposition target_disposition,
                       bool user_gesture,
                       const CefPopupFeatures& popupFeatures,
                       CefWindowInfo& windowInfo,
                       CefRefPtr<CefClient>& client,
                       CefBrowserSettings& settings,
                       CefRefPtr<CefDictionaryValue>& extra_info,
                       bool* no_javascript_access) override {
        if (target_disposition == WOD_NEW_FOREGROUND_TAB ||
            target_disposition == WOD_NEW_BACKGROUND_TAB ||
            target_disposition == WOD_NEW_WINDOW) {
            QString url = QString::fromStdString(target_url.ToString());
            emit m_manager->loadStateChanged(m_tabId, true);
            m_manager->createTab(url);
            return true;
        }
        return false;
    }

    void OnBeforeClose(CefRefPtr<CefBrowser> browser) override {
        qDebug() << "Tab" << m_tabId << "closing";
    }

private:
    int m_tabId;
    TabManager* m_manager;
    IMPLEMENT_REFCOUNTING(TabBrowserDelegate);
};

#endif

int TabManager::createTab(const QString &url)
{
    int tabId = generateTabId();
    m_tabIds.append(tabId);
    qDebug() << "Creating tab" << tabId << "with URL:" << url;

#if defined(HAVE_CEF)
    CefWindowInfo window_info;
    window_info.SetAsChild(nullptr, {0, 0, 800, 600});

    CefBrowserSettings browser_settings;
    browser_settings.windowless_frame_rate = 60;

    CefRefPtr<CefClient> client = new TabBrowserDelegate(tabId, this);
    CefRefPtr<CefBrowser> browser = CefBrowserHost::CreateBrowserSync(
        window_info, client, url.toStdString(), browser_settings, nullptr, nullptr);

    m_browsers[tabId] = browser;
#endif

    emit tabsChanged();
    return tabId;
}

void TabManager::closeTab(int index)
{
    if (index < 0 || index >= m_tabIds.size())
        return;

    int tabId = m_tabIds[index];
    m_tabIds.removeAt(index);
    m_windowHandles.remove(tabId);

#if defined(HAVE_CEF)
    if (m_browsers.contains(tabId)) {
        CefRefPtr<CefBrowser> browser = m_browsers[tabId];
        if (browser) {
            browser->GetHost()->CloseBrowser(true);
        }
        m_browsers.remove(tabId);
    }
#endif

    if (m_currentIndex >= m_tabIds.size())
        m_currentIndex = m_tabIds.size() - 1;
    if (m_currentIndex < 0)
        m_currentIndex = 0;

    emit tabsChanged();
    emit currentIndexChanged();
}

void TabManager::setCurrentTab(int index)
{
    if (index >= 0 && index < m_tabIds.size() && m_currentIndex != index) {
        m_currentIndex = index;
        emit currentIndexChanged();
    }
}

void TabManager::navigate(int index, const QString &url)
{
    if (index < 0 || index >= m_tabIds.size())
        return;

    int tabId = m_tabIds[index];
    qDebug() << "Tab" << tabId << "navigate to:" << url;

#if defined(HAVE_CEF)
    if (m_browsers.contains(tabId)) {
        CefRefPtr<CefBrowser> browser = m_browsers[tabId];
        if (browser && browser->GetMainFrame()) {
            browser->GetMainFrame()->LoadURL(url.toStdString());
        }
    }
#endif
}

void TabManager::goBack(int index)
{
    if (index < 0 || index >= m_tabIds.size())
        return;

    int tabId = m_tabIds[index];
#if defined(HAVE_CEF)
    if (m_browsers.contains(tabId)) {
        CefRefPtr<CefBrowser> browser = m_browsers[tabId];
        if (browser && browser->CanGoBack()) {
            browser->GoBack();
        }
    }
#endif
}

void TabManager::goForward(int index)
{
    if (index < 0 || index >= m_tabIds.size())
        return;

    int tabId = m_tabIds[index];
#if defined(HAVE_CEF)
    if (m_browsers.contains(tabId)) {
        CefRefPtr<CefBrowser> browser = m_browsers[tabId];
        if (browser && browser->CanGoForward()) {
            browser->GoForward();
        }
    }
#endif
}

QVariantList TabManager::tabs() const
{
    QVariantList list;
    for (int i = 0; i < m_tabIds.size(); ++i) {
        QVariantMap tab;
        tab["id"] = m_tabIds[i];
        tab["index"] = i;
        tab["title"] = QString("Tab %1").arg(i + 1);
        list.append(tab);
    }
    return list;
}

void* TabManager::getWindowHandle(int index)
{
    if (index >= 0 && index < m_tabIds.size()) {
        int tabId = m_tabIds[index];
        return m_windowHandles.value(tabId, nullptr);
    }
    return nullptr;
}

#if defined(HAVE_CEF)
CefRefPtr<CefBrowser> TabManager::getBrowser(int index)
{
    if (index >= 0 && index < m_tabIds.size()) {
        int tabId = m_tabIds[index];
        return m_browsers.value(tabId, nullptr);
    }
    return nullptr;
}
#endif