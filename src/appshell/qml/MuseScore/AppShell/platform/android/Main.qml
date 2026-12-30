/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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

//! NOTE: Android "hard port" shell, mirroring the desktop layout:
//! a full menu bar row at the top (same AppMenuBar as Windows/Linux desktop),
//! with the dock window content below. Keyboard & mouse are the primary input,
//! like WPS PC edition on Android tablets.

import QtQuick

import Muse.Ui
import Muse.UiComponents

import MuseScore.AppShell

AppWindow {
    id: root

    Component.onCompleted: {
        window.init()
    }

    //! NOTE: Same in-window menu bar as Windows/Linux desktop. There is no
    //! native global menu on Android, so the QML menu bar is always used.
    //! On narrow screens (phone portrait) the full menu is wider than the
    //! window, so allow horizontal scrolling to keep every menu reachable.
    Flickable {
        id: menuFlickable

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: appMenuBar.height

        contentWidth: appMenuBar.width
        contentHeight: appMenuBar.height
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        AppMenuBar {
            id: appMenuBar

            appWindow: root
        }
    }

    WindowContent {
        id: window

        anchors.top: menuFlickable.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
    }
}
