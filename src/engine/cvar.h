/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>
#include <unordered_map>
#include <functional>

enum CVarFlags
{
    CVAR_NONE = 0,
    CVAR_SAVE = (1 << 0)
};

class CVar
{
public:
    using CVarCallback = std::function<void(CVar*)>;
    CVar(const std::string& name, const std::string& defaultValue, const std::string& description, int flags = CVAR_NONE,
         CVarCallback callback = nullptr);

    std::string GetString() const
    {
        return m_value;
    }

    void SetValue(const std::string& value)
    {
        m_value = value;
        if (m_callback)
            m_callback(this);
    }

    int GetInt() const
    {
        try
        {
            if (m_value.empty())
                return 0;

            return std::stoi(m_value);
        }
        catch (...)
        {
            return 0;
        }
    }

    float GetFloat() const
    {
        try
        {
            if (m_value.empty())
                return 0.0f;

            return std::stof(m_value);
        }
        catch (...)
        {
            return 0.0f;
        }
    }

    std::string GetDescription() const
    {
        return m_description;
    }

    static int GetInt(const std::string& name, int defaultVal = 0);
    static float GetFloat(const std::string& name, float defaultVal = 0.0f);
    static std::string GetString(const std::string& name, const std::string& defaultVal = "");

    static void Set(const std::string& name, const std::string& value);
    static CVar* Find(const std::string& name);
    static std::unordered_map<std::string, CVar*>& GetRegistry();

    static void Init();
    static void Save();

private:
    std::string m_name;
    std::string m_value;
    std::string m_description;
    int m_flags;
    CVarCallback m_callback;
};