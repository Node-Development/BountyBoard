#include "API/ARK/Ark.h"

#include "BountyBoard.h"
#include "BoardPopups.h"
#include "Version.h"
#include "Config.h"
#include "Store.h"
#include "Quarry.h"
#include "Precinct.h"
#include "Trail.h"
#include "Bridges.h"
#include "Discord.h"
#include "Game.h"
#include "Marquee.h"
#include "Warrant.h"
#include "Docket.h"
#include "Hooks.h"
#include "Commands.h"

namespace
{
    const FString heartbeatId = "BountyBoard.Timer";
    int ticksSinceSave = 0;
    int g_expiryTick = 0;
    int g_wantedTick = 0;
    int g_levelTick = 0;
    int g_beatTick = 0;
    int g_boardTick = 0;
}

namespace BountyBoard
{
    void Tick()
    {
        if (++ticksSinceSave >= get<int>("General", "AutosaveSeconds", 30))
        { ticksSinceSave = 0; if (Store::dirty) Store::Save(); }

        const int beatEvery = get<int>("Cluster", "HeartbeatSeconds", 30);
        if (beatEvery > 0 && ++g_beatTick >= beatEvery)
        { g_beatTick = 0; Precinct::Beat(); }

        const int boardEvery = get<int>("Board", "EveryMinutes", 5);
        if (boardEvery > 0 && ++g_boardTick >= boardEvery * 60)
        { g_boardTick = 0; Marquee::Refresh(); }

        const int levelEvery = get<int>("Levels", "RefreshSeconds", 60);
        if (levelEvery > 0 && ++g_levelTick >= levelEvery)
        { g_levelTick = 0; Quarry::Sweep(); }

        if (++g_expiryTick >= 60)
        { g_expiryTick = 0; Game::CheckExpiry(); Quarry::Forget(); Lineup::Tidy(); }

        const int wm = get<int>("Bounty", "AnnounceMostWantedMinutes", 15);
        if (wm > 0 && ++g_wantedTick >= wm * 60)
        { g_wantedTick = 0; Game::AnnounceMostWanted(); }
    }

    void OnServerReady()
    {

        try { ReadConfig(); }
        catch (const std::exception& e)
        { Log::GetLog()->error("I could not read the config file. Here is what broke: {}. I will run with my default settings.", e.what()); }

        LoadLang();
        SetUpBoardPopups();
        Docket::Enroll();

        Store::Load();

        Precinct::WorkOutWhoIAm();
        Precinct::OpenShare();
        Precinct::Beat();

        PointsDesk::Init(get<bool>("ArkShop", "Enabled", true), str("ArkShop", "Provider", "Auto"));
        PermissionsBridge::Init(get<bool>("Permissions", "Enabled", true));

        Commands::AddCommands();
        Hooks::Set();
        AsaApi::GetCommands().AddOnTimerCallback(heartbeatId, &Tick);

        Log::GetLog()->info("The bounty board is open on {}. BountyBoard {}, build {}, made {}.",
            Precinct::myName, PLUGIN_VERSION, PLUGIN_BUILD, PLUGIN_BUILD_DATE);

        if (Store::frozen)
            Log::GetLog()->info("Heads up, the board is still on hold from last time. Run BountyBoard.Hold off when you want it running again.");

        if (isDebug)
        {
            Log::GetLog()->info("The in game window is {} in your config. I look for the mod the first time somebody needs it, not now, because it has not spawned yet at this point in the boot. Run BountyBoard.Panel once players are on to see where it stands.",
                Docket::WantIt() ? "switched on" : "switched off");

            const int floorLevel = get<int>("Levels", "MinTargetLevel", 0);
            const int ceilLevel = get<int>("Levels", "MaxTargetLevel", 0);
            Log::GetLog()->info("Level rules are {}. Floor {}, ceiling {}, and I remember {} players.",
                Quarry::RulesOn() && Quarry::AnyRuleSet() ? "on" : "off", floorLevel, ceilLevel, Store::seen.size());
        }

        {
            Notify::Card e;
            e.title = "The bounty board is open";
            e.topic = "Boot";
            e.color = 0x2cd07f;
            e.description = fmt::format("I am open for bounties on v{}. Place one and start the hunt.", PLUGIN_VERSION);
            e.fields = {
                { "Open bounties", std::to_string(Store::bounties.size()) },
                { "Points shop", PointsDesk::linked ? PointsDesk::tillName + ", linked up" : std::string("none found, I track points myself") },
                { "Permissions", PermissionsBridge::linked ? "I found it and linked up" : "not found, anyone can place bounties" }
            };
            if (Precinct::shareOn)
                e.fields.push_back({ "Maps checked in", std::to_string(Precinct::MapsUp()) });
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
    BountyBoard::Precinct::Withdraw();
    AsaApi::GetHooks().DisableHook("AShooterGameMode.BeginPlay()", &Hook_AShooterGameMode_BeginPlay);
}
