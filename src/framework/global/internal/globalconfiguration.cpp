/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#include "globalconfiguration.h"

#include <QString>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QCoreApplication>

#include "settings.h"

#include "muse_framework_config.h"

#include "log.h"

using namespace muse;

static const Settings::Key BACKUP_KEY("global", "application/backup/subfolder");
static const Settings::Key DEV_MODE_ENABLED_KEY("global", "application/devModeEnabled");
static const Settings::Key METRIC_UNIT_KEY("global", "application/metricUnit");
static const Settings::Key HIGH_RESOLUTION_TIMERS("global", "application/highResolutionTimers");

static const std::string MUSESCORE_URL("https://www.musescore.org/");
static const std::string MUSEHUB_WEB_URL("https://www.musehub.com/");

void GlobalConfiguration::init()
{
    settings()->setDefaultValue(DEV_MODE_ENABLED_KEY, Val(application()->unstable()));
    settings()->setDefaultValue(HIGH_RESOLUTION_TIMERS, Val(false));
}

io::path_t GlobalConfiguration::appBinPath() const
{
    return QCoreApplication::applicationFilePath();
}

io::path_t GlobalConfiguration::appBinDirPath() const
{
    return io::path_t(QCoreApplication::applicationDirPath());
}

io::path_t GlobalConfiguration::appDataPath() const
{
    if (m_appDataPath.empty()) {
        m_appDataPath = resolveAppDataPath();
    }
    return m_appDataPath;
}

QString GlobalConfiguration::resolveAppDataPath() const
{
#ifdef Q_OS_WIN
    QDir dir(QCoreApplication::applicationDirPath() + QString("/../"));
    return dir.absolutePath() + "/";
#elif defined(Q_OS_MAC)
    QDir dir(QCoreApplication::applicationDirPath() + QString("/../Resources"));
    return dir.absolutePath() + "/";
#elif defined(Q_OS_WASM)
    return "/files/share";
#elif defined(Q_OS_ANDROID)
    // Android has no system-wide share directory. Use the app's private data
    // directory and extract the bundled default SoundFont there on first launch.
    QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
             + "/share/" + QString(MUSE_APP_INSTALL_NAME));
    if (!dir.exists() && !dir.mkpath(".")) {
        LOGE() << "Failed to create Android share directory: " << dir.absolutePath();
        return dir.absolutePath() + "/";
    }

    const QString sfPath = dir.absoluteFilePath("MS Basic.sf3");
    if (!QFile::exists(sfPath)) {
        QFile src(":/android_soundfont/MS Basic.sf3");
        if (src.open(QIODevice::ReadOnly)) {
            const QString tmpPath = sfPath + ".tmp";
            QFile dst(tmpPath);
            if (dst.open(QIODevice::WriteOnly)) {
                char buf[256 * 1024];
                qint64 n = 0;
                while ((n = src.read(buf, sizeof(buf))) > 0) {
                    dst.write(buf, n);
                }
                dst.close();
                if (QFile::exists(sfPath)) {
                    QFile::remove(sfPath);
                }
                if (dst.rename(sfPath)) {
                    LOGI() << "Extracted default SoundFont to " << sfPath;
                } else {
                    LOGE() << "Failed to rename extracted SoundFont: " << sfPath;
                }
            } else {
                LOGE() << "Failed to write default SoundFont: " << sfPath;
            }
            src.close();
        } else {
            LOGE() << "Failed to open bundled default SoundFont resource";
        }
    }

    // Android has no preinstalled extension directories. Create empty ones and
    // empty legacy configs so the extension/session loaders start cleanly.
    QDir(dir.absoluteFilePath("plugins")).mkpath(".");
    QDir(dir.absoluteFilePath("extensions")).mkpath(".");

    // Extract the bundled UI translations (appDataPath/locale is where the
    // languages module looks for *.qm files and languages.json).
    {
        const QString localeDirPath = dir.absoluteFilePath("locale");
        QDir().mkpath(localeDirPath);
        QDir resDir(":/android_locale");
        const QFileInfoList entries = resDir.entryInfoList(QDir::Files);
        for (const QFileInfo& fi : entries) {
            const QString dstPath = localeDirPath + "/" + fi.fileName();
            QFile dst(dstPath);
            if (dst.exists()) {
                continue;
            }
            QFile src(fi.absoluteFilePath());
            if (src.open(QIODevice::ReadOnly) && dst.open(QIODevice::WriteOnly)) {
                dst.write(src.readAll());
                LOGI() << "Extracted translation to " << dstPath;
            } else {
                LOGE() << "Failed to extract translation " << fi.fileName();
            }
        }
    }

    const QString userBase = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    const QString userPluginsDir = userBase + "/plugins";
    QDir().mkpath(userPluginsDir);
    const QString pluginsConfigPath = userPluginsDir + "/plugins.json";
    bool validPluginsConfig = false;
    if (QFile::exists(pluginsConfigPath)) {
        QFile cfg(pluginsConfigPath);
        if (cfg.open(QIODevice::ReadOnly)) {
            const QByteArray head = cfg.read(1);
            validPluginsConfig = (head == "[");
            cfg.close();
        }
    }
    if (!validPluginsConfig) {
        QFile cfg(pluginsConfigPath);
        if (cfg.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            cfg.write("[]");
            cfg.close();
        }
    }
    QDir().mkpath(userBase + "/session");
    const QString sessionPath = userBase + "/session/session.json";
    if (!QFile::exists(sessionPath)) {
        QFile session(sessionPath);
        if (session.open(QIODevice::WriteOnly)) {
            session.write("[]");
            session.close();
        }
    }
    return dir.absolutePath() + "/";
