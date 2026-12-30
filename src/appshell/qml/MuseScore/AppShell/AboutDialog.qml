/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021-2024 MuseScore Limited and others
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

import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

import MuseScore.AppShell

StyledDialogView {
    id: root

    title: qsTrc("appshell/about", "About MuseScore Studio")

    contentHeight: Qt.platform.os === "android" ? 760 : 520
    contentWidth: 540

    AboutModel {
        id: aboutModel
    }

    Component.onCompleted: {
        aboutModel.onAboutOpened()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        ColumnLayout {
            id: content

            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 18
            Layout.leftMargin: 36
            Layout.rightMargin: 36

            spacing: 12

            Image {
                id: logo
                Layout.alignment: Qt.AlignHCenter

                source: "resources/mu_logo.svg"
                sourceSize: Qt.size(76, 76)

                MouseArea {
                    anchors.fill: parent

                    property int clickCount: 0

                    onClicked: {
                        clickCount++

                        if (clickCount % 3 == 0) {
                            aboutModel.toggleDevMode()
                        }
                    }
                }
            }

            Column {
                spacing: 4
                Layout.fillWidth: true

                StyledTextLabel {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "MuseScore Studio 安卓版"
                    font: ui.theme.bodyBoldFont
                }

                StyledTextLabel {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: qsTrc("appshell/about", "Version:") + " " + aboutModel.museScoreVersion()
                    font: ui.theme.bodyBoldFont
                }

                StyledTextLabel {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "作者：" + aboutModel.authorName()
                }
            }

            FlatButton {
                Layout.alignment: Qt.AlignHCenter
                text: "作者主页（" + aboutModel.authorName() + "）"
                onClicked: {
                    aboutModel.openAuthorPage()
                }
            }

            StyledTextLabel {
                Layout.fillWidth: true
                text: "有问题可以在 B 站私信，或在视频下方留言。\n本软件基于 MuseScore Studio 修改，按 GNU 通用公共许可证第 3 版发布。"
                wrapMode: Text.WordWrap
                maximumLineCount: 3
                horizontalAlignment: Text.AlignHCenter
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: "#22444444"
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                StyledTextLabel {
                    text: "版本更新"
                    font: ui.theme.bodyBoldFont
                }

                StyledTextLabel {
                    Layout.fillWidth: true
                    text: aboutModel.updateStatusText
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }

                StyledTextLabel {
                    Layout.fillWidth: true
                    visible: aboutModel.hasUpdate && aboutModel.updateState === "available"
                             && aboutModel.updateReleaseNotes.length > 0
                    text: aboutModel.updateReleaseNotes
                    wrapMode: Text.WordWrap
                    maximumLineCount: 3
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 8
                    visible: aboutModel.updateState === "downloading"
                    radius: 4
                    color: "#33444444"

                    Rectangle {
                        anchors.left: parent.left
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        width: parent.width * Math.max(0, Math.min(1, aboutModel.updateProgress / 100))
                        radius: 4
                        color: "#1177dd"
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    FlatButton {
                        visible: !aboutModel.updateBusy && !aboutModel.updateInstalling
                        text: "检查更新"
                        onClicked: {
                            aboutModel.checkForUpdate()
                        }
                    }

                    FlatButton {
                        visible: aboutModel.hasUpdate && aboutModel.updateState === "available"
                        text: "下载并安装"
                        onClicked: {
                            aboutModel.downloadAndInstall()
                        }
                    }

                    FlatButton {
                        visible: aboutModel.updateDownloadFailed
                        text: "重试下载"
                        onClicked: {
                            aboutModel.downloadAndInstall()
                        }
                    }

                    FlatButton {
                        visible: aboutModel.hasUpdate && aboutModel.updateState === "available"
                        text: "忽略此版本"
                        onClicked: {
                            aboutModel.ignoreUpdate()
                            root.hide()
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            Layout.rightMargin: 16
            Layout.bottomMargin: 12

            spacing: 12

            FlatButton {
                text: qsTrc("global", "OK")

                onClicked: {
                    root.hide()
                }
            }
        }
    }
}
