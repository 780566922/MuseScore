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
#include "touchnoteinputmodel.h"

#include "engraving/dom/input.h"
#include "engraving/dom/measure.h"
#include "notation/inotationelements.h"
#include "notation/inotationinteraction.h"
#include "notation/inotationnoteinput.h"
#include "notation/inotationselection.h"

#include "log.h"

using namespace mu::appshell;
using namespace mu::notation;
using namespace muse;
using namespace muse::actions;

TouchNoteInputModel::TouchNoteInputModel(QObject* parent)
    : QObject(parent), muse::Contextable(muse::iocCtxForQmlObject(this))
{
}

bool TouchNoteInputModel::noteInputMode() const
{
    return m_noteInputMode;
}

int TouchNoteInputModel::currentMeasure() const
{
    return m_currentMeasure;
}

int TouchNoteInputModel::totalMeasures() const
{
    return m_totalMeasures;
}

void TouchNoteInputModel::classBegin()
{
    setNotation(context()->currentNotation());

    context()->currentNotationChanged().onNotify(this, [this]() {
        setNotation(context()->currentNotation());
    });
}

void TouchNoteInputModel::setNotation(const INotationPtr& notation)
{
    if (m_notation == notation) {
        return;
    }

    if (m_notation) {
        m_notation->interaction()->selectionChanged().disconnect(this);
        m_notation->interaction()->noteInput()->noteAdded().disconnect(this);
        m_notation->interaction()->noteInput()->noteInputStarted().disconnect(this);
        m_notation->interaction()->noteInput()->noteInputEnded().disconnect(this);
    }

    m_notation = notation;

    updateNoteInputMode();
    updateCurrentMeasure();
    updateTotalMeasures();

    if (!notation) {
        return;
    }

    notation->interaction()->selectionChanged().onNotify(this, [this]() {
        updateCurrentMeasure();
    });

    notation->interaction()->noteInput()->noteAdded().onNotify(this, [this]() {
        updateCurrentMeasure();
    });

    notation->interaction()->noteInput()->noteInputStarted().onReceive(this, [this](bool) {
        updateNoteInputMode();
    });

    notation->interaction()->noteInput()->noteInputEnded().onNotify(this, [this]() {
        updateNoteInputMode();
    });
}

void TouchNoteInputModel::updateNoteInputMode()
{
    bool mode = m_notation ? m_notation->interaction()->noteInput()->isNoteInputMode() : false;

    if (m_noteInputMode == mode) {
        return;
    }

    m_noteInputMode = mode;
    emit noteInputModeChanged();
}

void TouchNoteInputModel::updateCurrentMeasure()
{
    int index = 0;

    if (m_notation) {
        auto interaction = m_notation->interaction();

        if (interaction->noteInput()->isNoteInputMode()) {
            const engraving::InputState& state = interaction->noteInput()->state();
            const engraving::Segment* segment = state.segment();
            if (segment && segment->measure()) {
                index = static_cast<int>(segment->measure()->index()) + 1;
            }
        }

        if (index <= 0) {
            const auto selection = interaction->selection();
            if (selection && selection->startMeasureBase()) {
                index = static_cast<int>(selection->startMeasureBase()->index()) + 1;
            }
        }
    }

    if (m_currentMeasure == index) {
        return;
    }

    m_currentMeasure = index;
    emit currentMeasureChanged();
}

void TouchNoteInputModel::updateTotalMeasures()
{
    int total = 0;

    if (m_notation && m_notation->elements() && m_notation->elements()->msScore()) {
        total = static_cast<int>(m_notation->elements()->msScore()->nmeasures());
    }

    if (m_totalMeasures == total) {
        return;
    }

    m_totalMeasures = total;
    emit totalMeasuresChanged();
}

void TouchNoteInputModel::dispatch(const QString& actionCode)
{
    if (!dispatcher()) {
        LOGW() << "No actions dispatcher";
        return;
    }

    dispatcher()->dispatch(actionCode.toStdString());
}

void TouchNoteInputModel::toggleNoteInput()
{
    dispatch("note-input");
}

void TouchNoteInputModel::moveMeasure(int direction)
{
    if (!m_notation) {
        return;
    }

    auto interaction = m_notation->interaction();
    interaction->moveSelection(direction > 0 ? MoveDirection::Right : MoveDirection::Left, MoveSelectionType::Measure);

    updateCurrentMeasure();
}
