/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Android update checker / in-app APK downloader for the community build.
 */
#include "androidupdater.h"

#include "muse_framework_config.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#ifdef Q_OS_ANDROID
#include <QJniEnvironment>
#include <QJniObject>
#endif

#include "log.h"

using namespace mu::appshell;

#ifdef Q_OS_ANDROID
static bool androidClearJniException(QJniEnvironment& env, bool ret)
{
    if (env->ExceptionCheck()) {
        env->ExceptionDescribe();
        env->ExceptionClear();
        return false;
    }
    return ret;
}
#endif

static const char* UPDATE_REPO = "780566922/MuseScore";
static const char* IGNORED_VERSION_KEY = "androidUpdate/ignoredVersion";

AndroidUpdater::AndroidUpdater(QObject* parent)
    : QObject(parent)
{
    m_nam = new QNetworkAccessManager(this);

    m_checkTimeout = new QTimer(this);
    m_checkTimeout->setSingleShot(true);
    m_checkTimeout->setInterval(10000);
    connect(m_checkTimeout, &QTimer::timeout, this, [this]() {
        if (m_checkReply) {
            QNetworkReply* r = m_checkReply;
            m_checkReply = nullptr;
            r->disconnect(this);
            r->abort();
            r->deleteLater();
            setState("failed", tr("检查更新超时，请稍后再试"));
        }
    });

    m_downloadTimeout = new QTimer(this);
    m_downloadTimeout->setSingleShot(true);
    m_downloadTimeout->setInterval(45000);
    connect(m_downloadTimeout, &QTimer::timeout, this, [this]() {
        if (m_downloadReply) {
            QNetworkReply* r = m_downloadReply;
            m_downloadReply = nullptr;
            r->disconnect(this);
            r->abort();
            r->deleteLater();
            failDownloadAttempt(tr("下载超时"));
        }
    });

    m_mirrors = QStringList {
        QStringLiteral("https://gh-proxy.com/"),
        QStringLiteral("https://gh-proxy.org/"),
        QStringLiteral("https://ghfast.top/"),
        QStringLiteral("https://ghproxy.net/"),
        QString()
    };
}

AndroidUpdater::~AndroidUpdater()
{
    cancelCheck();
    cancelDownload();
}

AndroidUpdater* AndroidUpdater::instance()
{
    static AndroidUpdater* s = new AndroidUpdater(qApp);
    return s;
}

AndroidUpdater* AndroidUpdater::create(QQmlEngine*, QJSEngine*)
{
    return instance();
}

QString AndroidUpdater::currentVersion() const
{
    QString v = QString::fromLatin1(MUSE_APP_VERSION);
#ifdef MUSE_APP_VERSION_LABEL
    const QString label = QString::fromLatin1(MUSE_APP_VERSION_LABEL);
    if (!label.isEmpty()) {
        v += QStringLiteral("-") + label;
    }
#endif
    return v;
}

QString AndroidUpdater::statusText() const
{
    if (m_state == "idle") {
        return tr("尚未检查更新");
    } else if (m_state == "checking") {
        return tr("正在检查更新…");
    } else if (m_state == "latest") {
        return tr("当前已是最新版本");
    } else if (m_state == "available") {
        return tr("发现新版本 %1").arg(m_latestVersion);
    } else if (m_state == "downloading") {
        return tr("正在下载更新… %1%").arg(QString::number(m_progress, 'f', 1));
    } else if (m_state == "installing") {
        return tr("下载完成，请在系统安装界面完成安装");
    } else if (m_state == "failed") {
        return tr("检查更新失败：%1").arg(m_errorMessage);
    } else if (m_state == "download_failed") {
        return tr("下载失败：%1").arg(m_errorMessage);
    } else if (m_state == "install_failed") {
        return tr("无法启动系统安装程序：%1").arg(m_errorMessage);
    }
    return m_state;
}

void AndroidUpdater::setState(const QString& state, const QString& error)
{
    m_state = state;
    m_errorMessage = error;
    emit stateChanged();
}

void AndroidUpdater::cancelCheck()
{
    if (m_checkTimeout) {
        m_checkTimeout->stop();
    }
    if (m_checkReply) {
        QNetworkReply* r = m_checkReply;
        m_checkReply = nullptr;
        r->disconnect(this);
        r->abort();
        r->deleteLater();
    }
}

