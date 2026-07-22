#include "API/ARK/Ark.h"

#include "BountyBoard.h"
#include "Version.h"
#include "Config.h"
#include "Store.h"
#include "Bridges.h"
#include "Discord.h"
#include "Game.h"
#include "Hooks.h"
#include "Commands.h"

namespace
{
    const FString heartbeatId = "BountyBoard.Timer";
    int ticksSinceSave = 0;
    int g_expiryTick = 0;
    int g_wantedTick = 0;
}

namespace BountyBoard
{
    void Tick()
    {
        if (++ticksSinceSave >= get<int>("General", "AutosaveSeconds", 30))
        { ticksSinceSave = 0; if (Store::dirty) Store::Save(); }

        if (++g_expiryTick >= 60)
        { g_expiryTick = 0; Game::CheckExpiry(); }

        const int wm = get<int>("Bounty", "AnnounceMostWantedMinutes", 15);
        if (wm > 0 && ++g_wantedTick >= wm * 60)
        { g_wantedTick = 0; Game::AnnounceMostWanted(); }
    }

    void OnServerReady()
    {
        Log::GetLog()->info("I am waking up. This is BountyBoard v{} build {} from {}.", PLUGIN_VERSION, PLUGIN_BUILD, PLUGIN_BUILD_DATE);

        try { ReadConfig(); }
        catch (const std::exception& e)
        { Log::GetLog()->error("I could not read the config file. Here is what broke: {}. I will run with my default settings.", e.what()); }

        Store::Load();

        ArkShopBridge::Init(get<bool>("ArkShop", "Enabled", true));
        PermissionsBridge::Init(get<bool>("Permissions", "Enabled", true));

        Commands::AddCommands();
        Hooks::Set();
        AsaApi::GetCommands().AddOnTimerCallback(heartbeatId, &Tick);

        Log::GetLog()->info("I am ready to go. I am watching {} open bounties.", Store::bounties.size());
        {
            Notify::Card e;
            e.title = "The bounty board is open";
            e.color = 0x2cd07f;
            e.description = fmt::format("I am open for bounties on v{}. Place one and start the hunt.", PLUGIN_VERSION);
            e.fields = {
                { "Open bounties", std::to_string(Store::bounties.size()) },
                { "ArkShop", ArkShopBridge::linked ? "I found it and linked up" : "not found, I track points myself" },
                { "Permissions", PermissionsBridge::linked ? "I found it and linked up" : "not found, anyone can place bounties" }
            };
            Notify::note(e);
        }
    }
}

DECLARE_HOOK(AShooterGameMode_BeginPlay, void, AShooterGameMode*);
void Hook_AShooterGameMode_BeginPlay(AShooterGameMode* _this)
{
    AShooterGameMode_BeginPlay_original(_this);
    BountyBoard::OnServerReady();
}

extern "C" __declspec(dllexport) void Plugin_Init()
{
    Log::Get().Init(PROJECT_NAME);

    AsaApi::GetHooks().SetHook("AShooterGameMode.BeginPlay()",
        &Hook_AShooterGameMode_BeginPlay, &AShooterGameMode_BeginPlay_original);

    if (AsaApi::GetApiUtils().GetStatus() == AsaApi::ServerStatus::Ready)
        BountyBoard::OnServerReady();
}

extern "C" __declspec(dllexport) void Plugin_Unload()
{
    BountyBoard::Commands::RemoveCommands();
    BountyBoard::Hooks::Remove();
    AsaApi::GetCommands().RemoveOnTimerCallback(heartbeatId);
    BountyBoard::Store::Save();
    AsaApi::GetHooks().DisableHook("AShooterGameMode.BeginPlay()", &Hook_AShooterGameMode_BeginPlay);
}
