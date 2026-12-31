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
