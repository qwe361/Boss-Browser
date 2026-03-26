#include "ExtensionManager.h"
#include "CEFBridge.h"
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

ExtensionManager* ExtensionManager::s_instance = nullptr;

ExtensionManager::ExtensionManager(QObject *parent)
    : QObject(parent)
{
}

ExtensionManager* ExtensionManager::instance()
{
    if (!s_instance)
        s_instance = new ExtensionManager();
    return s_instance;
}

static int manifestVersion(const QJsonObject &manifest)
{
    return manifest.value("manifest_version").toInt(2);
}

static bool validatePermissions(const QJsonObject &permissions, const QStringList &allowedPermissions)
{
    for (const QString &perm : permissions.toStringList()) {
        if (!allowedPermissions.contains(perm) && !perm.startsWith("http") && !perm.startsWith("https")) {
            return false;
        }
    }
    return true;
}

bool ExtensionManager::loadUnpackedExtension(const QString &path)
{
    QDir dir(path);
    if (!dir.exists()) {
        qWarning() << "Extension path does not exist:" << path;
        return false;
    }

    QFile manifestFile(dir.filePath("manifest.json"));
    if (!manifestFile.open(QIODevice::ReadOnly)) {
        qWarning() << "Cannot open manifest.json in" << path;
        return false;
    }

    const QByteArray data = manifestFile.readAll();
    manifestFile.close();

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "Invalid manifest.json:" << err.errorString();
        return false;
    }

    QJsonObject manifest = doc.object();
    int mv = manifestVersion(manifest);
    
    if (mv != 2 && mv != 3) {
        qWarning() << "Unsupported manifest version:" << mv;
        return false;
    }

    QStringList allowedPerms = {
        "alarms", "contextMenus", "cookies", "downloads", "history",
        "idle", "notifications", "storage", "tabs", "webNavigation",
        "webRequest", "scripting", "sidePanel", "declarativeNetRequest"
    };

    QJsonObject perms = manifest.value("permissions").toObject();
    if (!validatePermissions(perms, allowedPerms)) {
        qWarning() << "Extension requests disallowed permissions";
    }

    if (mv == 3) {
        if (manifest.contains("host_permissions")) {
            QJsonObject hostPerms = manifest.value("host_permissions").toObject();
            if (!validatePermissions(hostPerms, {})) {
                qWarning() << "Extension requests disallowed host permissions";
            }
        }
    }

    QString extId = manifest.value("name").replace(" ", "_").toString().toLower() + "@local";
    
    if (manifest.contains("key")) {
        QString key = manifest.value("key").toString();
        extId = QString::fromUtf8(QByteArray::fromBase64(key.toUtf8())).mid(0, 32);
    }

    QVariantMap item;
    item["id"] = extId;
    item["name"] = manifest.value("name").toString();
    item["version"] = manifest.value("version").toString();
    item["path"] = path;
    item["manifest_version"] = mv;
    item["manifest"] = manifest.toVariantMap();
    item["enabled"] = true;

    m_extensions.append(QVariant::fromValue(item));
    emit extensionsChanged();
    qDebug() << "Loaded extension:" << item["name"].toString() 
             << "MV" << mv << "id:" << extId;

    if (manifest.contains("background") && manifest["background"].isObject()) {
        QJsonObject bg = manifest["background"].toObject();
        if (mv == 3 && bg.contains("service_worker")) {
            qDebug() << "  - MV3 service worker:" << bg["service_worker"].toString();
            item["background_type"] = "service_worker";
        } else if (bg.contains("scripts")) {
            qDebug() << "  - MV2 background scripts:" << bg["scripts"].toArray();
            item["background_type"] = "script";
        }
    }

    if (manifest.contains("content_scripts")) {
        qDebug() << "  - Has content scripts";
        item["content_scripts"] = true;
    }

    if (manifest.contains("action")) {
        qDebug() << "  - Has browser action";
        item["has_action"] = true;
    }

    if (manifest.contains("options_page")) {
        qDebug() << "  - Has options page:" << manifest["options_page"].toString();
    }

    if (manifest.contains("side_panel")) {
        qDebug() << "  - Has side panel";
    }

    if (manifest.contains("declarative_net_request")) {
        qDebug() << "  - Uses declarativeNetRequest (MV3 blocking)";
    }

    return true;
}

void ExtensionManager::sendMessageToExtension(const QString &extensionId, const QJsonObject &message)
{
    qDebug() << "ExtensionManager: sending message to" << extensionId;

#if defined(HAVE_CEF)
    CEFBridge::instance()->sendMessageToExtension(extensionId, message);
#endif

    emit messageReceivedFromExtension(extensionId, message);
}

bool ExtensionManager::setExtensionEnabled(const QString &extensionId, bool enabled)
{
    for (int i = 0; i < m_extensions.size(); ++i) {
        QVariantMap ext = m_extensions[i].toMap();
        if (ext.value("id").toString() == extensionId) {
            ext["enabled"] = enabled;
            m_extensions[i] = QVariant::fromValue(ext);
            emit extensionsChanged();
            return true;
        }
    }
    return false;
}

bool ExtensionManager::unloadExtension(const QString &extensionId)
{
    for (int i = 0; i < m_extensions.size(); ++i) {
        QVariantMap ext = m_extensions[i].toMap();
        if (ext.value("id").toString() == extensionId) {
            m_extensions.removeAt(i);
            emit extensionsChanged();
            return true;
        }
    }
    return false;
}
