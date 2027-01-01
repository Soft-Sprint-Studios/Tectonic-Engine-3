/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include "sound.h"

class EnvSound : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        m_soundName = GetValue("message");
        m_volume = GetFloat("health", 10.0f) / 10.0f;
        m_pitch = GetFloat("pitch", 100.0f) / 100.0f;
        float radius = GetFloat("radius", 40.0f);

        bool playEverywhere = HasSpawnFlag(4);
        m_source.SetSpatialized(!playEverywhere);

        if (playEverywhere)
            m_source.SetPosition({0, 0, 0});
        else
            m_source.SetPosition(GetOrigin());

        m_source.SetVolume(m_volume);
        m_source.SetPitch(m_pitch);
        m_source.SetRadius(radius * 0.1f, radius);

        m_isLooping = HasSpawnFlag(2);
        m_source.SetLooping(m_isLooping);

        if (IsEnabled())
        {
            m_source.Play(m_soundName, m_isLooping);
            m_isPlaying = true;
        }
    }

    void OnSave() override
    {
        Entity::OnSave();
        AddSaveField(DATA_FIELD(EnvSound, m_soundName, FieldType::String));
        AddSaveField(DATA_FIELD(EnvSound, m_isLooping, FieldType::Bool));
        AddSaveField(DATA_FIELD(EnvSound, m_volume, FieldType::Float));
        AddSaveField(DATA_FIELD(EnvSound, m_pitch, FieldType::Float));
        m_isPlaying = m_source.IsPlaying();
        AddSaveField(DATA_FIELD(EnvSound, m_isPlaying, FieldType::Bool));
    }

    void SetEnabled(bool state) override
    {
        Entity::SetEnabled(state);
        if (state)
            m_source.Play(m_soundName, m_isLooping);
        else
            m_source.Stop();
    }

    void AcceptInput(const std::string& inputName, const std::string& parameter) override
    {
        Entity::AcceptInput(inputName, parameter);
        if (inputName == "SetVolume")
        {
            m_volume = std::stof(parameter);
            m_source.SetVolume(m_volume);
        }
        else if (inputName == "SetPitch")
        {
            m_pitch = std::stof(parameter);
            m_source.SetPitch(m_pitch);
        }
        else if (inputName == "EnableLoop")
        {
            m_isLooping = true;
            m_source.SetLooping(true);
        }
        else if (inputName == "DisableLoop")
        {
            m_isLooping = false;
            m_source.SetLooping(false);
        }
        else if (inputName == "ToggleLoop")
        {
            m_isLooping = !m_isLooping;
            m_source.SetLooping(m_isLooping);
        }
    }

private:
    Sound::AudioSource m_source;
    std::string m_soundName;
    float m_volume;
    float m_pitch;
    bool m_isLooping = false;
    bool m_isPlaying = false;
};

LINK_ENTITY_TO_CLASS("env_sound", EnvSound)