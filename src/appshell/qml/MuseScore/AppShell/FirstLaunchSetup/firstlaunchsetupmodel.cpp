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
#include "firstlaunchsetupmodel.h"

#include "translation.h"
#include "global/async/async.h"

using namespace muse;
using namespace mu;
using namespace mu::appshell;

FirstLaunchSetupModel::FirstLaunchSetupModel(QObject* parent)
    : QObject(parent), muse::Contextable(muse::iocCtxForQmlObject(this))
{
#ifdef Q_OS_ANDROID
    // Learn is stubbed on Android; land on the Scores home instead of the
    // English "Learn Page Stub" placeholder opened as the tutorial background.
    const std::string tutorialsBackground = "musescore://home";
#else
    const std::string tutorialsBackground = "musescore://home?section=learn";
#endif

    m_pages = {
        Page { "ThemesPage.qml", "musescore://notation" },
        Page { "PlaybackPage.qml", "musescore://notation" },
        Page { "TutorialsPage.qml", tutorialsBackground }
    };
}

void FirstLaunchSetupModel::load()
{
    setCurrentPageIndex(0);
}

int FirstLaunchSetupModel::numberOfPages() const
{
    return m_pages.size();
}

int FirstLaunchSetupModel::currentPageIndex() const
{
    return m_currentPageIndex;
}

QVariantMap FirstLaunchSetupModel::Page::toMap() const
{
    return {
        { "url", url },
    };
}

QVariantMap FirstLaunchSetupModel::currentPage() const
{
    if (m_currentPageIndex < 0 || m_currentPageIndex >= m_pages.size()) {
        return {};
    }

    return m_pages.at(m_currentPageIndex).toMap();
}

bool FirstLaunchSetupModel::canGoBack() const
{
    return m_currentPageIndex > 0;
}

bool FirstLaunchSetupModel::canGoForward() const
{
    return m_currentPageIndex < m_pages.size() - 1;
}

bool FirstLaunchSetupModel::canFinish() const
{
    return m_currentPageIndex == m_pages.size() - 1;
}

void FirstLaunchSetupModel::setCurrentPageIndex(int index)
{
    if (index == m_currentPageIndex || index < 0 || index >= m_pages.size()) {
        return;
    }

    m_currentPageIndex = index;
    emit currentPageChanged();

    async::Async::call(this, [this]() {
        interactive()->open(m_pages.at(m_currentPageIndex).backgroundUri);
    });
}

bool FirstLaunchSetupModel::askAboutClosingEarly()
{
#ifdef Q_OS_ANDROID
    const std::string androidTitle = "确定要退出首次设置吗？";
    const std::string androidBody = "退出后将跳过首次设置，之后可在「帮助 → 使用帮助」查看操作说明。";
    const IInteractive::Text androidText(androidBody, IInteractive::TextFormat::PlainText);
    const IInteractive::ButtonDatas androidButtons {
        interactive()->buttonData(IInteractive::Button::Cancel),
        interactive()->buttonData(IInteractive::Button::Continue)
    };
    IInteractive::Result androidResult = interactive()->warningSync(androidTitle, androidText, androidButtons,
                                                                    int(IInteractive::Button::Cancel));
    return androidResult.standardButton() == IInteractive::Button::Cancel;
#endif

    const std::string title = muse::trc("appshell/gettingstarted", "Are you sure you want to cancel?");
    const std::string body = muse::trc("appshell/gettingstarted",
                                       "If you choose to cancel, then be sure to check out our free "
                                       "MuseSounds playback libraries on MuseHub.");
    const IInteractive::Text text(body, IInteractive::TextFormat::PlainText);

    static constexpr int visitMuseHubBtnId = int(IInteractive::Button::CustomButton) + 1;
    const IInteractive::ButtonData visitMuseHubBtn {
        visitMuseHubBtnId,
        muse::trc("appshell/gettingstarted", "Visit MuseHub"),
        false,
        false,
#ifdef Q_OS_WINDOWS
        IInteractive::ApplyRole
#else
        IInteractive::AcceptRole
#endif
    };

    const IInteractive::ButtonData keepGoingBtn {
        IInteractive::Button::Continue,
        muse::trc("appshell/gettingstarted", "Keep going"),
        true,
        false,
#ifdef Q_OS_WINDOWS
        IInteractive::AcceptRole
#else
        IInteractive::ContinueRole
#endif
    };

    const IInteractive::ButtonDatas buttons {
        interactive()->buttonData(IInteractive::Button::Cancel), visitMuseHubBtn, keepGoingBtn
    };

    IInteractive::Result result = interactive()->warningSync(title, text, buttons, int(IInteractive::Button::Cancel));

    if (result.isButton(visitMuseHubBtnId)) {
        museHubLauncher()->open(musesounds::MuseHubPage::FreeMuseSounds, "first_launch");
        return true;
    }

    return result.standardButton() == IInteractive::Button::Cancel;
}

void FirstLaunchSetupModel::finish()
{
    configuration()->setHasCompletedFirstLaunchSetup(true);
}
