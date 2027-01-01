/* SPDX-License-Identifier: 0BSD */
#include "env_model_animated.h"

void PropAnimation::Spawn(const EntityData& entData)
{
    Entity::Spawn(entData);
    m_modelPath = GetValue("model");
    m_animName = GetValue("defaultanim");
    m_scale = GetFloat("scale", 1.0f);

    m_playing = !m_animName.empty() && !HasSpawnFlag(1);
    m_looping = true;

    if (!m_modelPath.empty())
    {
        size_t dot = m_modelPath.find_last_of(".");
        if (dot != std::string::npos)
            m_modelPath = m_modelPath.substr(0, dot) + ".glb";
    }
}

void PropAnimation::Think(float dt)
{
    if (m_playing)
        m_animTime += dt;
}

void PropAnimation::AcceptInput(const std::string& input, const std::string& param)
{
    Entity::AcceptInput(input, param);
    if (input == "PlayAnimationLoop")
    {
        m_animName = param;
        m_playing = true;
        m_looping = true;
        m_animTime = 0.0f;
    }
    else if (input == "PlayAnimation")
    {
        m_animName = param;
        m_playing = true;
        m_looping = false;
        m_animTime = 0.0f;
    }
    else if (input == "StopAnimation")
    {
        m_playing = false;
        m_animName = "";
    }
}

bool PropAnimation::IsRenderable() const
{
    return true;
}

LINK_ENTITY_TO_CLASS("env_model_animated", PropAnimation)