void AndroidUpdater::cancelDownload()
{
    if (m_downloadTimeout) {
        m_downloadTimeout->stop();
    }
    if (m_downloadReply) {
        QNetworkReply* r = m_downloadReply;
        m_downloadReply = nullptr;
        r->disconnect(this);
        r->abort();
        r->deleteLater();
    }
    if (m_downloadFile) {
        m_downloadFile->close();
        delete m_downloadFile;
        m_downloadFile = nullptr;
    }
}

void AndroidUpdater::clearDownloadFile()
{
    if (!m_downloadPath.isEmpty()) {
        QFile::remove(m_downloadPath);
    }
}

bool AndroidUpdater::isIgnored(const QString& version) const
{
    QSettings settings;
    return settings.value(IGNORED_VERSION_KEY).toString() == version;
}

void AndroidUpdater::ignoreThisVersion()
{
    if (!m_latestVersion.isEmpty()) {
        QSettings settings;
        settings.setValue(IGNORED_VERSION_KEY, m_latestVersion);
    }
}

void AndroidUpdater::checkForUpdate()
{
    startCheck(false);
}

void AndroidUpdater::checkForUpdateSilent()
{
    startCheck(true);
}

void AndroidUpdater::startCheck(bool silent)
{
    if (m_state == "checking" || m_state == "downloading" || m_state == "installing") {
        return;
    }

    cancelCheck();
    m_silentCheck = silent;
    m_errorMessage.clear();
    setState("checking");

    QNetworkRequest req{QUrl(QStringLiteral("https://api.github.com/repos/%1/releases/latest").arg(UPDATE_REPO))};
    req.setRawHeader("Accept", "application/vnd.github+json");
    req.setRawHeader("User-Agent", QStringLiteral("MuseScore-Android/%1").arg(currentVersion()).toLatin1());
    req.setRawHeader("X-GitHub-Api-Version", "2022-11-28");
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

    m_checkReply = m_nam->get(req);
    QNetworkReply* reply = m_checkReply;
    connect(reply, &QNetworkReply::finished, this, &AndroidUpdater::onCheckReplyFinished);
    m_checkTimeout->start();
}

void AndroidUpdater::onCheckReplyFinished()
{
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) {
        return;
    }
    if (reply != m_checkReply) {
        reply->deleteLater();
        return;
    }
    m_checkReply = nullptr;
    m_checkTimeout->stop();

    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray data = reply->readAll();
    const QNetworkReply::NetworkError err = reply->error();
    const QString errString = reply->errorString();
    reply->deleteLater();

    if (err != QNetworkReply::NoError || status < 200 || status >= 300) {
        if (m_silentCheck) {
            setState("failed", QString());
        } else {
            setState("failed", status > 0 ? QStringLiteral("HTTP %1 %2").arg(status).arg(errString) : errString);
        }
        return;
    }

    handleReleaseJson(data);
}

static QString stripTagPrefix(QString version)
{
    version = version.trimmed();
    if (version.startsWith('v', Qt::CaseInsensitive)) {
        version.remove(0, 1);
    }
    return version;
}

QVector<int> AndroidUpdater::versionNumbers(const QString& version)
{
    QString v = stripTagPrefix(version);
    const int dash = v.indexOf('-');
    QString base = v;
    QString suffix = QStringLiteral("0");
    if (dash >= 0) {
        base = v.left(dash);
        const QString s = v.mid(dash + 1);
        const int dot = s.indexOf('.');
        suffix = dot >= 0 ? s.left(dot) : s;
    }

    QVector<int> out;
    const QStringList parts = base.split('.');
    for (int i = 0; i < 3; ++i) {
        bool ok = false;
        int value = i < parts.size() ? parts.at(i).toInt(&ok) : 0;
        out.append(ok ? value : 0);
    }
    bool ok = false;
    int suffixNumber = suffix.toInt(&ok);
    out.append(ok ? suffixNumber : 0);
    return out;
}

bool AndroidUpdater::isNewerVersion(const QString& latest, const QString& current)
{
    const QVector<int> l = versionNumbers(stripTagPrefix(latest));
    const QVector<int> c = versionNumbers(stripTagPrefix(current));
    const int n = qMax(l.size(), c.size());
    for (int i = 0; i < n; ++i) {
        const int lv = i < l.size() ? l.at(i) : 0;
        const int cv = i < c.size() ? c.at(i) : 0;
        if (lv != cv) {
            return lv > cv;
        }
    }
    return false;
}

