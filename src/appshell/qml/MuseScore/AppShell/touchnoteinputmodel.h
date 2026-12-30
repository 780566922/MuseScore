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
#pragma once

#include <QObject>
#include <QQmlParserStatus>
#include <qqmlintegration.h>

#include "async/asyncable.h"

#include "modularity/ioc.h"
#include "actions/iactionsdispatcher.h"
#include "context/iglobalcontext.h"
#include "notation/inotation.h"

namespace mu::appshell {
//! NOTE: Model behind the touch note pad panel used on touch devices (Android).
//! Bridges QML buttons to the same actions and interaction APIs the desktop
//! keyboard shortcuts use, so behavior stays consistent across platforms.
class TouchNoteInputModel : public QObject, public QQmlParserStatus, public muse::Contextable, public muse::async::Asyncable
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)

    Q_PROPERTY(bool noteInputMode READ noteInputMode NOTIFY noteInputModeChanged)
    //! NOTE: 1-based measure number of the cursor/selection, 0 when nothing is open
    Q_PROPERTY(int currentMeasure READ currentMeasure NOTIFY currentMeasureChanged)
    Q_PROPERTY(int totalMeasures READ totalMeasures NOTIFY totalMeasuresChanged)

    QML_ELEMENT

    muse::ContextInject<context::IGlobalContext> context = { this };
    muse::ContextInject<muse::actions::IActionsDispatcher> dispatcher = { this };

public:
    explicit TouchNoteInputModel(QObject* parent = nullptr);

    bool noteInputMode() const;
    int currentMeasure() const;
    int totalMeasures() const;

    Q_INVOKABLE void dispatch(const QString& actionCode);
    Q_INVOKABLE void toggleNoteInput();
    //! NOTE: direction > 0 moves to the next measure, otherwise to the previous one
    Q_INVOKABLE void moveMeasure(int direction);

signals:
    void noteInputModeChanged();
    void currentMeasureChanged();
    void totalMeasuresChanged();

private:
    void classBegin() override;
    void componentComplete() override {}

    void setNotation(const notation::INotationPtr& notation);
    void updateNoteInputMode();
    void updateCurrentMeasure();
    void updateTotalMeasures();

    notation::INotationPtr m_notation = nullptr;
    bool m_noteInputMode = false;
    int m_currentMeasure = 0;
    int m_totalMeasures = 0;
};
}
