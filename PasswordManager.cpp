#include "PasswordManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDir>
#include <QStandardPaths>
#include <QDebug>

PasswordManager* PasswordManager::s_instance = nullptr;
FormFillManager* FormFillManager::s_instance = nullptr;

PasswordManager* PasswordManager::instance()
{
    if (!s_instance)
        s_instance = new PasswordManager();
    return s_instance;
}

PasswordManager::PasswordManager(QObject *parent)
    : QObject(parent)
{
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    m_storagePath = dataDir + "/passwords.json";
    load();
}

void PasswordManager::load()
{
    QFile file(m_storagePath);
    if (!file.open(QIODevice::ReadOnly))
        return;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isArray())
        return;

    m_passwords = doc.array().toVariantList();
}

void PasswordManager::save()
{
    QFile file(m_storagePath);
    if (!file.open(QIODevice::WriteOnly))
        return;

    QJsonArray arr = QJsonArray::fromVariantList(m_passwords);
    file.write(QJsonDocument(arr).toJson());
    file.close();
}

bool PasswordManager::savePassword(const QString &origin, const QString &username, const QString &password)
{
    int idx = findPassword(origin, username);
    if (idx >= 0) {
        m_passwords[idx] = QVariantMap({
            {"origin", origin},
            {"username", username},
            {"password", password},
            {"updated", QDateTime::currentSecsSinceEpoch()}
        });
    } else {
        m_passwords.append(QVariantMap({
            {"origin", origin},
            {"username", username},
            {"password", password},
            {"created", QDateTime::currentSecsSinceEpoch()}
        }));
    }
    save();
    return true;
}

int PasswordManager::findPassword(const QString &origin, const QString &username)
{
    for (int i = 0; i < m_passwords.size(); ++i) {
        if (m_passwords[i].toMap().value("origin").toString() == origin &&
            m_passwords[i].toMap().value("username").toString() == username) {
            return i;
        }
    }
    return -1;
}

QVariantList PasswordManager::getPasswordsForOrigin(const QString &origin)
{
    QVariantList results;
    for (const QVariant &item : m_passwords) {
        QVariantMap entry = item.toMap();
        if (entry.value("origin").toString() == origin) {
            QVariantMap result;
            result["username"] = entry.value("username");
            results.append(result);
        }
    }
    return results;
}

bool PasswordManager::updatePassword(const QString &origin, const QString &username, const QString &newPassword)
{
    int idx = findPassword(origin, username);
    if (idx < 0)
        return false;

    m_passwords[idx] = QVariantMap({
        {"origin", origin},
        {"username", username},
        {"password", newPassword},
        {"updated", QDateTime::currentSecsSinceEpoch()}
    });
    save();
    return true;
}

bool PasswordManager::deletePassword(const QString &origin, const QString &username)
{
    int idx = findPassword(origin, username);
    if (idx < 0)
        return false;

    m_passwords.removeAt(idx);
    save();
    return true;
}

void PasswordManager::clearAllPasswords()
{
    m_passwords.clear();
    save();
}

QVariantList PasswordManager::searchPasswords(const QString &query)
{
    if (query.isEmpty())
        return m_passwords;

    QVariantList results;
    QString lowerQuery = query.toLower();
    for (const QVariant &item : m_passwords) {
        QVariantMap entry = item.toMap();
        if (entry.value("origin").toString().toLower().contains(lowerQuery) ||
            entry.value("username").toString().toLower().contains(lowerQuery)) {
            results.append(entry);
        }
    }
    return results;
}

void PasswordManager::setAutofillData(const QString &origin, const QString &username, const QString &password)
{
    m_autofillCache[origin] = QVariantMap({
        {"username", username},
        {"password", password}
    });
}

bool PasswordManager::hasAutofillData(const QString &origin)
{
    return m_autofillCache.contains(origin);
}

FormFillManager::FormFillManager(QObject *parent)
    : QObject(parent)
{
}

FormFillManager* FormFillManager::instance()
{
    if (!s_instance)
        s_instance = new FormFillManager();
    return s_instance;
}

void FormFillManager::saveFormData(const QString &origin, const QVariantMap &formData)
{
    if (!m_formData.contains(origin)) {
        m_formData[origin] = QList<QVariantMap>();
    }
    m_formData[origin].append(formData);
    emit formDataSaved(origin);
}

QVariantList FormFillManager::getFormSuggestions(const QString &origin, const QString &fieldName)
{
    QVariantList results;
    if (m_formData.contains(origin)) {
        for (const QVariantMap &form : m_formData[origin]) {
            if (form.contains(fieldName)) {
                results.append(form.value(fieldName));
            }
        }
    }
    return results;
}

void FormFillManager::clearFormData(const QString &origin)
{
    m_formData.remove(origin);
}