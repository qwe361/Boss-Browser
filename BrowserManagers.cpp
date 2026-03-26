#include "BrowserManagers.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDir>
#include <QStandardPaths>
#include <QDebug>
#include <QTimer>

CookieManager* CookieManager::s_instance = nullptr;
SitePermissionsManager* SitePermissionsManager::s_instance = nullptr;
KeyBindingsManager* KeyBindingsManager::s_instance = nullptr;
NetworkDiagnosticsManager* NetworkDiagnosticsManager::s_instance = nullptr;
PrintManager* PrintManager::s_instance = nullptr;
ContentSettingsManager* ContentSettingsManager::s_instance = nullptr;

CookieManager* CookieManager::instance()
{
    if (!s_instance)
        s_instance = new CookieManager();
    return s_instance;
}

CookieManager::CookieManager(QObject *parent) : QObject(parent)
{
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    m_cookiesPath = dataDir + "/cookies.json";
    load();
}

void CookieManager::load()
{
    QFile file(m_cookiesPath);
    if (!file.open(QIODevice::ReadOnly)) return;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (doc.isArray()) m_cookies = doc.array().toVariantList();
}

void CookieManager::save()
{
    QFile file(m_cookiesPath);
    if (!file.open(QIODevice::WriteOnly)) return;
    file.write(QJsonDocument(QJsonArray::fromVariantList(m_cookies)).toJson());
    file.close();
}

QVariantList CookieManager::getCookiesForDomain(const QString &domain)
{
    QVariantList results;
    for (const QVariant &c : m_cookies) {
        if (c.toMap().value("domain").toString().contains(domain)) {
            results.append(c);
        }
    }
    return results;
}

bool CookieManager::setCookie(const QString &domain, const QString &name, const QString &value, const QString &path, int expirationDays)
{
    qint64 expiry = expirationDays > 0 ? QDateTime::currentSecsSinceEpoch() + expirationDays * 86400 : -1;
    m_cookies.append(QVariantMap({
        {"domain", domain}, {"name", name}, {"value", value}, {"path", path}, {"expiry", expiry}, {"created", QDateTime::currentSecsSinceEpoch()}
    }));
    save();
    emit cookieChanged(domain, name);
    return true;
}

bool CookieManager::deleteCookie(const QString &domain, const QString &name)
{
    for (int i = 0; i < m_cookies.size(); ++i) {
        if (m_cookies[i].toMap().value("domain").toString() == domain && m_cookies[i].toMap().value("name").toString() == name) {
            m_cookies.removeAt(i);
            save();
            emit cookieChanged(domain, name);
            return true;
        }
    }
    return false;
}

void CookieManager::deleteAllCookies() { m_cookies.clear(); save(); }
void CookieManager::deleteExpiredCookies() { qint64 now = QDateTime::currentSecsSinceEpoch();
    for (int i = m_cookies.size() - 1; i >= 0; --i) {
        qint64 exp = m_cookies[i].toMap().value("expiry").toLongLong();
        if (exp > 0 && exp < now) m_cookies.removeAt(i);
    }
    save();
}
QVariantList CookieManager::getAllCookies() { return m_cookies; }

SitePermissionsManager* SitePermissionsManager::instance()
{
    if (!s_instance)
        s_instance = new SitePermissionsManager();
    return s_instance;
}

SitePermissionsManager::SitePermissionsManager(QObject *parent) : QObject(parent)
{
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    m_storagePath = dataDir + "/site_permissions.json";
    load();
}

void SitePermissionsManager::load()
{
    QFile file(m_storagePath);
    if (!file.open(QIODevice::ReadOnly)) return;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (doc.isObject()) {
        for (auto it = doc.object().begin(); it != doc.object().end(); ++it) {
            QJsonObject perms = it.value().toObject();
            QMap<int, int> map;
            for (auto pit = perms.begin(); pit != perms.end(); ++pit) {
                map[pit.key().toInt()] = pit.value().toInt();
            }
            m_permissions[it.key()] = map;
        }
    }
}

void SitePermissionsManager::save()
{
    QJsonObject obj;
    for (auto it = m_permissions.begin(); it != m_permissions.end(); ++it) {
        QJsonObject perms;
        for (auto pit = it.value().begin(); pit != it.value().end(); ++pit) {
            perms[QString::number(pit.key())] = pit.value();
        }
        obj[it.key()] = perms;
    }
    QFile file(m_storagePath);
    if (!file.open(QIODevice::WriteOnly)) return;
    file.write(QJsonDocument(obj).toJson());
    file.close();
}

int SitePermissionsManager::getPermission(const QString &origin, int feature)
{
    if (m_permissions.contains(origin) && m_permissions[origin].contains(feature)) {
        return m_permissions[origin][feature];
    }
    return Default;
}

void SitePermissionsManager::setPermission(const QString &origin, int feature, int permission)
{
    if (!m_permissions.contains(origin)) m_permissions[origin] = QMap<int, int>();
    m_permissions[origin][feature] = permission;
    save();
    emit permissionChanged(origin, feature);
}

