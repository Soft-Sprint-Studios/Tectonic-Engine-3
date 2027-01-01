/* SPDX-License-Identifier: 0BSD */
#include "func_video.h"
#include "video.h"

void FuncVideo::Spawn(const EntityData& entData)
{
    Entity::Spawn(entData);

    VideoDef def;
    def.videoPath = GetValue("video");
    def.loop = GetInt("loop", 1) != 0;

    m_handle = Videos::CreateVideo(def);
}

void FuncVideo::SetEnabled(bool state)
{
    Entity::SetEnabled(state);
    if (m_handle)
        m_handle->SetActive(state);
}

// Must be false because we render in r_video
bool FuncVideo::IsRenderable() const
{
    return false;
}

bool FuncVideo::IsCollidable() const
{
    return true;
}

LINK_ENTITY_TO_CLASS("func_video", FuncVideo)