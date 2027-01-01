/* SPDX-License-Identifier: 0BSD */
#include "sprinkle_defs.h"
#include "editor_lexer.h"
#include <QDir>
#include <QFile>

namespace Editor
{
    void SprinkleDefLibrary::LoadFromGameDir(const QString& gameDir)
    {
        m_presets.clear();
        if (gameDir.isEmpty())
            return;

        QFile f(QDir(gameDir).filePath("sprinkle.def"));
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
            return;

        std::string text = f.readAll().toStdString();
        EditorLexer lex(text);
        std::string tok;
        while (lex.Next(tok))
        {
            SprinklePreset preset;
            preset.name = tok;
            std::string brace;
            if (!lex.Next(brace) || brace != "{")
                break;

            while (lex.Next(tok) && tok != "}")
            {
                if (tok == "grid")
                {
                    std::string eq, val;
                    lex.Next(eq);
                    lex.Next(val);
                    try
                    {
                        preset.gridSize = std::stof(val);
                    }
                    catch (...)
                    {
                    }
                }
                else if (tok == "item")
                {
                    std::string ib;
                    lex.Next(ib);
                    SprinkleItemDef item;
                    std::string k;
                    while (lex.Next(k) && k != "}")
                    {
                        std::string eq, v;
                        lex.Next(eq);
                        lex.Next(v);
                        if (k == "class")
                        {
                            item.className = v;
                        }
                        else if (k == "weight")
                        {
                            try
                            {
                                item.weight = std::stof(v);
                            }
                            catch (...)
                            {
                            }
                        }
                        else if (k == "model")
                        {
                            item.model = v;
                        }
                        else if (k == "scale_min")
                        {
                            try
                            {
                                item.scaleMin = std::stof(v);
                            }
                            catch (...)
                            {
                            }
                        }
                        else if (k == "scale_max")
                        {
                            try
                            {
                                item.scaleMax = std::stof(v);
                            }
                            catch (...)
                            {
                            }
                        }
                        else
                        {
                            item.extraKeys[k] = v;
                        }
                    }
                    preset.items.push_back(std::move(item));
                }
            }
            m_presets[preset.name] = std::move(preset);
        }
    }

    const SprinklePreset* SprinkleDefLibrary::Find(const std::string& name) const
    {
        auto it = m_presets.find(name);
        return (it != m_presets.end()) ? &it->second : nullptr;
    }

    QStringList SprinkleDefLibrary::GetPresetNames() const
    {
        QStringList out;
        for (const auto& [name, _] : m_presets)
            out.push_back(QString::fromStdString(name));
        return out;
    }
} // namespace Editor