void SitePermissionsManager::clearPermissions(const QString &origin) { m_permissions.remove(origin); save(); }
void SitePermissionsManager::clearAllPermissions() { m_permissions.clear(); save(); }

QVariantList SitePermissionsManager::getAllPermissions(const QString &origin)
{
    QVariantList result;
    if (m_permissions.contains(origin)) {
        for (auto it = m_permissions[origin].begin(); it != m_permissions[origin].end(); ++it) {
            result.append(QVariantMap({{"feature", it.key()}, {"permission", it.value()}, {"name", featureName(it.key())}}));
        }
    }
    return result;
}

QString SitePermissionsManager::featureName(int feature)
{
    static const char* names[] = {"Camera", "Microphone", "Notifications", "JavaScript", "Images", "Popups", "BackgroundSync", "ClipboardRead", "ClipboardWrite", "Midi", "PaymentHandler", "FileSystem", "Autoplay", "FontAccess"};
    return feature >= 0 && feature < 14 ? names[feature] : "Unknown";
}

KeyBindingsManager* KeyBindingsManager::instance()
{
    if (!s_instance)
        s_instance = new KeyBindingsManager();
    return s_instance;
}

KeyBindingsManager::KeyBindingsManager(QObject *parent) : QObject(parent)
{
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    m_storagePath = dataDir + "/keybindings.json";
    load();
    if (m_bindings.isEmpty()) resetToDefaults();
}

void KeyBindingsManager::load()
{
    QFile file(m_storagePath);
    if (!file.open(QIODevice::ReadOnly)) return;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (doc.isArray()) m_bindings = doc.array().toVariantList();
}

void KeyBindingsManager::save()
{
    QFile file(m_storagePath);
    if (!file.open(QIODevice::WriteOnly)) return;
    file.write(QJsonDocument(QJsonArray::fromVariantList(m_bindings)).toJson());
    file.close();
}

void KeyBindingsManager::addBinding(const QString &action, const QString &keySequence)
{
    for (int i = 0; i < m_bindings.size(); ++i) {
        if (m_bindings[i].toMap().value("action").toString() == action) {
            m_bindings[i] = QVariantMap({{"action", action}, {"key", keySequence}});
            save();
            emit bindingsChanged();
            return;
        }
    }
    m_bindings.append(QVariantMap({{"action", action}, {"key", keySequence}}));
    save();
    emit bindingsChanged();
}

void KeyBindingsManager::removeBinding(const QString &action)
{
    for (int i = 0; i < m_bindings.size(); ++i) {
        if (m_bindings[i].toMap().value("action").toString() == action) {
            m_bindings.removeAt(i);
            save();
            emit bindingsChanged();
            return;
        }
    }
}

QString KeyBindingsManager::getBinding(const QString &action)
{
    for (const QVariant &b : m_bindings) {
        if (b.toMap().value("action").toString() == action) return b.toMap().value("key").toString();
    }
    return QString();
}

QString KeyBindingsManager::getActionForKey(const QString &keySequence)
{
    for (const QVariant &b : m_bindings) {
        if (b.toMap().value("key").toString() == keySequence) return b.toMap().value("action").toString();
    }
    return QString();
}

void KeyBindingsManager::resetToDefaults()
{
    m_bindings = QVariantList({
        QVariantMap({{"action", "newTab"}, {"key", "Cmd+T"}}),
        QVariantMap({{"action", "closeTab"}, {"key", "Cmd+W"}}),
        QVariantMap({{"action", "newWindow"}, {"key", "Cmd+N"}}),
        QVariantMap({{"action", "openHistory"}, {"key", "Cmd+Y"}}),
        QVariantMap({{"action", "openBookmarks"}, {"key", "Cmd+Shift+B"}}),
        QVariantMap({{"action", "openDownloads"}, {"key", "Cmd+Shift+J"}}),
        QVariantMap({{"action", "openSettings"}, {"key", "Cmd+,"}}),
        QVariantMap({{"action", "toggleDevTools"}, {"key", "Cmd+Alt+I"}}),
        QVariantMap({{"action", "reload"}, {"key", "Cmd+R"}}),
        QVariantMap({{"action", "forceReload"}, {"key", "Cmd+Shift+R"}}),
        QVariantMap({{"action", "zoomIn"}, {"key", "Cmd+="}}),
        QVariantMap({{"action", "zoomOut"}, {"key", "Cmd+-"}}),
        QVariantMap({{"action", "zoomReset"}, {"key", "Cmd+0"}}),
    });
    save();
    emit bindingsChanged();
}

NetworkDiagnosticsManager* NetworkDiagnosticsManager::instance()
{
    if (!s_instance)
        s_instance = new NetworkDiagnosticsManager();
    return s_instance;
}

NetworkDiagnosticsManager::NetworkDiagnosticsManager(QObject *parent) : QObject(parent)
{
    m_networkStatus = "online";
    m_connectionType = "wifi";
    m_monitorTimer = new QTimer(this);
}