int AndroidUpdater::pickBestAsset() const
{
    int best = -1;
    int bestScore = -1;
    for (int i = 0; i < m_assets.size(); ++i) {
        const Asset& a = m_assets.at(i);
        if (!a.name.endsWith(QStringLiteral(".apk"), Qt::CaseInsensitive) || a.url.isEmpty()) {
            continue;
        }
        int score = 1;
        if (a.name.contains(QStringLiteral("arm64"), Qt::CaseInsensitive)) {
            score += 10;
        }
        if (a.name.contains(QStringLiteral("android"), Qt::CaseInsensitive)) {
            score += 2;
        }
        if (score > bestScore) {
            bestScore = score;
            best = i;
        }
    }
    return best;
}

bool AndroidUpdater::pickAsset()
{
    const int idx = pickBestAsset();
    if (idx < 0) {
        m_selectedAsset = Asset();
        return false;
    }
    m_selectedAsset = m_assets.at(idx);
    return true;
}

void AndroidUpdater::handleReleaseJson(const QByteArray& data)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (!m_silentCheck) {
            setState("failed", tr("服务器返回的更新信息无法解析"));
        } else {
            setState("failed", QString());
        }
        return;
    }

    const QJsonObject obj = doc.object();
    const QString tag = obj.value(QStringLiteral("tag_name")).toString();
    const QString version = stripTagPrefix(tag);
    if (version.isEmpty()) {
        if (!m_silentCheck) {
            setState("failed", tr("没有找到版本号信息"));
        } else {
            setState("failed", QString());
        }
        return;
    }

    m_latestTag = tag;
    m_latestVersion = version;
    m_releaseNotes = obj.value(QStringLiteral("body")).toString().trimmed();
    m_assets.clear();
    const QJsonArray assets = obj.value(QStringLiteral("assets")).toArray();
    for (const QJsonValue& v : assets) {
        const QJsonObject a = v.toObject();
        Asset asset;
        asset.name = a.value(QStringLiteral("name")).toString();
        asset.url = a.value(QStringLiteral("browser_download_url")).toString();
        asset.size = static_cast<qint64>(a.value(QStringLiteral("size")).toDouble());
        asset.digest = a.value(QStringLiteral("digest")).toString();
        m_assets.append(asset);
    }

    const bool newer = isNewerVersion(m_latestVersion, currentVersion());
    m_hasUpdate = newer;
    pickAsset();
    emit updateInfoChanged();

    if (newer) {
        setState("available");
        if (m_silentCheck && !isIgnored(m_latestVersion)) {
            emit silentUpdateFound();
        }
    } else {
        setState("latest");
    }
}

QString AndroidUpdater::downloadFilePath() const
{
#ifdef Q_OS_ANDROID
    QJniObject context = QNativeInterface::QAndroidApplication::context();
    QJniObject filesDir = context.callObjectMethod("getFilesDir", "()Ljava/io/File;");
    if (filesDir.isValid()) {
        QJniObject absPath = filesDir.callObjectMethod("getAbsolutePath", "()Ljava/lang/String;");
        const QString base = absPath.isValid() ? absPath.toString() : QString();
        if (!base.isEmpty()) {
            const QString dir = base + QStringLiteral("/updates");
            QDir().mkpath(dir);
            return dir + QStringLiteral("/musescore-update.apk");
        }
    }
#endif
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/updates");
    QDir().mkpath(dir);
    return dir + QStringLiteral("/musescore-update.apk");
}

void AndroidUpdater::downloadAndInstall()
{
    if (m_state != "available" && m_state != "download_failed" && m_state != "install_failed") {
        return;
    }
    if (m_selectedAsset.url.isEmpty() && !pickAsset()) {
        setState("download_failed", tr("该版本没有可用的安卓安装包"));
        return;
    }
    startDownload();
}

void AndroidUpdater::retryDownload()
{
    downloadAndInstall();
}

void AndroidUpdater::startDownload()
{
    cancelDownload();
    m_downloadPath = downloadFilePath();
    clearDownloadFile();
    m_mirrorIndex = 0;
    m_progress = 0.0;
    m_downloadReceived = 0;
    m_downloadTotal = m_selectedAsset.size > 0 ? m_selectedAsset.size : 0;
    m_errorMessage.clear();
    emit progressChanged();
    setState("downloading");
    startDownloadAttempt();
}