#else
    // Try relative path (needed for portable AppImage and non-standard installations)
    QDir dir(QCoreApplication::applicationDirPath() + QString("/../share/" MUSE_APP_INSTALL_NAME));
    if (dir.exists()) {
        return dir.absolutePath() + "/";
    }
    // Otherwise fall back to default location (e.g. if binary has moved relative to share)
    return QString(MUSE_APP_INSTALL_PREFIX "/share/" MUSE_APP_INSTALL_NAME);
#endif
}

io::path_t GlobalConfiguration::appConfigPath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
}

io::path_t GlobalConfiguration::userAppDataPath() const
{
    if (m_userAppDataPath.empty()) {
        m_userAppDataPath = resolveUserAppDataPath();
    }
    return m_userAppDataPath;
}

QString GlobalConfiguration::resolveUserAppDataPath() const
{
#ifdef WIN_PORTABLE
    return QDir::cleanPath(QString("%1/../../../Data/settings").arg(QCoreApplication::applicationDirPath()));
#elif defined(Q_OS_WASM)
    return QString("/files/data");
#else
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
#endif
}

io::path_t GlobalConfiguration::userBackupPath() const
{
    return settings()->value(BACKUP_KEY).toString();
}

io::path_t GlobalConfiguration::userDataPath() const
{
    static io::path_t p = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/" + QCoreApplication::applicationName();
    return p;
}

io::path_t GlobalConfiguration::homePath() const
{
    static io::path_t p = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    return p;
}

io::path_t GlobalConfiguration::downloadsPath() const
{
    static io::path_t p = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    return p;
}

io::path_t GlobalConfiguration::documentsPath() const
{
    static io::path_t p = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    return p;
}

io::path_t GlobalConfiguration::genericDataPath() const
{
    static io::path_t p = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    return p;
}

bool GlobalConfiguration::useFactorySettings() const
{
    return false;
}

bool GlobalConfiguration::enableExperimental() const
{
    return false;
}

bool GlobalConfiguration::devModeEnabled() const
{
    return settings()->value(DEV_MODE_ENABLED_KEY).toBool();
}

void GlobalConfiguration::setDevModeEnabled(bool enabled)
{
    settings()->setSharedValue(DEV_MODE_ENABLED_KEY, Val(enabled));
}

bool GlobalConfiguration::metricUnit() const
{
    return settings()->value(METRIC_UNIT_KEY).toBool();
}

void GlobalConfiguration::setMetricUnit(bool metricUnit)
{
    settings()->setSharedValue(METRIC_UNIT_KEY, Val(metricUnit));
}

std::string GlobalConfiguration::museScoreUrl() const
{
    return MUSESCORE_URL;
}

std::string GlobalConfiguration::museHubWebUrl() const
{
    return MUSEHUB_WEB_URL;
}

bool GlobalConfiguration::highResolutionTimers() const
{
    return settings()->value(HIGH_RESOLUTION_TIMERS).toBool();
}
