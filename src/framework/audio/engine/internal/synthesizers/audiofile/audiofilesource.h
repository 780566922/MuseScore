/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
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

#include <atomic>
#include <memory>

#include "../../codecs/audiodecoder.h"
#include "../abstractsynthesizer.h"

namespace muse::audio::synth {
class AudioFileSource : public AbstractSynthesizer
{
public:
    AudioFileSource(const audio::AudioInputParams& params, const modularity::ContextPtr& iocCtx);

    void setAudioData(const std::shared_ptr<codec::AudioData>& data);
    void setTimelineStart(secs_t startSec);
    void setTrim(secs_t inSec, secs_t outSec);

    std::string name() const override;
    AudioSourceType type() const override;
    bool isValid() const override;

    void setOutputSpec(const OutputSpec& spec) override;

    const mpe::PlaybackData& playbackData() const override;

    bool isActive() const override;
    void setIsActive(bool active) override;

    msecs_t playbackPosition() const override;
    void setPlaybackPosition(const msecs_t newPosition) override;

    void flushSound() override;

    unsigned int audioChannelsCount() const override;
    async::Channel<unsigned int> audioChannelsCountChanged() const override;
    samples_t process(float* buffer, samples_t samplesPerChannel) override;

protected:
    void setupSound(const mpe::PlaybackSetupData& setupData) override;
    void setupEvents(const mpe::PlaybackData& playbackData) override;

private:
    void readFrame(double frame, float* out, audioch_t outChannels) const;

    std::shared_ptr<codec::AudioData> m_data;

    OutputSpec m_outputSpec;

    secs_t m_timelineStart = 0.0;
    secs_t m_inSec = 0.0;
    secs_t m_outSec = -1.0;
    secs_t m_positionSec = 0.0;

    bool m_active = false;
    mpe::PlaybackData m_playbackData;
    async::Channel<unsigned int> m_channelsCountChanged;
};
}