void AndroidUpdater::startDownloadAttempt()
{
    if (m_mirrorIndex >= m_mirrors.size()) {
        setState("download_failed", tr("所有下载线路均失败，请检查网络后重试"));
        return;
    }

    if (!m_downloadFile) {
        m_downloadFile = new QFile(m_downloadPath);
    }
    if (m_downloadFile->isOpen()) {
        m_downloadFile->close();
    }
    if (!m_downloadFile->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        delete m_downloadFile;
        m_downloadFile = nullptr;
        setState("download_failed", tr("无法创建更新文件"));
        return;
    }

    const QString mirror = m_mirrors.at(m_mirrorIndex);
    m_currentDownloadUrl = mirror.isEmpty() ? m_selectedAsset.url : mirror + m_selectedAsset.url;
    m_downloadReceived = 0;
    m_progress = 0.0;
    emit progressChanged();

    QNetworkRequest req{QUrl(m_currentDownloadUrl)};
    req.setRawHeader("User-Agent", QStringLiteral("MuseScore-Android/%1").arg(currentVersion()).toLatin1());
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);

    m_downloadReply = m_nam->get(req);
    QNetworkReply* reply = m_downloadReply;
    connect(reply, &QNetworkReply::readyRead, this, &AndroidUpdater::onDownloadReadyRead);
    connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
        m_downloadTimeout->start();
        if (total > 0) {
            m_downloadTotal = total;
        }
        if (m_downloadTotal > 0) {
            const double p = qBound(0.0, (double)received / (double)m_downloadTotal * 100.0, 100.0);
            if (p - m_progress >= 0.5 || p >= 100.0) {
                m_progress = p;
                emit progressChanged();
                emit stateChanged();
            }
        }
    });
    connect(reply, &QNetworkReply::finished, this, &AndroidUpdater::onDownloadFinished);
    m_downloadTimeout->start();
}

void AndroidUpdater::onDownloadReadyRead()
{
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply || reply != m_downloadReply || !m_downloadFile) {
        return;
    }
    const QByteArray chunk = reply->readAll();
    if (!chunk.isEmpty()) {
        if (m_downloadFile->write(chunk) != chunk.size()) {
            QNetworkReply* r = m_downloadReply;
            m_downloadReply = nullptr;
            r->disconnect(this);
            r->abort();
            r->deleteLater();
            failDownloadAttempt(tr("写入更新文件失败"));
            return;
        }
        m_downloadReceived += chunk.size();
        if (m_downloadTotal > 0) {
            const double p = qBound(0.0, (double)m_downloadReceived / (double)m_downloadTotal * 100.0, 100.0);
            if (p - m_progress >= 0.5 || p >= 100.0) {
                m_progress = p;
                emit progressChanged();
                emit stateChanged();
            }
        }
        m_downloadTimeout->start();
    }
}

void AndroidUpdater::onDownloadFinished()
{
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) {
        return;
    }
    if (reply != m_downloadReply) {
        reply->deleteLater();
        return;
    }
    m_downloadReply = nullptr;
    m_downloadTimeout->stop();

    // Drain anything left in the reply buffer.
    if (m_downloadFile && reply->isOpen()) {
        const QByteArray rest = reply->readAll();
        if (!rest.isEmpty()) {
            m_downloadFile->write(rest);
            m_downloadReceived += rest.size();
        }
    }

    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QNetworkReply::NetworkError err = reply->error();
    const QString errString = reply->errorString();
    reply->deleteLater();

    if (err != QNetworkReply::NoError || (status != 0 && (status < 200 || status >= 300))) {
        failDownloadAttempt(status > 0 ? QStringLiteral("HTTP %1 %2").arg(status).arg(errString) : errString);
        return;
    }

    if (m_downloadFile) {
        m_downloadFile->flush();
        const qint64 written = m_downloadFile->size();
        m_downloadFile->close();
        delete m_downloadFile;
        m_downloadFile = nullptr;
        if (m_downloadTotal > 0 && written != m_downloadTotal) {
            failDownloadAttempt(tr("下载文件大小不完整"));
            return;
        }
    }

    if (!m_selectedAsset.digest.isEmpty()) {
        QString expected = m_selectedAsset.digest;
        if (expected.startsWith(QStringLiteral("sha256:"), Qt::CaseInsensitive)) {
            expected = expected.mid(7);
        }
        QFile f(m_downloadPath);
        if (!f.open(QIODevice::ReadOnly)) {
            failDownloadAttempt(tr("无法校验下载文件"));
            return;
        }
        QCryptographicHash hash(QCryptographicHash::Sha256);
        if (!hash.addData(&f)) {
            failDownloadAttempt(tr("无法校验下载文件"));
            return;
        }
        const QString actual = QString::fromLatin1(hash.result().toHex());
        if (actual.compare(expected, Qt::CaseInsensitive) != 0) {
            failDownloadAttempt(tr("下载文件校验失败"));
            return;
        }
    }

    finishDownloadSuccess();
}

