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
#include "sound.h"
#include "console.h"
#include "cvar.h"
#include "dsp.h"
#include "filesystem.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

namespace Sound
{
    CVar s_volume("s_volume", "1.0", "Master audio volume.", CVAR_SAVE);
    CVar s_mute("s_mute", "0", "Mute all audio output.", CVAR_SAVE);

    struct CachedClip
    {
        std::vector<float> pcm;
        ma_uint32 channels = 1;
        ma_uint32 sampleRate = 44100;
        ma_uint64 frameCount = 0;
    };

    struct ReverbNode
    {
        ma_node_base base{};
        std::atomic<int> targetStyle{0};

        float currentWet = 0.0f;
        float currentDry = 1.0f;
        float currentFeedback = 0.0f;
        float currentDamp = 0.5f;
        bool needsClear = false;

        ma_uint32 channels = 2;
        ma_uint32 sampleRate = 48000;

        static constexpr int kNumCombs = 4;
        static constexpr int kNumAllpasses = 2;

        struct DelayLine
        {
            std::vector<float> buffer;
            size_t index = 0;
            float filterStore = 0.0f;

            void Reset(size_t size)
            {
                buffer.assign(std::max<size_t>(size, 1), 0.0f);
                index = 0;
                filterStore = 0.0f;
            }

            void Clear()
            {
                std::fill(buffer.begin(), buffer.end(), 0.0f);
                index = 0;
                filterStore = 0.0f;
            }
        };

        struct ChannelState
        {
            DelayLine preDelay;
            DelayLine combs[kNumCombs];
            DelayLine allpasses[kNumAllpasses];
        };

        std::vector<ChannelState> channelStates;
    };

