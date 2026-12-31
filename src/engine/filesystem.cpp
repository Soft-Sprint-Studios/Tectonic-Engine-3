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
#include "filesystem.h"
#include "console.h"
#include <SDL3/SDL.h>
#include <fstream>
#include <filesystem>
#include <set>
#include <algorithm>

namespace Filesystem
{
    static std::string s_basePath;

    void Init()
    {
        if (const char* base = SDL_GetBasePath())
            s_basePath = base;
    }

    std::string GetFullPath(const std::string& relativePath)
    {
        return s_basePath + relativePath;
    }

    std::vector<uint8_t> ReadBinary(const std::string& path)
    {
        std::string fullPath = GetFullPath(path);
        std::ifstream file(std::filesystem::path(reinterpret_cast<const char8_t*>(fullPath.c_str())), std::ios::ate | std::ios::binary);

        if (!file.is_open())
        {
            Console::Error("Filesystem: Failed to find file: " + path);
            return {};
        }

        size_t fileSize = (size_t)file.tellg();
        std::vector<uint8_t> buffer(fileSize);
        file.seekg(0);
        file.read((char*)buffer.data(), fileSize);

        return buffer;
    }

    std::string ReadText(const std::string& path)
    {
        std::vector<uint8_t> data = ReadBinary(path);
        if (data.empty())
            return "";
        return std::string(data.begin(), data.end());
    }

    bool Exists(const std::string& relativePath)
    {
        std::string fullPath = GetFullPath(relativePath);
        return std::filesystem::exists(std::filesystem::path(reinterpret_cast<const char8_t*>(fullPath.c_str())));
    }

    void CreateDirectory(const std::string& relativePath)
    {
        std::filesystem::create_directories(GetFullPath(relativePath));
    }

    std::vector<std::string> ListFiles(const std::string& relativePath, const std::string& extension)
    {
        std::set<std::string> uniqueResults;

        // Search loose files on disk
        std::string fullPathStr = GetFullPath(relativePath);
        std::filesystem::path fullPath(reinterpret_cast<const char8_t*>(fullPathStr.c_str()));
        if (std::filesystem::exists(fullPath))
        {
            for (const auto& entry : std::filesystem::directory_iterator(fullPath))
                if (entry.path().extension() == extension)
                    uniqueResults.insert(entry.path().stem().string());
        }

        return std::vector<std::string>(uniqueResults.begin(), uniqueResults.end());
    }

    std::vector<std::string> ListAllFiles(const std::string& relativeRoot)
    {
        std::set<std::string> uniqueResults;
        std::string rootNorm = relativeRoot;
        std::replace(rootNorm.begin(), rootNorm.end(), '\\', '/');
        if (!rootNorm.empty() && rootNorm.back() != '/')
            rootNorm.push_back('/');

        std::string fullPathStr = GetFullPath(rootNorm);
        std::filesystem::path fullPath(reinterpret_cast<const char8_t*>(fullPathStr.c_str()));
        std::filesystem::path basePath(reinterpret_cast<const char8_t*>(s_basePath.c_str()));
        if (std::filesystem::exists(fullPath))
        {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(fullPath))
            {
                if (!entry.is_regular_file())
                    continue;
                std::error_code ec;
                std::filesystem::path rel = std::filesystem::relative(entry.path(), basePath, ec);
                if (!ec)
                {
                    std::string relStr = rel.generic_string();
                    uniqueResults.insert(relStr);
                }
            }
        }

        return std::vector<std::string>(uniqueResults.begin(), uniqueResults.end());
    }
} // namespace Filesystem