/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <cctype>
#include <cstddef>
#include <string>

namespace Editor
{
    class EditorLexer
    {
    public:
        explicit EditorLexer(const std::string& src) : m_src(src)
        {
        }

        bool Next(std::string& tok)
        {
            while (m_pos < m_src.size())
            {
                char c = m_src[m_pos];
                if (std::isspace(static_cast<unsigned char>(c)))
                {
                    ++m_pos;
                    continue;
                }
                if (c == '/' && m_pos + 1 < m_src.size() && m_src[m_pos + 1] == '/')
                {
                    m_pos += 2;
                    while (m_pos < m_src.size() && m_src[m_pos] != '\n')
                        ++m_pos;
                    continue;
                }
                break;
            }
            if (m_pos >= m_src.size())
                return false;

            char c = m_src[m_pos];
            if (c == '{' || c == '}' || c == '=')
            {
                tok.assign(1, c);
                ++m_pos;
                return true;
            }
            if (c == '"')
            {
                ++m_pos;
                tok.clear();
                while (m_pos < m_src.size() && m_src[m_pos] != '"')
                    tok.push_back(m_src[m_pos++]);
                if (m_pos < m_src.size())
                    ++m_pos;
                return true;
            }

            tok.clear();
            while (m_pos < m_src.size())
            {
                char ch = m_src[m_pos];
                if (std::isspace(static_cast<unsigned char>(ch)) || ch == '{' || ch == '}' || ch == '=')
                    break;
                tok.push_back(m_src[m_pos++]);
            }
            return !tok.empty();
        }

    private:
        const std::string& m_src;
        size_t m_pos = 0;
    };
} // namespace Editor
