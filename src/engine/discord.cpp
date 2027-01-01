/* SPDX-License-Identifier: 0BSD */
#include "discord.h"
#include "cvar.h"
#include "timing.h"
#include "platform.h"
#include <cstring>

#include <discord_rpc.h>

namespace Discord
{
    CVar discord_enabled("discord_enabled", "1", "Enable Discord Rich Presence.", CVAR_SAVE);
    CVar discord_appid("discord_appid", "1491042222966308987", "Discord Application ID.", CVAR_SAVE);

    static bool s_initialized = false;
    static int64_t s_startTime = 0;

    void Init()
    {
        if (discord_enabled.GetInt() == 0)
            return;

        DiscordEventHandlers handlers;
        std::memset(&handlers, 0, sizeof(handlers));

        Discord_Initialize(discord_appid.GetString().c_str(), &handlers, 1, nullptr);

        s_initialized = true;
        s_startTime = (int64_t)Time::TotalTime();

        // Initial state
        UpdatePresence("Loading Engine...", "");
    }

    void Update()
    {
        if (!s_initialized || discord_enabled.GetInt() == 0)
            return;

        Discord_RunCallbacks();
    }

    void Shutdown()
    {
        if (!s_initialized)
            return;

        Discord_Shutdown();
        s_initialized = false;
    }

    void UpdatePresence(const std::string& details, const std::string& state)
    {
        if (!s_initialized || discord_enabled.GetInt() == 0)
            return;

        DiscordRichPresence discordPresence;
        std::memset(&discordPresence, 0, sizeof(discordPresence));

        discordPresence.details = details.c_str();
        discordPresence.state = state.c_str();
        discordPresence.startTimestamp = s_startTime;
        discordPresence.largeImageText = "Tectonic Engine 3";

        Discord_UpdatePresence(&discordPresence);
    }
} // namespace Discord