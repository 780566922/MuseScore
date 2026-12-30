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

#pragma once

#include <QObject>
#include <qqmlintegration.h>

#include "modularity/ioc.h"
#include "iappshellconfiguration.h"
#include "update/iupdateconfiguration.h"
#include "global/iglobalconfiguration.h"
#include "global/iapplication.h"
#include "actions/iactionsdispatcher.h"

class QUrl;

namespace mu::appshell {
class AboutModel : public QObject, public muse::Contextable
{
    Q_OBJECT

    QML_ELEMENT

    muse::GlobalInject<IAppShellConfiguration> configuration;
    muse::GlobalInject<muse::update::IUpdateConfiguration> updateConfiguration;
    muse::GlobalInject<muse::IGlobalConfiguration> globalConfiguration;
    muse::ContextInject<muse::IApplication> application = { this };
    muse::ContextInject<muse::actions::IActionsDispatcher> actionsDispatcher = { this };

    Q_PROPERTY(QString updateState READ updateState NOTIFY updateChanged)
    Q_PROPERTY(QString updateStatusText READ updateStatusText NOTIFY updateChanged)
    Q_PROPERTY(QString updateLatestVersion READ updateLatestVersion NOTIFY updateChanged)
    Q_PROPERTY(QString updateReleaseNotes READ updateReleaseNotes NOTIFY updateChanged)
    Q_PROPERTY(double updateProgress READ updateProgress NOTIFY updateChanged)
    Q_PROPERTY(bool hasUpdate READ hasUpdate NOTIFY updateChanged)
    Q_PROPERTY(bool updateBusy READ updateBusy NOTIFY updateChanged)
    Q_PROPERTY(bool updateInstalling READ updateInstalling NOTIFY updateChanged)
    Q_PROPERTY(bool updateDownloadFailed READ updateDownloadFailed NOTIFY updateChanged)
    Q_PROPERTY(bool notifyOnSilentUpdate READ notifyOnSilentUpdate WRITE setNotifyOnSilentUpdate)

public:
    explicit AboutModel(QObject* parent = nullptr);

    Q_INVOKABLE QString museScoreVersion() const;
    Q_INVOKABLE QString museScoreRevision() const;
    Q_INVOKABLE QVariantMap museScoreUrl() const;
    Q_INVOKABLE QVariantMap museScoreForumUrl() const;
    Q_INVOKABLE QVariantMap museScoreContributionUrl() const;
    Q_INVOKABLE QVariantMap museScorePrivacyPolicyUrl() const;

    Q_INVOKABLE QVariantMap musicXMLLicenseUrl() const;
    Q_INVOKABLE QVariantMap musicXMLLicenseDeedUrl() const;

    Q_INVOKABLE QString authorName() const;
    Q_INVOKABLE void openAuthorPage() const;

    Q_INVOKABLE void onAboutOpened();
    Q_INVOKABLE void checkForUpdate();
    Q_INVOKABLE void downloadAndInstall();
    Q_INVOKABLE void ignoreUpdate();

    QString updateState() const;
    QString updateStatusText() const;
    QString updateLatestVersion() const;
    QString updateReleaseNotes() const;
    double updateProgress() const;
    bool hasUpdate() const;
    bool updateBusy() const;
    bool updateInstalling() const;
    bool updateDownloadFailed() const;

    Q_INVOKABLE void copyRevisionToClipboard() const;

    Q_INVOKABLE void toggleDevMode();

    bool notifyOnSilentUpdate() const { return m_notifyOnSilentUpdate; }
    void setNotifyOnSilentUpdate(bool notify) { m_notifyOnSilentUpdate = notify; }

signals:
    void updateChanged();

private:
    bool m_notifyOnSilentUpdate = false;

private:
    QVariantMap makeUrl(const QUrl& url, bool showPath = true) const;
};
}
