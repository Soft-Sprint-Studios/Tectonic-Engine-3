/* SPDX-License-Identifier: 0BSD */
#pragma once
#include "dds.h"
#include <glad/glad.h>
#include <string>

class R_Texture
{
public:
    R_Texture();
    ~R_Texture();

    bool Load(const std::string& path, bool srgb = true);
    void CreateFromInfo(const DDS::ImageInfo& info);
    void Create(int width, int height, unsigned char* data, bool srgb = true);
    void Bind(unsigned int unit = 0) const;
    void Release();

    int GetWidth() const
    {
        return m_width;
    }

    int GetHeight() const
    {
        return m_height;
    }

private:
    GLuint m_id;
    int m_width;
    int m_height;
};