void AndroidUpdater::finishDownloadSuccess()
{
    m_progress = 100.0;
    emit progressChanged();
    setState("installing");

    if (!installApk(m_downloadPath)) {
        setState("install_failed", tr("已下载，但无法打开系统安装程序"));
    }
}

void AndroidUpdater::failDownloadAttempt(const QString& error)
{
    if (m_downloadFile) {
        m_downloadFile->close();
        delete m_downloadFile;
        m_downloadFile = nullptr;
    }
    clearDownloadFile();
    m_mirrorIndex++;
    if (m_mirrorIndex < m_mirrors.size()) {
        setState("downloading");
        QTimer::singleShot(400, this, &AndroidUpdater::startDownloadAttempt);
        return;
    }
    setState("download_failed", error);
}

bool AndroidUpdater::installApk(const QString& filePath)
{
#ifdef Q_OS_ANDROID
    QJniEnvironment env;
    QJniObject context = QNativeInterface::QAndroidApplication::context();
    if (!context.isValid()) {
        return false;
    }
    QJniObject packageNameObj = context.callObjectMethod("getPackageName", "()Ljava/lang/String;");
    const QString authority = packageNameObj.toString() + QStringLiteral(".qtprovider");

    QJniObject fileObj("java/io/File", "(Ljava/lang/String;)V",
                       QJniObject::fromString(filePath).object<jstring>());
    QJniObject authorityObj = QJniObject::fromString(authority);
    QJniObject uri = QJniObject::callStaticObjectMethod(
        "androidx/core/content/FileProvider", "getUriForFile",
        "(Landroid/content/Context;Ljava/lang/String;Ljava/io/File;)Landroid/net/Uri;",
        context.object(), authorityObj.object<jstring>(), fileObj.object());
    if (!uri.isValid() || !androidClearJniException(env, true)) {
        return false;
    }

    QJniObject intent("android/content/Intent");
    intent.callObjectMethod("setAction", "(Ljava/lang/String;)Landroid/content/Intent;",
                            QJniObject::fromString(QStringLiteral("android.intent.action.VIEW")).object<jstring>());
    intent.callObjectMethod("setDataAndType", "(Landroid/net/Uri;Ljava/lang/String;)Landroid/content/Intent;",
                            uri.object(),
                            QJniObject::fromString(QStringLiteral("application/vnd.android.package-archive")).object<jstring>());
    // FLAG_ACTIVITY_NEW_TASK | FLAG_GRANT_READ_URI_PERMISSION
    intent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", jint(0x10000000 | 0x00000001));

    // Some Android versions need the URI also placed in ClipData for the
    // content:// read permission to be propagated to the installer.
    QJniObject clipData = QJniObject::callStaticObjectMethod(
        "android/content/ClipData", "newUri",
        "(Landroid/content/ContentResolver;Ljava/lang/CharSequence;Landroid/net/Uri;)Landroid/content/ClipData;",
        context.callObjectMethod("getContentResolver", "()Landroid/content/ContentResolver;").object(),
        QJniObject::fromString(QStringLiteral("MuseScore update")).object<jstring>(),
        uri.object());
    if (clipData.isValid() && androidClearJniException(env, true)) {
        intent.callObjectMethod("setClipData", "(Landroid/content/ClipData;)Landroid/content/Intent;", clipData.object());
    } else {
        androidClearJniException(env, false);
    }

    context.callMethod<void>("startActivity", "(Landroid/content/Intent;)V", intent.object());
    if (!androidClearJniException(env, true)) {
        return false;
    }
    return true;
#else
    Q_UNUSED(filePath);
    return false;
#endif
}
