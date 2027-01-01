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
#include "entity_defs.h"
#include "editor_lexer.h"
#include <QDebug>
#include <QDir>
#include <QFile>
#include <sstream>

namespace Editor
{

    void EntityDefLibrary::LoadFromGameDir(const QString& gameDir)
    {
        m_defs.clear();
        if (gameDir.isEmpty())
            return;

        QString path = QDir(gameDir).filePath("entities.def");
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            qWarning() << "EntityDefLibrary: Failed to open" << path;
            return;
        }

        std::string text = f.readAll().toStdString();
        if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF && static_cast<unsigned char>(text[1]) == 0xBB &&
            static_cast<unsigned char>(text[2]) == 0xBF)
        {
            text.erase(0, 3);
        }

        EditorLexer lex(text);
        std::string tok;

        while (lex.Next(tok))
        {
            EntityDef def;
            def.className = tok;
            std::string brace;
            if (!lex.Next(brace))
                break;
            if (brace == "base")
            {
                std::string eq, val;
                lex.Next(eq);
                lex.Next(val);
                def.base = val;
                if (!lex.Next(brace))
                    break;
            }
            if (brace != "{")
            {
                qWarning() << "EntityDefLibrary: Expected '{' after" << QString::fromStdString(tok) << "got"
                           << QString::fromStdString(brace);
                break;
            }

            while (lex.Next(tok) && tok != "}")
            {
                if (tok == "type")
                {
                    std::string eq, val;
                    lex.Next(eq);
                    lex.Next(val);
                    def.isSolid = (val == "solid");
                    def.isBase = (val == "base");
                }
                else if (tok == "color")
                {
                    std::string eq, val;
                    lex.Next(eq);
                    lex.Next(val);
                    int r = 80, g = 220, b = 110;
                    std::stringstream ss(val);
                    ss >> r >> g >> b;
                    def.color = QColor(r, g, b);
                }
                else if (tok == "size")
                {
                    std::string eq, val;
                    lex.Next(eq);
                    lex.Next(val);
                    try
                    {
                        def.halfSize = std::stof(val);
                    }
                    catch (...)
                    {
                    }
                }
                else if (tok == "keys")
                {
                    std::string kb;
                    lex.Next(kb);
                    while (lex.Next(tok) && tok != "}")
                    {
                        EntityKeyDef kd;
                        kd.name = tok;
                        kd.label = tok;
                        std::string next;
                        lex.Next(next);
                        if (next == "=")
                        {
                            lex.Next(kd.defaultValue);
                        }
                        else if (next == "{")
                        {
                            std::string kt;
                            while (lex.Next(kt) && kt != "}")
                            {
                                if (kt == "options")
                                {
                                    std::string ob;
                                    lex.Next(ob);
                                    std::string ok;
                                    while (lex.Next(ok) && ok != "}")
                                    {
                                        std::string oeq, oval;
                                        lex.Next(oeq);
                                        lex.Next(oval);
                                        kd.options.push_back({ok, oval});
                                    }
                                }
                                else
                                {
                                    std::string eq, val;
                                    lex.Next(eq);
                                    lex.Next(val);
                                    if (kt == "type")
                                        kd.type = val;
                                    else if (kt == "label")
                                        kd.label = val;
                                    else if (kt == "default")
                                        kd.defaultValue = val;
                                }
                            }
                        }
                        def.keys.push_back(std::move(kd));
                    }
                }
                else if (tok == "flags")
                {
                    std::string fb;
                    lex.Next(fb);
                    while (lex.Next(tok) && tok != "}")
                    {
                        std::string eq, label;
                        lex.Next(eq);
                        lex.Next(label);
                        try
                        {
                            def.flags.push_back({std::stoi(tok), label});
                        }
                        catch (...)
                        {
                        }
                    }
                }
                else if (tok == "inputs")
                {
                    std::string ib;
                    lex.Next(ib);
                    while (lex.Next(tok) && tok != "}")
                        def.inputs.push_back(QString::fromStdString(tok));
                }
                else if (tok == "outputs")
                {
                    std::string ob;
                    lex.Next(ob);
                    while (lex.Next(tok) && tok != "}")
                        def.outputs.push_back(QString::fromStdString(tok));
                }
                else
                {
                    // Skip unknown property cleanly
                    std::string skip;
                    if (lex.Next(skip) && skip == "{")
                    {
                        int depth = 1;
                        while (depth > 0 && lex.Next(skip))
                            if (skip == "{")
                                ++depth;
                            else if (skip == "}")
                                --depth;
                    }
                    else if (skip == "=")
                    {
                        lex.Next(skip);
                    }
                }
            }
            m_defs[def.className] = std::move(def);
        }

        for (auto& [name, def] : m_defs)
        {
            if (def.base.empty())
                continue;
            auto baseIt = m_defs.find(def.base);
            if (baseIt == m_defs.end())
            {
                qWarning() << "EntityDefLibrary:" << QString::fromStdString(def.className)
                           << "has unknown base" << QString::fromStdString(def.base);
                continue;
            }
            const EntityDef& base = baseIt->second;

            for (const EntityKeyDef& bk : base.keys)
            {
                bool overridden = false;
                for (const EntityKeyDef& ck : def.keys)
                    if (ck.name == bk.name)
                        overridden = true;
                if (!overridden)
                    def.keys.insert(def.keys.begin(), bk);
            }
            for (const EntityFlagDef& bf : base.flags)
            {
                bool overridden = false;
                for (const EntityFlagDef& cf : def.flags)
                    if (cf.bit == bf.bit)
                        overridden = true;
                if (!overridden)
                    def.flags.push_back(bf);
            }
            for (const QString& io : base.inputs)
                if (!def.inputs.contains(io))
                    def.inputs.push_back(io);
            for (const QString& io : base.outputs)
                if (!def.outputs.contains(io))
                    def.outputs.push_back(io);
        }
    }

    const EntityDef* EntityDefLibrary::Find(const std::string& className) const
    {
        auto it = m_defs.find(className);
        return (it != m_defs.end()) ? &it->second : nullptr;
    }

    QStringList EntityDefLibrary::GetPointClassNames() const
    {
        QStringList out;
        for (const auto& [name, d] : m_defs)
            if (!d.isSolid && !d.isBase)
                out.push_back(QString::fromStdString(name));
        return out;
    }

    QStringList EntityDefLibrary::GetSolidClassNames() const
    {
        QStringList out;
        for (const auto& [name, d] : m_defs)
            if (d.isSolid && !d.isBase)
                out.push_back(QString::fromStdString(name));
        return out;
    }
} // namespace Editor
