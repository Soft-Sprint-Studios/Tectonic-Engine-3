/* SPDX-License-Identifier: 0BSD */
#include "entities.h"
#include <random>

class LogicCase : public Entity
{
public:
    void Spawn(const EntityData& entData) override
    {
        Entity::Spawn(entData);

        // Load 16 possible cases
        for (int i = 1; i <= 16; ++i)
        {
            std::string key = "Case";
            if (i < 10)
                key += "0";
            key += std::to_string(i);

            std::string val = GetValue(key, "");
            if (!val.empty())
                m_cases.push_back({std::to_string(i), val});
        }
    }

    void AcceptInput(const std::string& input, const std::string& param) override
    {
        if (input == "InValue")
        {
            bool matched = false;
            for (const auto& c : m_cases)
            {
                bool match = (c.value.length() == param.length()) &&
                             std::equal(c.value.begin(), c.value.end(), param.begin(),
                                        [](unsigned char c1, unsigned char c2) { return std::tolower(c1) == std::tolower(c2); });

                if (match)
                {
                    std::string outputName = "OnCase";
                    if (std::stoi(c.id) < 10)
                        outputName += "0";
                    outputName += c.id;

                    FireOutput(outputName);
                    matched = true;
                }
            }

            if (!matched)
                FireOutput("OnDefault");
        }
        else if (input == "PickRandom")
        {
            if (m_cases.empty())
                return;

            static std::mt19937 gen(std::random_device{}());
            std::uniform_int_distribution<> dist(0, (int)m_cases.size() - 1);

            int idx = dist(gen);
            std::string outputName = "OnCase";
            if (std::stoi(m_cases[idx].id) < 10)
                outputName += "0";
            outputName += m_cases[idx].id;

            FireOutput(outputName);
        }
    }

    bool IsCollidable() const override
    {
        return false;
    }

private:
    struct CaseEntry
    {
        std::string id;
        std::string value;
    };

    std::vector<CaseEntry> m_cases;
};

LINK_ENTITY_TO_CLASS("logic_case", LogicCase)