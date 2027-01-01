/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "entities.h"
#include "animation.h"
#include <string>

class PropAnimation : public Entity
{
public:
    void Spawn(const EntityData& entData) override;
    void Think(float dt) override;
    void AcceptInput(const std::string& input, const std::string& param) override;
    bool IsRenderable() const override;

    std::string m_modelPath;
    std::string m_animName;
    std::vector<Animation::NodeState> m_nodeStates;

    float m_animTime = 0.0f;
    float m_scale = 1.0f;
    bool m_playing = false;
    bool m_looping = true;
};