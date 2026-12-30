/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Android update checker / in-app APK downloader for the community build.
 */
#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVector>
#include <qqmlintegration.h>

class QNetworkAccessManager;
class QNetworkReply;
class QFile;
class QTimer;

namespace mu::appshell {

class AndroidUpdater : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString currentVersion READ currentVersion CONSTANT)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY updateInfoChanged)
    Q_PROPERTY(QString latestTag READ latestTag NOTIFY updateInfoChanged)
    Q_PROPERTY(QString releaseNotes READ releaseNotes NOTIFY updateInfoChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY stateChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(bool hasUpdate READ hasUpdate NOTIFY updateInfoChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY stateChanged)

public:
    explicit AndroidUpdater(QObject* parent = nullptr);
    ~AndroidUpdater() override;

    static AndroidUpdater* instance();
    static AndroidUpdater* create(QQmlEngine*, QJSEngine*);

    QString state() const { return m_state; }
    QString currentVersion() const;
    QString latestVersion() const { return m_latestVersion; }
    QString latestTag() const { return m_latestTag; }
    QString releaseNotes() const { return m_releaseNotes; }
    QString errorMessage() const { return m_errorMessage; }
    double progress() const { return m_progress; }
    bool hasUpdate() const { return m_hasUpdate; }
    bool busy() const { return m_state == "checking" || m_state == "downloading"; }
    QString statusText() const;

    Q_INVOKABLE void checkForUpdate();
    Q_INVOKABLE void downloadAndInstall();
    Q_INVOKABLE void ignoreThisVersion();
    Q_INVOKABLE void retryDownload();

    void checkForUpdateSilent();
    bool isIgnored(const QString& version) const;

signals:
    void stateChanged();
    void progressChanged();
    void updateInfoChanged();
    void silentUpdateFound();

private:
    struct Asset {
        QString name;
        QString url;
        qint64 size = 0;
        QString digest;
    };

    void setState(const QString& state, const QString& error = QString());
    void startCheck(bool silent);
    void onCheckReplyFinished();
    void handleReleaseJson(const QByteArray& data);
    void startDownload();
    void startDownloadAttempt();
    void onDownloadReadyRead();
    void onDownloadFinished();
    void finishDownloadSuccess();
    void failDownloadAttempt(const QString& error);
    void cancelCheck();
    void cancelDownload();
    bool pickAsset();
    int pickBestAsset() const;
    bool installApk(const QString& filePath);
    QString downloadFilePath() const;
    void clearDownloadFile();
    static bool isNewerVersion(const QString& latest, const QString& current);
    static QVector<int> versionNumbers(const QString& version);

    QNetworkAccessManager* m_nam = nullptr;
    QPointer<QNetworkReply> m_checkReply;
    QPointer<QNetworkReply> m_downloadReply;
    QTimer* m_checkTimeout = nullptr;
    QTimer* m_downloadTimeout = nullptr;
    QFile* m_downloadFile = nullptr;
    QTimer* m_retryTimer = nullptr;

    QString m_state = "idle";
    QString m_latestVersion;
    QString m_latestTag;
    QString m_releaseNotes;
    QString m_errorMessage;
    QString m_currentDownloadUrl;
    QString m_downloadPath;
    double m_progress = 0.0;
    bool m_hasUpdate = false;
    bool m_silentCheck = false;
    bool m_pendingSilentCheck = false;
    bool m_pendingRetry = false;
    int m_downloadReceived = 0;
    qint64 m_downloadTotal = 0;
    int m_mirrorIndex = 0;
    QVector<Asset> m_assets;
    Asset m_selectedAsset;
    QStringList m_mirrors;
};

} // namespace mu::appshell
