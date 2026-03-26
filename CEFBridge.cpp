#include "CEFBridge.h"
#include <QDebug>
#include <QJsonObject>
#include <QJsonDocument>
#include <QUuid>

#if defined(HAVE_CEF)
#include <include/cef_command_line.h>
#include <include/cef_scheme.h>
#endif


CEFBridge* CEFBridge::s_instance = nullptr;

CEFBridge* CEFBridge::instance()
{
    if (!s_instance)
        s_instance = new CEFBridge();
    return s_instance;
}

CEFBridge::CEFBridge()
{
}

CEFBridge::~CEFBridge()
{
#if defined(HAVE_CEF)
    if (m_impl) {
        delete m_impl;
        m_impl = nullptr;
    }
#endif
}

#if defined(HAVE_CEF)

class CEFBridge::Impl {
public:
    CefRefPtr<CefBrowser> browser;
    CefRefPtr<CefClient> client;

    Impl() : client(new CefDelegate()) {}
};

class CEFBridge::CefDelegate : public CefClient,
                                public CefLifeSpanHandler,
                                public CefLoadHandler {
public:
    CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override { return this; }
    CefRefPtr<CefLoadHandler> GetLoadHandler() override { return this; }

    void OnLoadStart(CefRefPtr<CefBrowser> browser,
                     CefRefPtr<CefFrame> frame,
                     CefLoadHandler::TransitionType transition_type) override {
        qDebug() << "CEF: Load started" << frame->GetURL().ToString().c_str();
    }

    void OnLoadEnd(CefRefPtr<CefBrowser> browser,
                   CefRefPtr<CefFrame> frame,
                   int httpStatusCode) override {
        qDebug() << "CEF: Load ended" << frame->GetURL().ToString().c_str();
    }

    void OnLoadError(CefRefPtr<CefBrowser> browser,
                     CefRefPtr<CefFrame> frame,
                     ErrorCode errorCode,
                     const CefString& errorText,
                     const CefString& failedUrl) override {
        qDebug() << "CEF: Load error" << errorCode << errorText.ToString().c_str();
    }

    void OnAfterCreated(CefRefPtr<CefBrowser> browser) override {
        qDebug() << "CEF: Browser created";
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
        return false;
    }

    void OnBeforeClose(CefRefPtr<CefBrowser> browser) override {
        qDebug() << "CEF: Browser closing";
    }

private:
    IMPLEMENT_REFCOUNTING(CefDelegate);
};

static QString serializeJson(const QJsonObject &obj)
{
    QByteArray bytes = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    return QString::fromUtf8(bytes);
}

bool CEFBridge::initialize()
{
    qDebug() << "CEFBridge: initializing CEF (HAVE_CEF enabled).";

    CefMainArgs main_args;
    CefSettings settings;
    settings.no_sandbox = false;
    settings.multi_threaded_message_loop = false;
    settings.command_line_disabled = false;

    CefRefPtr<CefApp> app;
    if (!CefInitialize(main_args, settings, app.get(), nullptr)) {
        qCritical() << "CEFBridge: CEF initialization failed!";
        return false;
    }

    m_impl = new Impl();
    qDebug() << "CEFBridge: CEF initialized successfully.";
    return true;
}

void CEFBridge::createBrowserForWindow(void* nativeWindowHandle)
{
    qDebug() << "CEFBridge: createBrowserForWindow(), native handle:" << nativeWindowHandle;

    CefWindowInfo window_info;
#if defined(__APPLE__)
    NSView* nsView = reinterpret_cast<NSView*>(nativeWindowHandle);
    window_info.SetAsChild(nsView, {0, 0, 800, 600});
#else
    window_info.SetAsChild(reinterpret_cast<HWND>(nativeWindowHandle), {0, 0, 800, 600});
#endif

    CefBrowserSettings browser_settings;
    browser_settings.windowless_frame_rate = 60;

    CefRefPtr<CefClient> client = m_impl->client;
    m_impl->browser = CefBrowserHost::CreateBrowserSync(
        window_info, client, "about:blank", browser_settings, nullptr, nullptr);

    qDebug() << "CEFBridge: Browser created, instance:" << m_impl->browser.get();
}

void CEFBridge::navigate(const QString &url)
{
    qDebug() << "CEFBridge: navigate to" << url;
    if (m_impl && m_impl->browser) {
        m_impl->browser->GetMainFrame()->LoadURL(url.toStdString());
    } else {
        qWarning() << "CEFBridge: No browser instance available";
    }
}

void CEFBridge::sendMessageToExtension(const QString &extensionId, const QJsonObject &message)
{
    qDebug() << "CEFBridge: sendMessageToExtension" << extensionId << message;

    if (!m_impl || !m_impl->browser) {
        qWarning() << "CEFBridge: No browser instance for sending message";
        return;
    }

    QJsonObject wrapped;
    wrapped["__sleek_ext_id"] = extensionId;
    wrapped["__sleek_message"] = message;

    QString script = QString(
        "(function() {"
        "  const event = new CustomEvent('__sleek_ext_message', {"
        "    detail: %1"
        "  });"
        "  window.dispatchEvent(event);"
        "})();"
    ).arg(serializeJson(wrapped));

    m_impl->browser->GetMainFrame()->ExecuteJavaScript(
        script.toStdString(),
        m_impl->browser->GetMainFrame()->GetURL(),
        0);

    qDebug() << "CEFBridge: Message injected to page via JS";
}

void CEFBridge::executeScript(const QString &script)
{
    qDebug() << "CEFBridge: executeScript";
    if (m_impl && m_impl->browser) {
        m_impl->browser->GetMainFrame()->ExecuteJavaScript(
            script.toStdString(),
            m_impl->browser->GetMainFrame()->GetURL(),
            0);
    }
}

#else // stub implementation

bool CEFBridge::initialize()
{
    qDebug() << "CEFBridge: initialize() called (stub).";
    return true;
}

void CEFBridge::createBrowserForWindow(void* nativeWindowHandle)
{
    qDebug() << "CEFBridge: createBrowserForWindow() (stub), native handle:" << nativeWindowHandle;
}

void CEFBridge::navigate(const QString &url)
{
    qDebug() << "CEFBridge: navigate to" << url;
}

void CEFBridge::sendMessageToExtension(const QString &extensionId, const QJsonObject &message)
{
    Q_UNUSED(extensionId)
    Q_UNUSED(message)
    qDebug() << "CEFBridge: sendMessageToExtension (stub)" << extensionId << message;
}

void CEFBridge::executeScript(const QString &script)
{
    Q_UNUSED(script)
    qDebug() << "CEFBridge: executeScript (stub)";
}

#endif
