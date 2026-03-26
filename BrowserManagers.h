#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QDateTime>

class CookieManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool cookiesEnabled READ cookiesEnabled WRITE setCookiesEnabled NOTIFY settingsChanged)
    Q_PROPERTY(int maxCookies READ maxCookies WRITE setMaxCookies NOTIFY settingsChanged)
public:
    explicit CookieManager(QObject *parent = nullptr);
    static CookieManager* instance();

    bool cookiesEnabled() const { return m_cookiesEnabled; }
    void setCookiesEnabled(bool v) { m_cookiesEnabled = v; save(); emit settingsChanged(); }

    int maxCookies() const { return m_maxCookies; }
    void setMaxCookies(int v) { m_maxCookies = v; save(); emit settingsChanged(); }

    Q_INVOKABLE QVariantList getCookiesForDomain(const QString &domain);
    Q_INVOKABLE bool setCookie(const QString &domain, const QString &name, 
                               const QString &value, const QString &path = "/",
                               int expirationDays = -1);
    Q_INVOKABLE bool deleteCookie(const QString &domain, const QString &name);
    Q_INVOKABLE void deleteAllCookies();
    Q_INVOKABLE void deleteExpiredCookies();
    Q_INVOKABLE QVariantList getAllCookies();

signals:
    void settingsChanged();
    void cookieChanged(const QString &domain, const QString &name);

private:
    static CookieManager* s_instance;
    bool m_cookiesEnabled = true;
    int m_maxCookies = 180;
    QList<QVariantMap> m_cookies;

    void load();
    void save();
};

class SitePermissionsManager : public QObject {
    Q_OBJECT
public:
    enum Permission {
        Default, Allow, Block, Ask
    };
    Q_ENUM(Permission)

    enum Feature {
        Camera, Microphone, Notifications, JavaScript, Images, 
        Popups, BackgroundSync, ClipboardRead, ClipboardWrite,
        Midi, PaymentHandler, FileSystem, Autoplay, FontAccess
    };
    Q_ENUM(Feature)

    explicit SitePermissionsManager(QObject *parent = nullptr);
    static SitePermissionsManager* instance();

    Q_INVOKABLE int getPermission(const QString &origin, int feature);
    Q_INVOKABLE void setPermission(const QString &origin, int feature, int permission);
    Q_INVOKABLE void clearPermissions(const QString &origin);
    Q_INVOKABLE void clearAllPermissions();
    Q_INVOKABLE QVariantList getAllPermissions(const QString &origin);

    QString featureName(int feature);

signals:
    void permissionChanged(const QString &origin, int feature);

private:
    static SitePermissionsManager* s_instance;
    QMap<QString, QMap<int, int>> m_permissions;

    void load();
    void save();
    QString permissionsKey(const QString &origin, int feature);
};

class KeyBindingsManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList bindings READ bindings NOTIFY bindingsChanged)
public:
    explicit KeyBindingsManager(QObject *parent = nullptr);
    static KeyBindingsManager* instance();

    QVariantList bindings() const { return m_bindings; }

    Q_INVOKABLE void addBinding(const QString &action, const QString &keySequence);
    Q_INVOKABLE void removeBinding(const QString &action);
    Q_INVOKABLE QString getBinding(const QString &action);
    Q_INVOKABLE QString getActionForKey(const QString &keySequence);

    void resetToDefaults();

signals:
    void bindingsChanged();

private:
    static KeyBindingsManager* s_instance;
    QVariantList m_bindings;

    void load();
    void save();
};

class NetworkDiagnosticsManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString networkStatus READ networkStatus NOTIFY networkStatusChanged)
    Q_PROPERTY(QString connectionType READ connectionType NOTIFY connectionTypeChanged)
    Q_PROPERTY(int latency READ latency NOTIFY latencyChanged)
public:
    explicit NetworkDiagnosticsManager(QObject *parent = nullptr);
    static NetworkDiagnosticsManager* instance();

    QString networkStatus() const { return m_networkStatus; }
    QString connectionType() const { return m_connectionType; }
    int latency() const { return m_latency; }

    Q_INVOKABLE void startMonitoring();
    Q_INVOKABLE void stopMonitoring();
    Q_INVOKABLE void checkLatency(const QString &host = "8.8.8.8");
    Q_INVOKABLE QVariantMap getNetworkInfo();

signals:
    void networkStatusChanged();
    void connectionTypeChanged();
    void latencyChanged();

private:
    static NetworkDiagnosticsManager* s_instance;
    QString m_networkStatus;
    QString m_connectionType;
    int m_latency = 0;
    QTimer *m_monitorTimer = nullptr;
};

class PrintManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList printers READ printers NOTIFY printersChanged)
    Q_PROPERTY(QString defaultPrinter READ defaultPrinter NOTIFY defaultPrinterChanged)
public:
    explicit PrintManager(QObject *parent = nullptr);
    static PrintManager* instance();

    QVariantList printers() const { return m_printers; }
    QString defaultPrinter() const { return m_defaultPrinter; }

    Q_INVOKABLE void refreshPrinters();
    Q_INVOKABLE bool print(const QString &url, const QString &printerName = QString());
    Q_INVOKABLE bool printToPdf(const QString &outputPath, const QString &url = QString());

    void setPageSize(int size);
    void setMargins(int top, int bottom, int left, int right);
    void setOrientation(bool landscape);

signals:
    void printersChanged();
    void defaultPrinterChanged();
    void printCompleted(bool success);

private:
    static PrintManager* s_instance;
    QVariantList m_printers;
    QString m_defaultPrinter;
    int m_pageSize = 0;
    int m_marginTop = 0, m_marginBottom = 0, m_marginLeft = 0, m_marginRight = 0;
    bool m_landscape = false;
};

class ContentSettingsManager : public QObject {
    Q_OBJECT
public:
    explicit ContentSettingsManager(QObject *parent = nullptr);
    static ContentSettingsManager* instance();

    Q_INVOKABLE bool isJavaScriptEnabled(const QString &origin);
    Q_INVOKABLE bool areImagesEnabled(const QString &origin);
    Q_INVOKABLE bool areCookiesEnabled(const QString &origin);
    Q_INVOKABLE bool isPopupsEnabled(const QString &origin);
    Q_INVOKABLE bool isBackgroundSyncEnabled(const QString &origin);

    Q_INVOKABLE void setJavaScriptEnabled(const QString &origin, bool enabled);
    Q_INVOKABLE void setImagesEnabled(const QString &origin, bool enabled);
    Q_INVOKABLE void setCookiesEnabled(const QString &origin, bool enabled);
    Q_INVOKABLE void setPopupsEnabled(const QString &origin, bool enabled);
    Q_INVOKABLE void setBackgroundSyncEnabled(const QString &origin, bool enabled);

    Q_INVOKABLE void clearSettings(const QString &origin);
    Q_INVOKABLE QVariantMap getSettings(const QString &origin);

signals:
    void settingsChanged(const QString &origin);

private:
    static ContentSettingsManager* s_instance;
    QMap<QString, QVariantMap> m_contentSettings;

    void load();
    void save();
};