    static void ReverbNode_ProcessPCMFrames(ma_node* pNode, const float** ppFramesIn, ma_uint32* pFrameCountIn, float** ppFramesOut,
                                            ma_uint32* pFrameCountOut)
    {
        ReverbNode* node = reinterpret_cast<ReverbNode*>(pNode);
        ma_uint32 frameCount = *pFrameCountOut;
        if (ppFramesIn != nullptr && ppFramesIn[0] != nullptr && pFrameCountIn != nullptr)
            frameCount = std::min(frameCount, *pFrameCountIn);
        auto finishCounts = [&]()
        {
            if (pFrameCountIn != nullptr)
                *pFrameCountIn = (ppFramesIn != nullptr && ppFramesIn[0] != nullptr) ? frameCount : 0;
            *pFrameCountOut = frameCount;
        };

        const float* pIn = (ppFramesIn != nullptr) ? ppFramesIn[0] : nullptr;
        float* pOut = ppFramesOut[0];
        const ma_uint32 channels = node->channels;
        const ma_uint32 activeChannels = std::min<ma_uint32>(channels, 32);

        const int style = node->targetStyle.load(std::memory_order_acquire);
        const DSP::ReverbParams& p = DSP::GetPreset(style);

        const float tgtWet = p.enabled ? std::clamp(p.wet, 0.0f, 1.0f) : 0.0f;
        const float tgtDry = p.enabled ? std::clamp(p.dry, 0.0f, 1.0f) : 1.0f;
        const float tgtFeedback = p.enabled ? std::clamp(0.70f + 0.27f * p.roomSize, 0.0f, 0.97f) : 0.0f;
        const float tgtDamp = std::clamp(p.damping, 0.0f, 0.95f);
        const float tgtWidth = std::clamp(p.width, 0.0f, 1.0f);

        if (!p.enabled && node->currentWet < 1e-5f)
        {
            node->currentWet = 0.0f;
            node->currentDry = 1.0f;
            if (node->needsClear)
            {
                for (auto& cs : node->channelStates)
                {
                    cs.preDelay.Clear();
                    for (auto& c : cs.combs)
                        c.Clear();
                    for (auto& a : cs.allpasses)
                        a.Clear();
                }
                node->needsClear = false;
            }
            if (pIn != nullptr)
            {
                if (pOut != pIn)
                    std::memcpy(pOut, pIn, static_cast<size_t>(frameCount) * channels * sizeof(float));
            }
            else
            {
                std::memset(pOut, 0, static_cast<size_t>(frameCount) * channels * sizeof(float));
            }
            finishCounts();
            return;
        }

        node->needsClear = true;
        const float smooth = 1.0f - std::exp(-1.0f / (0.05f * static_cast<float>(std::max<ma_uint32>(node->sampleRate, 1))));
        const size_t maxPreDelay = node->channelStates.empty() ? 1 : node->channelStates[0].preDelay.buffer.size();
        const size_t preDelaySamples = std::min(
            maxPreDelay - 1, static_cast<size_t>(std::clamp(p.preDelayMs, 0.0f, 100.0f) * 0.001f * static_cast<float>(node->sampleRate)));

        float frameWet[32]{};

        for (ma_uint32 f = 0; f < frameCount; ++f)
        {
            node->currentWet += (tgtWet - node->currentWet) * smooth;
            node->currentDry += (tgtDry - node->currentDry) * smooth;
            node->currentFeedback += (tgtFeedback - node->currentFeedback) * smooth;
            node->currentDamp += (tgtDamp - node->currentDamp) * smooth;

            for (ma_uint32 c = 0; c < activeChannels; ++c)
            {
                auto& cs = node->channelStates[c];
                const float drySample = (pIn != nullptr) ? pIn[f * channels + c] : 0.0f;

                float preOut = drySample;
                if (preDelaySamples > 0)
                {
                    const size_t bufSize = cs.preDelay.buffer.size();
                    const size_t readIdx = (cs.preDelay.index + bufSize - preDelaySamples) % bufSize;
                    preOut = cs.preDelay.buffer[readIdx];
                    cs.preDelay.buffer[cs.preDelay.index] = drySample;
                    cs.preDelay.index = (cs.preDelay.index + 1) % bufSize;
                }

                float wetSum = 0.0f;
                for (int k = 0; k < ReverbNode::kNumCombs; ++k)
                {
                    auto& comb = cs.combs[k];
                    const float delayed = comb.buffer[comb.index];
                    comb.filterStore = delayed * (1.0f - node->currentDamp) + comb.filterStore * node->currentDamp;
                    if (std::abs(comb.filterStore) < 1e-15f)
                        comb.filterStore = 0.0f;
                    float nextVal = preOut + comb.filterStore * node->currentFeedback;
                    if (std::abs(nextVal) < 1e-15f)
                        nextVal = 0.0f;
                    comb.buffer[comb.index] = nextVal;
                    comb.index = (comb.index + 1) % comb.buffer.size();
                    wetSum += delayed;
                }
                wetSum *= 0.25f;

                for (int k = 0; k < ReverbNode::kNumAllpasses; ++k)
                {
                    auto& ap = cs.allpasses[k];
                    const float bufOut = ap.buffer[ap.index];
                    const float outVal = -wetSum + bufOut;
                    float nextVal = wetSum + bufOut * 0.5f;
                    if (std::abs(nextVal) < 1e-15f)
                        nextVal = 0.0f;
                    ap.buffer[ap.index] = nextVal;
                    ap.index = (ap.index + 1) % ap.buffer.size();
                    wetSum = outVal;
                }

                frameWet[c] = wetSum;
            }

            if (activeChannels >= 2)
            {
                const float mono = 0.5f * (frameWet[0] + frameWet[1]);
                frameWet[0] = mono + (frameWet[0] - mono) * tgtWidth;
                frameWet[1] = mono + (frameWet[1] - mono) * tgtWidth;
            }

            for (ma_uint32 c = 0; c < channels; ++c)
            {
                const float drySample = (pIn != nullptr) ? pIn[f * channels + c] : 0.0f;
                const float wetSample = (c < activeChannels) ? frameWet[c] : 0.0f;
                pOut[f * channels + c] = drySample * node->currentDry + wetSample * node->currentWet;
            }
        }
        finishCounts();
    }

    static ma_node_vtable g_reverbNodeVTable = {ReverbNode_ProcessPCMFrames, nullptr, 1, 1, MA_NODE_FLAG_CONTINUOUS_PROCESSING};

    static ma_engine s_engine;
    static ma_sound_group s_masterGroup;
    static ReverbNode s_reverbNode;
    static bool s_initialized = false;
    static bool s_reverbReady = false;
    static std::unordered_map<std::string, std::shared_ptr<CachedClip>> s_bufferCache;

    struct AudioSource::Impl
    {
        std::shared_ptr<CachedClip> clip;
        std::string loadedPath;
        ma_audio_buffer audioBuffer{};
        ma_sound sound{};
        bool soundInitialized = false;

        bool spatialized = true;
        float volume = 1.0f;
        float pitch = 1.0f;
        glm::vec3 position{0.0f};
        float refDist = 1.0f;
        float maxDist = 100.0f;
        bool looping = false;