void NetworkDiagnosticsManager::startMonitoring()
{
    m_networkStatus = "online";
    emit networkStatusChanged();
}

void NetworkDiagnosticsManager::stopMonitoring() { m_monitorTimer->stop(); }
void NetworkDiagnosticsManager::checkLatency(const QString &host) { Q_UNUSED(host); m_latency = 45; emit latencyChanged(); }
QVariantMap NetworkDiagnosticsManager::getNetworkInfo() { return QVariantMap({{"status", m_networkStatus}, {"type", m_connectionType}, {"latency", m_latency}}); }

PrintManager* PrintManager::instance()
{
    if (!s_instance)
        s_instance = new PrintManager();
    return s_instance;
}

PrintManager::PrintManager(QObject *parent) : QObject(parent)
{
    refreshPrinters();
}

void PrintManager::refreshPrinters()
{
    m_printers = QVariantList({QVariantMap({{"name", "Default"}}), QVariantMap({{"name", "PDF"}})});
    m_defaultPrinter = "Default";
    emit printersChanged();
}

bool PrintManager::print(const QString &url, const QString &printerName) { Q_UNUSED(url); Q_UNUSED(printerName); emit printCompleted(true); return true; }
bool PrintManager::printToPdf(const QString &outputPath, const QString &url) { Q_UNUSED(outputPath); Q_UNUSED(url); emit printCompleted(true); return true; }

ContentSettingsManager* ContentSettingsManager::instance()
{
    if (!s_instance)
        s_instance = new ContentSettingsManager();
    return s_instance;
}

ContentSettingsManager::ContentSettingsManager(QObject *parent) : QObject(parent)
{
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    m_storagePath = dataDir + "/content_settings.json";
    load();
}

void ContentSettingsManager::load()
{
    QFile file(m_storagePath);
    if (!file.open(QIODevice::ReadOnly)) return;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (doc.isObject()) {
        for (auto it = doc.object().begin(); it != doc.object().end(); ++it) {
            m_contentSettings[it.key()] = it.value().toObject().toVariantMap();
        }
    }
}

void ContentSettingsManager::save()
{
    QJsonObject obj;
    for (auto it = m_contentSettings.begin(); it != m_contentSettings.end(); ++it) {
        obj[it.key()] = QJsonObject::fromVariantMap(it.value());
    }
    QFile file(m_storagePath);
    if (!file.open(QIODevice::WriteOnly)) return;
    file.write(QJsonDocument(obj).toJson());
    file.close();
}

bool ContentSettingsManager::isJavaScriptEnabled(const QString &origin)
{
    return m_contentSettings.value(origin).value("javascript").toBool(true);
}
bool ContentSettingsManager::areImagesEnabled(const QString &origin) { return m_contentSettings.value(origin).value("images").toBool(true); }
bool ContentSettingsManager::areCookiesEnabled(const QString &origin) { return m_contentSettings.value(origin).value("cookies").toBool(true); }
bool ContentSettingsManager::isPopupsEnabled(const QString &origin) { return m_contentSettings.value(origin).value("popups").toBool(false); }
bool ContentSettingsManager::isBackgroundSyncEnabled(const QString &origin) { return m_contentSettings.value(origin).value("backgroundSync").toBool(true); }

void ContentSettingsManager::setJavaScriptEnabled(const QString &origin, bool enabled) { if (!m_contentSettings.contains(origin)) m_contentSettings[origin] = QVariantMap(); m_contentSettings[origin]["javascript"] = enabled; save(); emit settingsChanged(origin); }
void ContentSettingsManager::setImagesEnabled(const QString &origin, bool enabled) { if (!m_contentSettings.contains(origin)) m_contentSettings[origin] = QVariantMap(); m_contentSettings[origin]["images"] = enabled; save(); emit settingsChanged(origin); }
void ContentSettingsManager::setCookiesEnabled(const QString &origin, bool enabled) { if (!m_contentSettings.contains(origin)) m_contentSettings[origin] = QVariantMap(); m_contentSettings[origin]["cookies"] = enabled; save(); emit settingsChanged(origin); }
void ContentSettingsManager::setPopupsEnabled(const QString &origin, bool enabled) { if (!m_contentSettings.contains(origin)) m_contentSettings[origin] = QVariantMap(); m_contentSettings[origin]["popups"] = enabled; save(); emit settingsChanged(origin); }
void ContentSettingsManager::setBackgroundSyncEnabled(const QString &origin, bool enabled) { if (!m_contentSettings.contains(origin)) m_contentSettings[origin] = QVariantMap(); m_contentSettings[origin]["backgroundSync"] = enabled; save(); emit settingsChanged(origin); }

void ContentSettingsManager::clearSettings(const QString &origin) { m_contentSettings.remove(origin); save(); emit settingsChanged(origin); }
QVariantMap ContentSettingsManager::getSettings(const QString &origin) { return m_contentSettings.value(origin); }