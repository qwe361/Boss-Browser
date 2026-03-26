#include "I18nManager.h"
#include <QLocale>
#include <QDebug>

I18nManager* I18nManager::s_instance = nullptr;

I18nManager* I18nManager::instance()
{
    if (!s_instance)
        s_instance = new I18nManager();
    return s_instance;
}

I18nManager::I18nManager(QObject *parent)
    : QObject(parent)
{
    QString systemLocale = QLocale::system().name();
    if (systemLocale.startsWith("zh"))
        m_currentLocale = systemLocale.contains("TW") || systemLocale.contains("HK") ? "zh-TW" : "zh-CN";
    else if (systemLocale.startsWith("ja"))
        m_currentLocale = "ja";
    else if (systemLocale.startsWith("ko"))
        m_currentLocale = "ko";
    else if (systemLocale.startsWith("es"))
        m_currentLocale = "es";
    else if (systemLocale.startsWith("fr"))
        m_currentLocale = "fr";
    else if (systemLocale.startsWith("de"))
        m_currentLocale = "de";
    else if (systemLocale.startsWith("pt"))
        m_currentLocale = "pt";
    else if (systemLocale.startsWith("ru"))
        m_currentLocale = "ru";
    else
        m_currentLocale = "en";

    loadTranslations();
}

void I18nManager::loadTranslations()
{
    QVariantMap en = {
        {"app.name", "SleekBrowser"},
        {"app.newTab", "New Tab"},
        {"app.settings", "Settings"},
        {"nav.go", "Go"},
        {"nav.back", "Back"},
        {"nav.forward", "Forward"},
        {"nav.reload", "Reload"},
        {"nav.home", "Home"},
        {"menu.file", "File"},
        {"menu.edit", "Edit"},
        {"menu.view", "View"},
        {"menu.history", "History"},
        {"menu.bookmarks", "Bookmarks"},
        {"menu.tools", "Tools"},
        {"menu.help", "Help"},
        {"menu.newTab", "New Tab"},
        {"menu.newWindow", "New Window"},
        {"menu.closeTab", "Close Tab"},
        {"menu.savePage", "Save Page As..."},
        {"menu.exit", "Exit"},
        {"menu.cut", "Cut"},
        {"menu.copy", "Copy"},
        {"menu.paste", "Paste"},
        {"menu.selectAll", "Select All"},
        {"menu.reload", "Reload"},
        {"menu.forceReload", "Force Reload"},
        {"menu.toggleDevTools", "Toggle Developer Tools"},
        {"menu.fullscreen", "Toggle Full Screen"},
        {"menu.zoomIn", "Zoom In"},
        {"menu.zoomOut", "Zoom Out"},
        {"menu.resetZoom", "Reset Zoom"},
        {"menu.showBookmarks", "Show Bookmarks"},
        {"menu.showDownloads", "Show Downloads"},
        {"menu.clearHistory", "Clear History"},
        {"menu.preferences", "Preferences"},
        {"menu.about", "About SleekBrowser"},
        {"settings.title", "Settings"},
        {"settings.general", "General"},
        {"settings.appearance", "Appearance"},
        {"settings.privacy", "Privacy"},
        {"settings.security", "Security"},
        {"settings.advanced", "Advanced"},
        {"settings.startup", "On Startup"},
        {"settings.homepage", "Homepage"},
        {"settings.search", "Search Engine"},
        {"settings.theme", "Theme"},
        {"settings.darkMode", "Dark Mode"},
        {"settings.javascript", "JavaScript"},
        {"settings.images", "Load Images"},
        {"settings.cookies", "Cookies"},
        {"settings.doNotTrack", "Do Not Track"},
        {"settings.safeBrowsing", "Safe Browsing"},
        {"bookmarks.title", "Bookmarks"},
        {"bookmarks.add", "Add Bookmark"},
        {"bookmarks.remove", "Remove Bookmark"},
        {"bookmarks.manager", "Bookmark Manager"},
        {"history.title", "History"},
        {"history.clear", "Clear History"},
        {"history.today", "Today"},
        {"history.yesterday", "Yesterday"},
        {"history.week", "This Week"},
        {"history.month", "This Month"},
        {"downloads.title", "Downloads"},
        {"downloads.clear", "Clear Downloads"},
        {"extensions.title", "Extensions"},
        {"extensions.enable", "Enable"},
        {"extensions.disable", "Disable"},
        {"extensions.remove", "Remove"},
        {"extensions.settings", "Extension Settings"},
    };

    QVariantMap zhCN = {
        {"app.name", "SleekBrowser"},
        {"app.newTab", "新建标签页"},
        {"app.settings", "设置"},
        {"nav.go", "转到"},
        {"nav.back", "后退"},
        {"nav.forward", "前进"},
        {"nav.reload", "刷新"},
        {"nav.home", "主页"},
    };

    QVariantMap zhTW = {
        {"app.name", "SleekBrowser"},
        {"app.newTab", "新增標籤"},
        {"app.settings", "設定"},
        {"nav.go", "前往"},
        {"nav.back", "上一頁"},
        {"nav.forward", "下一頁"},
        {"nav.reload", "重新整理"},
        {"nav.home", "首頁"},
    };

    QVariantMap ja = {
        {"app.name", "SleekBrowser"},
        {"app.newTab", "新しいタブ"},
        {"app.settings", "設定"},
        {"nav.go", "移動"},
        {"nav.back", "戻る"},
        {"nav.forward", "進む"},
        {"nav.reload", "更新"},
        {"nav.home", "ホーム"},
    };

    m_translations["en"] = en;
    m_translations["zh-CN"] = zhCN;
    m_translations["zh-TW"] = zhTW;
    m_translations["ja"] = ja;
}

void I18nManager::setLocale(const QString &locale)
{
    if (m_currentLocale != locale) {
        m_currentLocale = locale;
        emit localeChanged();
    }
}

QString I18nManager::translate(const QString &key) const
{
    if (m_translations.contains(m_currentLocale)) {
        const QVariantMap &trans = m_translations[m_currentLocale];
        if (trans.contains(key))
            return trans[key].toString();
    }

    if (m_translations.contains("en")) {
        const QVariantMap &trans = m_translations["en"];
        if (trans.contains(key))
            return trans[key].toString();
    }

    return key;
}

QString I18nManager::translate(const QString &key, const QString &context) const
{
    QString fullKey = context + "." + key;
    return translate(fullKey);
}