        void ApplyProperties()
        {
            if (!soundInitialized)
                return;
            ma_sound_set_spatialization_enabled(&sound, spatialized ? MA_TRUE : MA_FALSE);
            ma_sound_set_positioning(&sound, spatialized ? ma_positioning_absolute : ma_positioning_relative);
            ma_sound_set_position(&sound, position.x, position.y, position.z);
            ma_sound_set_attenuation_model(&sound, ma_attenuation_model_linear);
            ma_sound_set_min_distance(&sound, std::max(0.01f, refDist));
            ma_sound_set_max_distance(&sound, std::max(std::max(0.01f, refDist), maxDist));
            ma_sound_set_rolloff(&sound, 1.0f);
            ma_sound_set_volume(&sound, volume);
            ma_sound_set_pitch(&sound, std::max(0.01f, pitch));
            ma_sound_set_looping(&sound, looping ? MA_TRUE : MA_FALSE);
        }

        void ReleaseSound()
        {
            if (soundInitialized)
            {
                ma_sound_uninit(&sound);
                ma_audio_buffer_uninit(&audioBuffer);
                soundInitialized = false;
            }
            loadedPath.clear();
            clip.reset();
        }
    };

    struct SourceRegistry
    {
        std::mutex mutex;
        std::unordered_map<void*, void (*)(void*)> sources;
        static inline bool alive = false;

        SourceRegistry()
        {
            alive = true;
        }
        ~SourceRegistry()
        {
            alive = false;
        }
    };

    static SourceRegistry& GetSourceRegistry()
    {
        static SourceRegistry reg;
        return reg;
    }

    static std::shared_ptr<CachedClip> LoadClip(const std::string& fileName)
    {
        auto it = s_bufferCache.find(fileName);
        if (it != s_bufferCache.end())
            return it->second;

        std::vector<uint8_t> fileData = Filesystem::ReadBinary(fileName);
        if (fileData.empty())
        {
            Console::Warn("Sound: Failed to find or load " + fileName);
            return nullptr;
        }

        ma_decoder_config decCfg = ma_decoder_config_init(ma_format_f32, 0, 0);
        ma_decoder decoder;
        if (ma_decoder_init_memory(fileData.data(), fileData.size(), &decCfg, &decoder) != MA_SUCCESS)
        {
            Console::Warn("Sound: Failed to decode " + fileName);
            return nullptr;
        }

        auto clip = std::make_shared<CachedClip>();
        clip->channels = decoder.outputChannels;
        clip->sampleRate = decoder.outputSampleRate;

        ma_uint64 lengthHint = 0;
        if (ma_decoder_get_length_in_pcm_frames(&decoder, &lengthHint) == MA_SUCCESS && lengthHint > 0)
            clip->pcm.reserve(static_cast<size_t>(lengthHint) * clip->channels);

        const ma_uint64 chunkFrames = 4096;
        std::vector<float> chunk(static_cast<size_t>(chunkFrames) * clip->channels);
        while (true)
        {
            ma_uint64 framesRead = 0;
            ma_result res = ma_decoder_read_pcm_frames(&decoder, chunk.data(), chunkFrames, &framesRead);
            if (framesRead > 0)
            {
                clip->pcm.insert(clip->pcm.end(), chunk.data(), chunk.data() + static_cast<size_t>(framesRead) * clip->channels);
                clip->frameCount += framesRead;
            }
            if (res != MA_SUCCESS || framesRead < chunkFrames)
                break;
        }

        ma_decoder_uninit(&decoder);

        if (clip->frameCount == 0)
        {
            Console::Warn("Sound: Empty audio stream in " + fileName);
            return nullptr;
        }

        s_bufferCache[fileName] = clip;
        return clip;
    }

