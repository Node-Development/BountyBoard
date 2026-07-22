#pragma once

#include "BountyBoard.h"
#include "Config.h"
#include "Store.h"
#include "Game.h"
#include "Discord.h"

#include <string>
#include <vector>

namespace BountyBoard::Commands
{
    inline std::vector<std::string> Split(const std::string& s)
    {
        std::vector<std::string> out; std::string cur;
        for (char c : s)
        {
            if (c == ' ' || c == '\t') { if (!cur.empty()) { out.push_back(cur); cur.clear(); } }
            else cur += c;
        }
        if (!cur.empty()) out.push_back(cur);
        return out;
    }
    inline bool ParseLL(const std::string& s, long long& out)
    {
        try { size_t idx = 0; long long v = std::stoll(s, &idx); if (idx != s.size()) return false; out = v; return true; }
        catch (...) { return false; }
    }

    inline void CmdBounty(AShooterPlayerController* pc, FString* msg, int, int)
    {
        auto t = Split(msg->ToString());
        if (t.size() < 2) { Game::ListTop(pc); return; }

        long long amount = 0;
        if (t.size() < 3 || !ParseLL(t.back(), amount))
        {
            AsaApi::GetApiUtils().SendServerMessage(pc, FColorList::Yellow,
                "Here is how: {} <player> <points>. Or type {} alone to see the board.",
                str("Commands", "BountyCMD", "/bounty").c_str(), str("Commands", "BountyCMD", "/bounty").c_str());
            return;
        }
        std::string name;
        for (size_t i = 1; i + 1 < t.size(); ++i) { if (!name.empty()) name += " "; name += t[i]; }
        Game::Place(pc, name, amount);
    }

    inline void CmdTop(AShooterPlayerController* pc, FString*, int, int)  { Game::HunterTop(pc); }
    inline void CmdMine(AShooterPlayerController* pc, FString*, int, int) { Game::Mine(pc); }

    inline void DoReload(APlayerController* pc, FString*, bool)
    {
        auto* spc = static_cast<AShooterPlayerController*>(pc);
        try { ReadConfig(); }
        catch (const std::exception& e)
        { AsaApi::GetApiUtils().SendServerMessage(spc, FColorList::Red, "I tried to reload the config but it did not work. Here is what broke: {}", e.what()); return; }
        AsaApi::GetApiUtils().SendServerMessage(spc, FColorList::Green, "I read the config again. Your new settings are live.");
    }
    inline void ReloadRcon(RCONClientConnection* conn, RCONPacket* pkt, UWorld*)
    {
        FString reply;
        try { ReadConfig(); reply = "I reloaded the config. Your new settings are live."; }
        catch (const std::exception& e) { reply = FString(fmt::format("That reload did not take. Here is what went wrong: {}", e.what()).c_str()); }
        conn->SendMessageW(pkt->Id, 0, &reply);
    }

    inline void ClearConsole(APlayerController* pc, FString* msg, bool)
    {
        auto* spc = static_cast<AShooterPlayerController*>(pc);
        auto t = Split(msg->ToString());
        if (t.size() < 2)
        { AsaApi::GetApiUtils().SendServerMessage(spc, FColorList::Yellow, "Here is how: BountyBoard.Clear <targetEOS>"); return; }

        auto it = Store::bounties.find(t[1]);
        if (it == Store::bounties.end())
        { AsaApi::GetApiUtils().SendServerMessage(spc, FColorList::Red, "I did not find a bounty on that EOS id."); return; }

        for (auto& [pe, amt] : it->second.placers) Economy::Credit(pe, amt);
        const long long pool = it->second.pool;
        Store::bounties.erase(it);
        Store::MarkDirty();
        AsaApi::GetApiUtils().SendServerMessage(spc, FColorList::Green, "I cleared that bounty and sent {} points back to the placers.", pool);
    }

    inline void PingWebhook(APlayerController* pc, FString*, bool)
    {
        auto* spc = static_cast<AShooterPlayerController*>(pc);
        if (!get<bool>("Discord", "Enabled", false))
        { AsaApi::GetApiUtils().SendServerMessage(spc, FColorList::Red, "Discord is turned off in the config, so I have nothing to send."); return; }
        Notify::note("The webhook works", "I will post bounty news right here.", 0x329ce9);
        AsaApi::GetApiUtils().SendServerMessage(spc, FColorList::Green, "I sent a test post. Go take a look at your Discord.");
    }

    inline void AddCommands()
    {
        auto& c = AsaApi::GetCommands();
        const FString bounty = FString(str("Commands", "BountyCMD", "/bounty").c_str());
        const FString top    = FString(str("Commands", "TopCMD",    "/bountytop").c_str());
        const FString mine   = FString(str("Commands", "MineCMD",   "/mybounty").c_str());

        const FString reloadCmd = FString(std::string(PROJECT_NAME) + ".Reload");
        const FString clearCmd  = FString(std::string(PROJECT_NAME) + ".Clear");
        const FString testCmd   = FString(std::string(PROJECT_NAME) + ".TestDiscord");

        c.AddChatCommand(bounty, &CmdBounty);
        c.AddChatCommand(top, &CmdTop);
        c.AddChatCommand(mine, &CmdMine);
        c.AddConsoleCommand(reloadCmd, &DoReload);
        c.AddRconCommand(reloadCmd, &ReloadRcon);
        c.AddConsoleCommand(clearCmd, &ClearConsole);
        c.AddConsoleCommand(testCmd, &PingWebhook);
    }

    inline void RemoveCommands()
    {
        auto& c = AsaApi::GetCommands();
        const FString bounty = FString(str("Commands", "BountyCMD", "/bounty").c_str());
        const FString top    = FString(str("Commands", "TopCMD",    "/bountytop").c_str());
        const FString mine   = FString(str("Commands", "MineCMD",   "/mybounty").c_str());

        const FString reloadCmd = FString(std::string(PROJECT_NAME) + ".Reload");
        const FString clearCmd  = FString(std::string(PROJECT_NAME) + ".Clear");
        const FString testCmd   = FString(std::string(PROJECT_NAME) + ".TestDiscord");

        c.RemoveChatCommand(bounty);
        c.RemoveChatCommand(top);
        c.RemoveChatCommand(mine);
        c.RemoveConsoleCommand(reloadCmd);
        c.RemoveRconCommand(reloadCmd);
        c.RemoveConsoleCommand(clearCmd);
        c.RemoveConsoleCommand(testCmd);
    }
}
