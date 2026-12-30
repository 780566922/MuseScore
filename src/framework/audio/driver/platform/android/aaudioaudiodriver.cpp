/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "aaudioaudiodriver.h"

#include <atomic>

#include "log.h"

using namespace muse;
using namespace muse::audio;

AAudioDriver::~AAudioDriver()
{
    close();
}

void AAudioDriver::init()
{
}

std::string AAudioDriver::name() const
{
    return "AAudio";
}

AudioDeviceID AAudioDriver::defaultDevice() const
{
    return DEFAULT_DEVICE_ID;
}

bool AAudioDriver::open(const Spec& spec, Spec* activeSpec)
{
    close();

    AAudioStreamBuilder* builder = nullptr;
    aaudio_result_t result = AAudio_createStreamBuilder(&builder);
    if (result != AAUDIO_OK || !builder) {
        LOGE() << "AAudio_createStreamBuilder failed: " << AAudio_convertResultToText(result);
        return false;
    }

    AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setUsage(builder, AAUDIO_USAGE_MEDIA);
    AAudioStreamBuilder_setContentType(builder, AAUDIO_CONTENT_TYPE_MUSIC);
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setSampleRate(builder, static_cast<int32_t>(spec.output.sampleRate));
    AAudioStreamBuilder_setChannelCount(builder, static_cast<int32_t>(spec.output.audioChannelCount));
    AAudioStreamBuilder_setFramesPerDataCallback(builder, static_cast<int32_t>(spec.output.samplesPerChannel));
    // The AAudio callback runs asynchronously; keep a copy that outlives this open() call.
    m_callbackSpec = spec;
    AAudioStreamBuilder_setDataCallback(builder, &AAudioDriver::dataCallback, &m_callbackSpec);
    AAudioStreamBuilder_setErrorCallback(builder, &AAudioDriver::errorCallback, nullptr);

    result = AAudioStreamBuilder_openStream(builder, &m_stream);
    AAudioStreamBuilder_delete(builder);
    if (result != AAUDIO_OK || !m_stream) {
        LOGE() << "AAudioStreamBuilder_openStream failed: " << AAudio_convertResultToText(result);
        return false;
    }

    m_activeSpec = spec;
    m_activeSpec.output.sampleRate = static_cast<sample_rate_t>(AAudioStream_getSampleRate(m_stream));
    m_activeSpec.output.audioChannelCount = static_cast<audioch_t>(AAudioStream_getChannelCount(m_stream));
    m_activeSpec.output.samplesPerChannel = static_cast<samples_t>(AAudioStream_getFramesPerBurst(m_stream));

    result = AAudioStream_requestStart(m_stream);
    if (result != AAUDIO_OK) {
        LOGE() << "AAudioStream_requestStart failed: " << AAudio_convertResultToText(result);
        close();
        return false;
    }

    m_activeSpecChanged.send(m_activeSpec);
    if (activeSpec) {
        *activeSpec = m_activeSpec;
    }

    LOGI() << "AAudio opened: sampleRate=" << m_activeSpec.output.sampleRate
           << ", channels=" << m_activeSpec.output.audioChannelCount
           << ", framesPerBurst=" << m_activeSpec.output.samplesPerChannel;
    return true;
}

void AAudioDriver::close()
{
    if (!m_stream) {
        return;
    }

    AAudioStream_requestStop(m_stream);
    AAudioStream_close(m_stream);
    m_stream = nullptr;
}

bool AAudioDriver::isOpened() const
{
    return m_stream != nullptr;
}

const IAudioDriver::Spec& AAudioDriver::activeSpec() const
{
    return m_activeSpec;
}

async::Channel<IAudioDriver::Spec> AAudioDriver::activeSpecChanged() const
{
    return m_activeSpecChanged;
}

std::vector<samples_t> AAudioDriver::availableOutputDeviceBufferSizes() const
{
    return { 256, 512, 1024 };
}

std::vector<sample_rate_t> AAudioDriver::availableOutputDeviceSampleRates() const
{
    return { 44100, 48000 };
}

AudioDeviceList AAudioDriver::availableOutputDevices() const
{
    AudioDeviceList list;
    AudioDevice device;
    device.id = DEFAULT_DEVICE_ID;
    device.name = "Default Android Output";
    list.push_back(device);
    return list;
}

async::Notification AAudioDriver::availableOutputDevicesChanged() const
{
    return m_availableOutputDevicesChanged;
}

aaudio_data_callback_result_t AAudioDriver::dataCallback(AAudioStream* /*stream*/, void* userData,
                                                         void* audioData, int32_t numFrames)
{
    const Spec* spec = static_cast<const Spec*>(userData);
    if (!spec || !spec->callback || !audioData || numFrames <= 0) {
        return AAUDIO_CALLBACK_RESULT_STOP;
    }

    // TEMP AUDIO DIAGNOSTIC
    static std::atomic<int> s_callbackCount { 0 };
    if (s_callbackCount.fetch_add(1) == 0) {
        LOGI() << "AAudio dataCallback first call: numFrames=" << numFrames;
    }

    const int len = static_cast<int>(numFrames * spec->output.audioChannelCount * sizeof(float));
    spec->callback(static_cast<uint8_t*>(audioData), len);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

void AAudioDriver::errorCallback(AAudioStream* /*stream*/, void* /*userData*/, aaudio_result_t error)
{
    LOGE() << "AAudio stream error: " << AAudio_convertResultToText(error);
}
