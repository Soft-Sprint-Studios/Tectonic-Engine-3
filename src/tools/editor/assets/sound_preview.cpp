/*
 * MIT License
 *
 * Copyright (c) 2025-2027 Soft Sprint Studios
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#include "sound_preview.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <vector>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

namespace Editor
{
    struct SoundPreview::Impl
    {
        ma_engine engine{};
        bool engineInitialized = false;

        std::vector<float> pcm;
        ma_audio_buffer audioBuffer{};
        ma_sound sound{};
        bool soundInitialized = false;

        void ReleaseSound()
        {
            if (soundInitialized)
            {
                ma_sound_uninit(&sound);
                ma_audio_buffer_uninit(&audioBuffer);
                soundInitialized = false;
            }
            pcm.clear();
        }
    };

    SoundPreview& SoundPreview::Instance()
    {
        static SoundPreview s_instance;
        return s_instance;
    }

    SoundPreview::SoundPreview(QObject* parent) : QObject(parent), m_impl(std::make_unique<Impl>())
    {
        m_pollTimer.setInterval(50);
        connect(&m_pollTimer, &QTimer::timeout, this, &SoundPreview::PollState);
    }

    SoundPreview::~SoundPreview()
    {
        Shutdown();
    }

    bool SoundPreview::EnsureDevice()
    {
        if (m_impl->engineInitialized)
            return true;
        if (m_deviceFailed)
            return false;

        if (!m_shutdownHooked && QCoreApplication::instance())
        {
            m_shutdownHooked = true;
            connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, &SoundPreview::Shutdown);
        }

        if (ma_engine_init(nullptr, &m_impl->engine) != MA_SUCCESS)
        {
            m_deviceFailed = true;
            return false;
        }

        m_impl->engineInitialized = true;
        return true;
    }

    QString SoundPreview::ResolvePath(const QString& gameDir, const QString& rawPath) const
    {
        QString cleaned = QDir::fromNativeSeparators(rawPath.trimmed());
        if (cleaned.isEmpty())
            return QString();
        if (QFileInfo::exists(cleaned))
            return cleaned;
        if (!gameDir.isEmpty())
        {
            QDir base(gameDir);
            QString direct = base.filePath(cleaned);
            if (QFileInfo::exists(direct))
                return direct;
            QString inSounds = base.filePath("sounds/" + cleaned);
            if (QFileInfo::exists(inSounds))
                return inSounds;
        }
        return QString();
    }

    bool SoundPreview::Play(const QString& gameDir, const QString& soundPath, QObject* owner)
    {
        Stop();

        QString fullPath = ResolvePath(gameDir, soundPath);
        if (fullPath.isEmpty())
            return false;

        QFile file(fullPath);
        if (!file.open(QIODevice::ReadOnly))
            return false;
        QByteArray bytes = file.readAll();
        if (bytes.isEmpty())
            return false;

        ma_decoder_config decCfg = ma_decoder_config_init(ma_format_f32, 0, 0);
        ma_decoder decoder;
        if (ma_decoder_init_memory(bytes.constData(), static_cast<size_t>(bytes.size()), &decCfg, &decoder) != MA_SUCCESS)
            return false;

        const ma_uint32 channels = decoder.outputChannels;
        const ma_uint32 sampleRate = decoder.outputSampleRate;
        if (channels == 0 || sampleRate == 0)
        {
            ma_decoder_uninit(&decoder);
            return false;
        }

        std::vector<float> pcm;
        ma_uint64 lengthHint = 0;
        if (ma_decoder_get_length_in_pcm_frames(&decoder, &lengthHint) == MA_SUCCESS && lengthHint > 0)
            pcm.reserve(static_cast<size_t>(lengthHint) * channels);

        ma_uint64 totalFrames = 0;
        const ma_uint64 chunkFrames = 4096;
        std::vector<float> chunk(static_cast<size_t>(chunkFrames) * channels);
        while (true)
        {
            ma_uint64 framesRead = 0;
            ma_result res = ma_decoder_read_pcm_frames(&decoder, chunk.data(), chunkFrames, &framesRead);
            if (framesRead > 0)
            {
                pcm.insert(pcm.end(), chunk.data(), chunk.data() + static_cast<size_t>(framesRead) * channels);
                totalFrames += framesRead;
            }
            if (res != MA_SUCCESS || framesRead < chunkFrames)
                break;
        }

        ma_decoder_uninit(&decoder);

        if (totalFrames == 0 || !EnsureDevice())
            return false;

        m_impl->pcm = std::move(pcm);

        ma_audio_buffer_config bufCfg = ma_audio_buffer_config_init(ma_format_f32, channels, totalFrames, m_impl->pcm.data(), nullptr);
        bufCfg.sampleRate = sampleRate;
        if (ma_audio_buffer_init(&bufCfg, &m_impl->audioBuffer) != MA_SUCCESS)
        {
            m_impl->pcm.clear();
            return false;
        }

        const ma_uint32 flags = MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH;
        if (ma_sound_init_from_data_source(&m_impl->engine, &m_impl->audioBuffer, flags, nullptr, &m_impl->sound) != MA_SUCCESS)
        {
            ma_audio_buffer_uninit(&m_impl->audioBuffer);
            m_impl->pcm.clear();
            return false;
        }

        m_impl->soundInitialized = true;
        ma_sound_start(&m_impl->sound);

        m_playing = true;
        m_owner = owner;
        m_pollTimer.start();
        emit StateChanged(true, m_owner.data());
        return true;
    }

    void SoundPreview::Stop()
    {
        m_pollTimer.stop();
        bool notify = m_playing || !m_owner.isNull();
        m_playing = false;
        m_owner = nullptr;

        if (m_impl)
            m_impl->ReleaseSound();

        if (notify)
            emit StateChanged(false, nullptr);
    }

    void SoundPreview::PollState()
    {
        if (!m_playing || !m_impl || !m_impl->engineInitialized || !m_impl->soundInitialized)
        {
            Stop();
            return;
        }

        if (ma_sound_is_playing(&m_impl->sound) != MA_TRUE)
            Stop();
    }

    void SoundPreview::Shutdown()
    {
        Stop();

        if (m_impl && m_impl->engineInitialized)
        {
            ma_engine_uninit(&m_impl->engine);
            m_impl->engineInitialized = false;
        }
    }
} // namespace Editor
