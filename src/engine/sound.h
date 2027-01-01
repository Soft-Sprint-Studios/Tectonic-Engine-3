/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>
#include <memory>
#include <glm/glm.hpp>

namespace Sound
{
    void Init();
    void Update(const glm::vec3& listenerPos, const glm::vec3& listenerForward);
    void Shutdown();

    void SetRoomStyle(int styleID);

    class AudioSource
    {
    public:
        AudioSource();
        ~AudioSource();

        AudioSource(const AudioSource&) = delete;
        AudioSource& operator=(const AudioSource&) = delete;

        void Play(const std::string& path, bool loop = false);
        void Stop();

        void SetSpatialized(bool spatial);
        void SetVolume(float volume);
        void SetPitch(float pitch);
        void SetPosition(const glm::vec3& pos);
        void SetRadius(float referenceDist, float maxDist);

        void SetLooping(bool loop);
        bool IsPlaying() const;

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
} // namespace Sound
