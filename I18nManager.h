#pragma once

#include <QObject>
#include <QString>
#include <QMap>
#include <QVariantMap>

class I18nManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString currentLocale READ currentLocale NOTIFY localeChanged)
    Q_PROPERTY(QStringList availableLocales READ availableLocales CONSTANT)
public:
    explicit I18nManager(QObject *parent = nullptr);
    static I18nManager* instance();

    QString currentLocale() const { return m_currentLocale; }
    void setLocale(const QString &locale);

    QStringList availableLocales() const { 
        return QStringList() << "en" << "zh-CN" << "zh-TW" << "ja" << "ko" 
                             << "es" << "fr" << "de" << "pt" << "ru"; 
    }

    QString translate(const QString &key) const;
    QString translate(const QString &key, const QString &context) const;

    QString tr(const QString &key) { return translate(key); }
    QString trc(const QString &context, const QString &key) { return translate(key, context); }

signals:
    void localeChanged();

private:
    static I18nManager* s_instance;
    QString m_currentLocale;
    QMap<QString, QVariantMap> m_translations;

    void loadTranslations();
    void loadTranslation(const QString &locale);
};

#define I18N(key) I18nManager::instance()->translate(key)
#define I18NC(ctx, key) I18nManager::instance()->translate(key, ctx)