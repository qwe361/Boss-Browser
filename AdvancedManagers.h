#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class SessionManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList sessions READ sessions NOTIFY sessionsChanged)
    Q_PROPERTY(int activeSessionId READ activeSessionId NOTIFY activeSessionChanged)
public:
    explicit SessionManager(QObject *parent = nullptr);
    static SessionManager* instance();

    QVariantList sessions() const { return m_sessions; }
    int activeSessionId() const { return m_activeSessionId; }

    Q_INVOKABLE int createSession(const QString &name);
    Q_INVOKABLE void deleteSession(int sessionId);
    Q_INVOKABLE void renameSession(int sessionId, const QString &name);
    Q_INVOKABLE void setActiveSession(int sessionId);
    Q_INVOKABLE void closeActiveSession();

    Q_INVOKABLE int saveCurrentSession();
    Q_INVOKABLE void restoreSession(int sessionId);

    Q_INVOKABLE void addTabToSession(int sessionId, const QString &url, const QString &title);
    Q_INVOKABLE void removeTabFromSession(int sessionId, int tabIndex);
    Q_INVOKABLE QVariantList getSessionTabs(int sessionId);

    void autoSaveCurrentSession();

signals:
    void sessionsChanged();
    void activeSessionChanged();
    void sessionRestored(int sessionId);

private:
    static SessionManager* s_instance;
    int m_activeSessionId = -1;
    QList<QVariantMap> m_sessions;
    QString m_storagePath;

    void load();
    void save();
    int findSession(int sessionId);
};

class SpellCheckManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY settingsChanged)
    Q_PROPERTY(QStringList languages READ languages NOTIFY languagesChanged)
public:
    explicit SpellCheckManager(QObject *parent = nullptr);
    static SpellCheckManager* instance();

    bool enabled() const { return m_enabled; }
    void setEnabled(bool v) { m_enabled = v; save(); emit settingsChanged(); }

    QStringList languages() const { return m_languages; }

    Q_INVOKABLE void addLanguage(const QString &lang);
    Q_INVOKABLE void removeLanguage(const QString &lang);
    Q_INVOKABLE void setLanguages(const QStringList &langs);
    Q_INVOKABLE QStringList getSuggestions(const QString &word, const QString &lang);

signals:
    void settingsChanged();
    void languagesChanged();

private:
    static SpellCheckManager* s_instance;
    bool m_enabled = true;
    QStringList m_languages;
    QString m_storagePath;

    void load();
    void save();
};

class DomainSecurityManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool safeBrowsingEnabled READ safeBrowsingEnabled WRITE setSafeBrowsingEnabled NOTIFY settingsChanged)
public:
    enum SecurityLevel { Unknown, Safe, Suspicious, Dangerous };
    Q_ENUM(SecurityLevel)

    explicit DomainSecurityManager(QObject *parent = nullptr);
    static DomainSecurityManager* instance();

    bool safeBrowsingEnabled() const { return m_safeBrowsing; }
    void setSafeBrowsingEnabled(bool v) { m_safeBrowsing = v; save(); emit settingsChanged(); }

    Q_INVOKABLE int checkDomain(const QString &domain);
    Q_INVOKABLE void reportPhishing(const QString &domain);
    Q_INVOKABLE void reportMalware(const QString &domain);
    Q_INVOKABLE QVariantList getRecentChecks();

signals:
    void settingsChanged();
    void securityCheckCompleted(const QString &domain, int result);

private:
    static DomainSecurityManager* s_instance;
    bool m_safeBrowsing = true;
    QMap<QString, int> m_cache;
    QList<QVariantMap> m_recentChecks;
    QString m_cachePath;

    void load();
    void save();
    int querySafeBrowsingAPI(const QString &domain);
};

class BrowserContextManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList profiles READ profiles NOTIFY profilesChanged)
    Q_PROPERTY(int activeProfileId READ activeProfileId NOTIFY activeProfileChanged)
public:
    explicit BrowserContextManager(QObject *parent = nullptr);
    static BrowserContextManager* instance();

    QVariantList profiles() const { return m_profiles; }
    int activeProfileId() const { return m_activeProfileId; }

    Q_INVOKABLE int createProfile(const QString &name, const QString &avatar = QString());
    Q_INVOKABLE void deleteProfile(int profileId);
    Q_INVOKABLE void renameProfile(int profileId, const QString &name);
    Q_INVOKABLE void setActiveProfile(int profileId);

    Q_INVOKABLE QString getProfilePath(int profileId);
    Q_INVOKABLE QString getProfileDataPath(int profileId);
    Q_INVOKABLE void importProfile(const QString &importPath, const QString &profileName);
    Q_INVOKABLE void exportProfile(int profileId, const QString &exportPath);

    void setActiveProfileDataPath(const QString &path);

signals:
    void profilesChanged();
    void activeProfileChanged();

private:
    static BrowserContextManager* s_instance;
    int m_activeProfileId = 0;
    QList<QVariantMap> m_profiles;
    QString m_profilesPath;
    QString m_activeDataPath;

    void load();
    void save();
    int findProfile(int profileId);
};