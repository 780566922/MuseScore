/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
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
#include "aboutmodel.h"

#include "translation.h"

#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QTimer>
#include <QUrl>

#include "androidupdater.h"

using namespace mu::appshell;

AboutModel::AboutModel(QObject* parent)
    : QObject(parent), muse::Contextable(muse::iocCtxForQmlObject(this))
{
    AndroidUpdater* updater = AndroidUpdater::instance();
    connect(updater, &AndroidUpdater::stateChanged, this, &AboutModel::updateChanged);
    connect(updater, &AndroidUpdater::progressChanged, this, &AboutModel::updateChanged);
    connect(updater, &AndroidUpdater::updateInfoChanged, this, &AboutModel::updateChanged);
    connect(updater, &AndroidUpdater::silentUpdateFound, this, [this]() {
        if (m_notifyOnSilentUpdate && actionsDispatcher()) {
            actionsDispatcher()->dispatch("about-musescore");
        }
    });

    // Check for updates quietly once after startup. If a newer build exists,
    // the window-level AboutModel opens the About dialog so the user sees it.
    QTimer::singleShot(3000, this, [this]() {
        if (m_notifyOnSilentUpdate) {
            AndroidUpdater::instance()->checkForUpdateSilent();
        }
    });
}

QString AboutModel::museScoreVersion() const
{
    return application()->fullVersion().toString();
}

QString AboutModel::authorName() const
{
    return QStringLiteral("b站大伟鼓谱");
}

void AboutModel::openAuthorPage() const
{
    QDesktopServices::openUrl(QUrl(QStringLiteral("https://space.bilibili.com/65320474")));
}

void AboutModel::onAboutOpened()
{
    AndroidUpdater* updater = AndroidUpdater::instance();
    const QString state = updater->state();
    if (state != QStringLiteral("checking") && state != QStringLiteral("downloading")
        && state != QStringLiteral("installing")) {
        updater->checkForUpdate();
    }
}

void AboutModel::checkForUpdate()
{
    AndroidUpdater::instance()->checkForUpdate();
}

void AboutModel::downloadAndInstall()
{
    AndroidUpdater::instance()->downloadAndInstall();
}

void AboutModel::ignoreUpdate()
{
    AndroidUpdater::instance()->ignoreThisVersion();
}

QString AboutModel::updateState() const
{
    return AndroidUpdater::instance()->state();
}

QString AboutModel::updateStatusText() const
{
    return AndroidUpdater::instance()->statusText();
}

QString AboutModel::updateLatestVersion() const
{
    return AndroidUpdater::instance()->latestVersion();
}

QString AboutModel::updateReleaseNotes() const
{
    return AndroidUpdater::instance()->releaseNotes();
}

double AboutModel::updateProgress() const
{
    return AndroidUpdater::instance()->progress();
}

bool AboutModel::hasUpdate() const
{
    return AndroidUpdater::instance()->hasUpdate();
}

bool AboutModel::updateBusy() const
{
    return AndroidUpdater::instance()->busy();
}

bool AboutModel::updateInstalling() const
{
    return AndroidUpdater::instance()->state() == QStringLiteral("installing");
}

bool AboutModel::updateDownloadFailed() const
{
    const QString s = AndroidUpdater::instance()->state();
    return s == QStringLiteral("download_failed") || s == QStringLiteral("install_failed");
}

QString AboutModel::museScoreRevision() const
{
    return QString::fromStdString(configuration()->museScoreRevision());
}

QVariantMap AboutModel::museScoreUrl() const
{
    QUrl museScoreUrl(QString::fromStdString(configuration()->museScoreUrl()));
    return makeUrl(museScoreUrl, false);
}

QVariantMap AboutModel::museScoreForumUrl() const
{
    QUrl museScoreForumUrl(QString::fromStdString(configuration()->museScoreForumUrl()));
    return makeUrl(museScoreForumUrl);
}

QVariantMap AboutModel::museScoreContributionUrl() const
{
    QUrl museScoreContributionUrl(QString::fromStdString(configuration()->museScoreContributionUrl()));
    return makeUrl(museScoreContributionUrl);
}

QVariantMap AboutModel::museScorePrivacyPolicyUrl() const
{
    QUrl museScorePrivacyPolicyUrl(QString::fromStdString(updateConfiguration()->museScorePrivacyPolicyUrl()));
    return makeUrl(museScorePrivacyPolicyUrl);
}

QVariantMap AboutModel::musicXMLLicenseUrl() const
{
    QUrl musicXMLLicenseUrl(QString::fromStdString(configuration()->musicXMLLicenseUrl()));
    return makeUrl(musicXMLLicenseUrl);
}

QVariantMap AboutModel::musicXMLLicenseDeedUrl() const
{
    QUrl musicXMLLicenseDeedUrl(QString::fromStdString(configuration()->musicXMLLicenseDeedUrl()));
    return makeUrl(musicXMLLicenseDeedUrl);
}

void AboutModel::copyRevisionToClipboard() const
{
    QApplication::clipboard()->setText(
        QString("OS: %1, Arch.: %2, MuseScore Studio version (%3-bit): %4-%5, revision: github-musescore-musescore-%6")
        .arg(QSysInfo::prettyProductName()
             + ((QSysInfo::productType() == "windows" && (QSysInfo::productVersion() == "10" || QSysInfo::productVersion() == "11"))
                ? " or later" : ""))
        .arg(QSysInfo::currentCpuArchitecture())
        .arg(QSysInfo::WordSize)
        .arg(QString(application()->fullVersion().toString()))
        .arg(application()->build())
        .arg(application()->revision()));
}

void AboutModel::toggleDevMode()
{
    globalConfiguration()->setDevModeEnabled(!globalConfiguration()->devModeEnabled());
}

QVariantMap AboutModel::makeUrl(const QUrl& url, bool showPath) const
{
    QVariantMap urlMap;
    urlMap["url"] = url.toString();
    urlMap["displayName"] = showPath ? url.host() + url.path() : url.host();

    return urlMap;
}
