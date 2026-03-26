#pragma once

#include <QObject>
#include <QString>
#include <QList>
#include <QMap>
#include <QVariantMap>

class PasswordManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool passwordManagerEnabled READ passwordManagerEnabled WRITE setPasswordManagerEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool autofillEnabled READ autofillEnabled WRITE setAutofillEnabled NOTIFY settingsChanged)
public:
    explicit PasswordManager(QObject *parent = nullptr);
    static PasswordManager* instance();

    bool passwordManagerEnabled() const { return m_enabled; }
    void setPasswordManagerEnabled(bool v) { m_enabled = v; save(); emit settingsChanged(); }

    bool autofillEnabled() const { return m_autofill; }
    void setAutofillEnabled(bool v) { m_autofill = v; save(); emit settingsChanged(); }

    Q_INVOKABLE bool savePassword(const QString &origin, const QString &username, const QString &password);
    Q_INVOKABLE QVariantList getPasswordsForOrigin(const QString &origin);
    Q_INVOKABLE bool updatePassword(const QString &origin, const QString &username, const QString &newPassword);
    Q_INVOKABLE bool deletePassword(const QString &origin, const QString &username);
    Q_INVOKABLE void clearAllPasswords();

    Q_INVOKABLE QVariantList searchPasswords(const QString &query);

    void setAutofillData(const QString &origin, const QString &username, const QString &password);
    bool hasAutofillData(const QString &origin);

signals:
    void settingsChanged();

private:
    static PasswordManager* s_instance;
    bool m_enabled = true;
    bool m_autofill = true;
    QString m_storagePath;
    QList<QVariantMap> m_passwords;
    QMap<QString, QVariantMap> m_autofillCache;

    void load();
    void save();
    int findPassword(const QString &origin, const QString &username);
};

class FormFillManager : public QObject {
    Q_OBJECT
public:
    explicit FormFillManager(QObject *parent = nullptr);
    static FormFillManager* instance();

    Q_INVOKABLE void saveFormData(const QString &origin, const QVariantMap &formData);
    Q_INVOKABLE QVariantList getFormSuggestions(const QString &origin, const QString &fieldName);
    Q_INVOKABLE void clearFormData(const QString &origin);

signals:
    void formDataSaved(const QString &origin);

private:
    static FormFillManager* s_instance;
    QMap<QString, QList<QVariantMap>> m_formData;
};