    static bool InitReverbNode()
    {
        const ma_uint32 ch = ma_engine_get_channels(&s_engine);
        const ma_uint32 sr = ma_engine_get_sample_rate(&s_engine);
        s_reverbNode.channels = ch;
        s_reverbNode.sampleRate = sr;
        s_reverbNode.targetStyle.store(0, std::memory_order_relaxed);
        s_reverbNode.currentWet = 0.0f;
        s_reverbNode.currentDry = 1.0f;
        s_reverbNode.currentFeedback = 0.0f;
        s_reverbNode.currentDamp = 0.5f;
        s_reverbNode.needsClear = false;

        const double scale = static_cast<double>(sr) / 44100.0;
        static const int kCombBase[ReverbNode::kNumCombs] = {1310, 1636, 1812, 1928};
        static const int kAllpassBase[ReverbNode::kNumAllpasses] = {225, 556};

        const ma_uint32 allocCh = std::min<ma_uint32>(ch, 32);
        s_reverbNode.channelStates.resize(allocCh);
        for (ma_uint32 c = 0; c < allocCh; ++c)
        {
            const int stereoSpread = (c & 1) ? 23 : 0;
            auto& cs = s_reverbNode.channelStates[c];
            cs.preDelay.Reset(static_cast<size_t>(sr / 10) + 1);
            for (int k = 0; k < ReverbNode::kNumCombs; ++k)
                cs.combs[k].Reset(static_cast<size_t>(std::lround((kCombBase[k] + stereoSpread) * scale)));
            for (int k = 0; k < ReverbNode::kNumAllpasses; ++k)
                cs.allpasses[k].Reset(static_cast<size_t>(std::lround((kAllpassBase[k] + stereoSpread) * scale)));
        }

        ma_uint32 inCh = ch;
        ma_uint32 outCh = ch;
        ma_node_config nodeCfg = ma_node_config_init();
        nodeCfg.vtable = &g_reverbNodeVTable;
        nodeCfg.pInputChannels = &inCh;
        nodeCfg.pOutputChannels = &outCh;

        if (ma_node_init(ma_engine_get_node_graph(&s_engine), &nodeCfg, nullptr, &s_reverbNode.base) != MA_SUCCESS)
            return false;
        if (ma_node_attach_output_bus(&s_reverbNode.base, 0, ma_engine_get_endpoint(&s_engine), 0) != MA_SUCCESS)
        {
            ma_node_uninit(&s_reverbNode.base, nullptr);
            return false;
        }

        const ma_uint32 groupFlags = MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH;
        if (ma_sound_group_init(&s_engine, groupFlags, nullptr, &s_masterGroup) != MA_SUCCESS)
        {
            ma_node_uninit(&s_reverbNode.base, nullptr);
            return false;
        }
        if (ma_node_attach_output_bus(&s_masterGroup, 0, &s_reverbNode.base, 0) != MA_SUCCESS)
        {
            ma_sound_group_uninit(&s_masterGroup);
            ma_node_uninit(&s_reverbNode.base, nullptr);
            return false;
        }

        return true;
    }

    void Init()
    {
        if (s_initialized)
            return;

        DSP::Init();

        ma_engine_config engineCfg = ma_engine_config_init();
        engineCfg.listenerCount = 1;
        if (ma_engine_init(&engineCfg, &s_engine) != MA_SUCCESS)
        {
            Console::Error("Sound: Failed to initialize miniaudio engine.");
            return;
        }

        s_initialized = true;
        s_reverbReady = InitReverbNode();
        if (!s_reverbReady)
            Console::Warn("Sound: Reverb node initialization failed; continuing without room reverb.");
        SetRoomStyle(0);
    }

    void Update(const glm::vec3& listenerPos, const glm::vec3& listenerForward)
    {
        if (!s_initialized)
            return;

        const float vol = std::clamp(s_volume.GetFloat(), 0.0f, 5.0f);
        const float gain = (s_mute.GetInt() > 0) ? 0.0f : vol;
        ma_engine_set_volume(&s_engine, gain);

        ma_engine_listener_set_position(&s_engine, 0, listenerPos.x, listenerPos.y, listenerPos.z);
        ma_engine_listener_set_direction(&s_engine, 0, listenerForward.x, listenerForward.y, listenerForward.z);
        ma_engine_listener_set_world_up(&s_engine, 0, 0.0f, 1.0f, 0.0f);
    }

    void SetRoomStyle(int styleID)
    {
        if (s_reverbReady)
            s_reverbNode.targetStyle.store(styleID, std::memory_order_release);
    }

    void Shutdown()
    {
        if (!s_initialized)
            return;

        if (SourceRegistry::alive)
        {
            auto& reg = GetSourceRegistry();
            std::lock_guard<std::mutex> lock(reg.mutex);
            for (auto const& [ptr, releaseFn] : reg.sources)
                releaseFn(ptr);
        }

        if (s_reverbReady)
        {
            ma_sound_group_uninit(&s_masterGroup);
            ma_node_uninit(&s_reverbNode.base, nullptr);
            s_reverbNode.channelStates.clear();
            s_reverbReady = false;
        }

        ma_engine_uninit(&s_engine);
        s_bufferCache.clear();
        s_initialized = false;
    }

