/* SPDX-License-Identifier: 0BSD */
#include "video.h"

Video::Video(const VideoDef& def) : m_def(def)
{
}

VideoDef& Video::GetDef()
{
    return m_def;
}

bool Video::IsActive() const
{
    return m_def.active;
}

void Video::SetActive(bool state)
{
    m_def.active = state;
}

namespace Videos
{
    static std::vector<std::shared_ptr<Video>> s_videos;

    void Update(float dt)
    {
        for (auto it = s_videos.begin(); it != s_videos.end();)
            if (it->use_count() <= 1)
                it = s_videos.erase(it);
            else
                ++it;
    }

    void Clear()
    {
        s_videos.clear();
    }

    std::shared_ptr<Video> CreateVideo(const VideoDef& def)
    {
        auto v = std::make_shared<Video>(def);
        s_videos.push_back(v);
        return v;
    }

    const std::vector<std::shared_ptr<Video>>& GetActiveVideos()
    {
        return s_videos;
    }
} // namespace Videos