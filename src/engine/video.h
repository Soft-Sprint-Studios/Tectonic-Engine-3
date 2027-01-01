/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <memory>

struct VideoDef
{
    std::string videoPath;
    bool loop = true;
    bool active = true;
};

class Video
{
public:
    Video(const VideoDef& def);

    VideoDef& GetDef();

    bool IsActive() const;
    void SetActive(bool state);

private:
    VideoDef m_def;
};

namespace Videos
{
    void Update(float dt);
    void Clear();

    std::shared_ptr<Video> CreateVideo(const VideoDef& def);
    const std::vector<std::shared_ptr<Video>>& GetActiveVideos();
} // namespace Videos