    AudioSource::AudioSource() : m_impl(std::make_unique<Impl>())
    {
        auto& reg = GetSourceRegistry();
        std::lock_guard<std::mutex> lock(reg.mutex);
        reg.sources[m_impl.get()] = [](void* ptr) { static_cast<Impl*>(ptr)->ReleaseSound(); };
    }

    AudioSource::~AudioSource()
    {
        if (m_impl)
        {
            if (SourceRegistry::alive)
            {
                auto& reg = GetSourceRegistry();
                std::lock_guard<std::mutex> lock(reg.mutex);
                reg.sources.erase(m_impl.get());
            }
            m_impl->ReleaseSound();
        }
    }

    void AudioSource::Play(const std::string& path, bool loop)
    {
        if (!s_initialized || !m_impl)
            return;

        m_impl->looping = loop;

        if (m_impl->soundInitialized && m_impl->loadedPath == path)
        {
            ma_sound_stop(&m_impl->sound);
            ma_sound_seek_to_pcm_frame(&m_impl->sound, 0);
            m_impl->ApplyProperties();
            ma_sound_start(&m_impl->sound);
            return;
        }

        std::shared_ptr<CachedClip> clip = LoadClip(path);
        if (!clip)
            return;

        m_impl->ReleaseSound();

        ma_audio_buffer_config bufCfg =
            ma_audio_buffer_config_init(ma_format_f32, clip->channels, clip->frameCount, clip->pcm.data(), nullptr);
        bufCfg.sampleRate = clip->sampleRate;

        if (ma_audio_buffer_init(&bufCfg, &m_impl->audioBuffer) != MA_SUCCESS)
            return;

        ma_sound_group* group = s_reverbReady ? &s_masterGroup : nullptr;
        if (ma_sound_init_from_data_source(&s_engine, &m_impl->audioBuffer, 0, group, &m_impl->sound) != MA_SUCCESS)
        {
            ma_audio_buffer_uninit(&m_impl->audioBuffer);
            return;
        }

        m_impl->clip = clip;
        m_impl->loadedPath = path;
        m_impl->soundInitialized = true;
        m_impl->ApplyProperties();
        ma_sound_start(&m_impl->sound);
    }

    void AudioSource::Stop()
    {
        if (m_impl && m_impl->soundInitialized)
        {
            ma_sound_stop(&m_impl->sound);
            ma_sound_seek_to_pcm_frame(&m_impl->sound, 0);
        }
    }

    void AudioSource::SetSpatialized(bool spatial)
    {
        if (!m_impl)
            return;
        m_impl->spatialized = spatial;
        m_impl->ApplyProperties();
    }

    void AudioSource::SetVolume(float volume)
    {
        if (!m_impl)
            return;
        m_impl->volume = volume;
        if (m_impl->soundInitialized)
            ma_sound_set_volume(&m_impl->sound, volume);
    }

    void AudioSource::SetPitch(float pitch)
    {
        if (!m_impl)
            return;
        m_impl->pitch = pitch;
        if (m_impl->soundInitialized)
            ma_sound_set_pitch(&m_impl->sound, std::max(0.01f, pitch));
    }

    void AudioSource::SetPosition(const glm::vec3& pos)
    {
        if (!m_impl)
            return;
        m_impl->position = pos;
        if (m_impl->soundInitialized)
            ma_sound_set_position(&m_impl->sound, pos.x, pos.y, pos.z);
    }

    void AudioSource::SetRadius(float ref, float max)
    {
        if (!m_impl)
            return;
        m_impl->refDist = ref;
        m_impl->maxDist = max;
        if (m_impl->soundInitialized)
        {
            ma_sound_set_min_distance(&m_impl->sound, std::max(0.01f, ref));
            ma_sound_set_max_distance(&m_impl->sound, std::max(std::max(0.01f, ref), max));
        }
    }

    void AudioSource::SetLooping(bool loop)
    {
        if (!m_impl)
            return;
        m_impl->looping = loop;
        if (m_impl->soundInitialized)
            ma_sound_set_looping(&m_impl->sound, loop ? MA_TRUE : MA_FALSE);
    }

    bool AudioSource::IsPlaying() const
    {
        if (m_impl && m_impl->soundInitialized)
            return ma_sound_is_playing(&m_impl->sound) == MA_TRUE;
        return false;
    }
} // namespace Sound
