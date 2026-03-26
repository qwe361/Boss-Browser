#pragma once

#include <QString>
#include <QJsonObject>
#include <QCoreApplication>

#if defined(HAVE_CEF)
#include <include/cef_app.h>
#include <include/cef_client.h>
#include <include/cef_browser.h>
#include <include/cef_frame.h>
#include <include/cef_runtime.h>
#include <include/cef_request.h>
#include <include/cef_resource_handler.h>
#endif

// CEFBridge: 桥接层，负责初始化 CEF、创建浏览器实例并提供导航接口。
// 当在 CMake 中开启 CEF 并提供 CEF_ROOT 时，会启用 HAVE_CEF 条件编译，
// 使用真实 CEF API；否则仍为可运行的 stub。

class CEFBridge {
public:
    static CEFBridge* instance();
    bool initialize();
    void createBrowserForWindow(void* nativeWindowHandle);
    void navigate(const QString &url);
    void sendMessageToExtension(const QString &extensionId, const QJsonObject &message);

    void executeScript(const QString &script);

#if defined(HAVE_CEF)
    class Impl;
    class CefDelegate;
    Impl* m_impl = nullptr;
#endif

private:
    CEFBridge();
    ~CEFBridge();
    static CEFBridge* s_instance;
};
