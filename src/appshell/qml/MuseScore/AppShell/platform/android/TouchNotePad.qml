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
pragma ComponentBehavior: Bound

import QtQuick

import Muse.Ui
import Muse.UiComponents

import MuseScore.AppShell

// Touch-friendly bottom note pad. Lets users enter notes measure by measure:
// tap the score (or use the measure navigation buttons) to place the input
// cursor, then tap pitches. Works together with pinch-zoom on the notation view.
Rectangle {
    id: root

    property bool open: false

    readonly property int buttonHeight: 56
    readonly property int buttonWidth: 64

    width: parent.width
    height: open ? padColumn.implicitHeight + 24 : 0
    visible: height > 0
    color: ui.theme.backgroundPrimaryColor
    clip: true

    Behavior on height {
        NumberAnimation { duration: 150 }
    }

    TouchNoteInputModel {
        id: padModel
    }

    Column {
        id: padColumn

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 12

        width: parent.width
        spacing: 8

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8

            FlatButton {
                width: root.buttonWidth
                height: root.buttonHeight

                icon: IconCode.UNDO
                onClicked: padModel.dispatch("action://notation/undo")
            }

            FlatButton {
                width: root.buttonWidth
                height: root.buttonHeight

                icon: IconCode.REDO
                onClicked: padModel.dispatch("action://notation/redo")
            }

            FlatButton {
                width: root.buttonWidth * 2
                height: root.buttonHeight

                accentButton: padModel.noteInputMode
                text: padModel.noteInputMode
                      ? qsTrc("appshell", "Note input: ON")
                      : qsTrc("appshell", "Note input")
                onClicked: padModel.toggleNoteInput()
            }

            FlatButton {
                width: root.buttonWidth
                height: root.buttonHeight

                icon: IconCode.NOTE_QUARTER
                text: padModel.currentMeasure > 0
                      ? padModel.currentMeasure + "/" + padModel.totalMeasures
                      : qsTrc("appshell", "No score")
                onClicked: {
                    padModel.dispatch("select-next-measure")
                }
            }
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8

            Repeater {
                model: [
                    { "action": "prev-measure", "label": qsTrc("appshell", "◀ Measure") },
                    { "action": "next-measure", "label": qsTrc("appshell", "Measure ▶") }
                ]

                FlatButton {
                    required property var modelData

                    width: root.buttonWidth * 2.5
                    height: root.buttonHeight

                    text: modelData.label
                    onClicked: {
                        if (modelData.action === "prev-measure") {
                            padModel.moveMeasure(-1)
                        } else {
                            padModel.moveMeasure(1)
                        }
                    }
                }
            }
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8

            Repeater {
                model: [
                    { "action": "pad-note-1", "icon": IconCode.NOTE_WHOLE },
                    { "action": "pad-note-2", "icon": IconCode.NOTE_HALF },
                    { "action": "pad-note-4", "icon": IconCode.NOTE_QUARTER },
                    { "action": "pad-note-8", "icon": IconCode.NOTE_8TH },
                    { "action": "pad-note-16", "icon": IconCode.NOTE_16TH },
                    { "action": "pad-note-32", "icon": IconCode.NOTE_32ND }
                ]

                FlatButton {
                    required property var modelData

                    width: root.buttonWidth
                    height: root.buttonHeight

                    icon: modelData.icon
                    onClicked: padModel.dispatch(modelData.action)
                }
            }
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8

            Repeater {
                model: ["C", "D", "E", "F", "G", "A", "B"]

                FlatButton {
                    required property string modelData

                    width: root.buttonWidth
                    height: root.buttonHeight

                    text: modelData
                    onClicked: padModel.dispatch("note-" + modelData.toLowerCase())
                }
            }
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8

            Repeater {
                model: [
                    { "action": "sharp", "icon": IconCode.ACCIDENTAL_SHARP },
                    { "action": "flat", "icon": IconCode.FLAT },
                    { "action": "nat", "icon": IconCode.NATURAL },
                    { "action": "pad-dot", "icon": IconCode.NOTE_DOTTED },
                    { "action": "pad-rest", "icon": IconCode.REST }
                ]

                FlatButton {
                    required property var modelData

                    width: root.buttonWidth
                    height: root.buttonHeight

                    icon: modelData.icon
                    onClicked: padModel.dispatch(modelData.action)
                }
            }
        }
    }
}
