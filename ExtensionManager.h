#pragma once

#include <QObject>
#include <QVariantList>
#include <QJsonObject>

class ExtensionManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList extensions READ extensions NOTIFY extensionsChanged)
public:
    explicit ExtensionManager(QObject *parent = nullptr);
    static ExtensionManager* instance();

    Q_INVOKABLE bool loadUnpackedExtension(const QString &path);
    Q_INVOKABLE void sendMessageToExtension(const QString &extensionId, const QJsonObject &message);
    Q_INVOKABLE bool setExtensionEnabled(const QString &extensionId, bool enabled);
    Q_INVOKABLE bool unloadExtension(const QString &extensionId);

    QVariantList extensions() const { return m_extensions; }

signals:
    void extensionsChanged();
    void messageReceivedFromExtension(const QString &extensionId, const QJsonObject &message);

private:
    static ExtensionManager* s_instance;
    QVariantList m_extensions;
};
