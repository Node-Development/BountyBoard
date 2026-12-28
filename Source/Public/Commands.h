#pragma once

#include "BountyBoard.h"
#include "BoardPopups.h"
#include "Config.h"
#include "Store.h"
#include "Game.h"
#include "Quarry.h"
#include "Warrant.h"
#include "Discord.h"
#include "Docket.h"
#include "Lang.h"

#include <string>
#include <vector>

namespace BountyBoard::Commands
{
    inline std::string Join(const std::vector<std::string>& words, size_t from, size_t upto)
    {
        std::string out;
        for (size_t i = from; i < upto && i < words.size(); ++i)
        {
            if (!out.empty()) out += " ";
            out += words[i];
        }
        return out;
    }

    inline void CmdBounty(AShooterPlayerController* pc, FString* msg, int, int)
    {
        const std::vector<std::string> t = Lineup::Chop(msg->ToStringUTF8());
        if (t.size() < 2)
        {
            if (Docket::Live()) Docket::Sheet(pc, 1);
            else Game::ListTop(pc);
            return;
        }

        long long amount = 0;
        std::string who;

        if (t.size() >= 3 && Lineup::ReadStake(t.back(), amount))
            who = Join(t, 1, t.size() - 1);
        else if (t.size() >= 3 && Lineup::ReadStake(t[1], amount))
            who = Join(t, 2, t.size());
        else
            who = Join(t, 1, t.size());

        if (who.empty())
        {
            AsaApi::GetApiUtils().SendServerMessage(pc, FColorList::Yellow, "{}",
                Lang::Get("usage_bounty",
                    str("Commands", "BountyCMD", "/bounty").c_str(),
                    str("Commands", "FindCMD", "/bountywho").c_str()).c_str());
            return;
        }

        Game::PlaceByText(pc, who, amount);
    }

    inline void CmdFind(AShooterPlayerController* pc, FString* msg, int, int)
    {
        const std::vector<std::string> t = Lineup::Chop(msg->ToStringUTF8());
        Game::Lookup(pc, Join(t, 1, t.size()));
    }

    inline void CmdTop(AShooterPlayerController* pc, FString*, int, int)  { Game::HunterTop(pc); }
    inline void CmdMine(AShooterPlayerController* pc, FString*, int, int) { Game::Mine(pc); }

    inline bool DeskOpen(AShooterPlayerController* pc)
    {
        if (!pc) return true;
        if (!get<bool>("Permissions", "CheckAdminConsole", false)) return true;

        const std::string eos = Game::EosOf(pc);
        if (eos.empty()) return true;

        return PermissionsBridge::HasPermission(FString::FromStringUTF8(eos),
            FString::FromStringUTF8(str("Permissions", "AdminPermission", "BountyBoard.Admin")));
    }

    inline void Speak(AShooterPlayerController* pc, const Warrant::Answer& a)
    {
        auto& u = AsaApi::GetApiUtils();
        const FLinearColor tint = a.ok ? FColorList::Green : FColorList::Red;

        if (a.asJson)
        {
            u.SendServerMessage(pc, tint, "{}", a.Out().c_str());
            return;
        }
        for (const auto& one : a.lines)
            u.SendServerMessage(pc, tint, "{}", one.c_str());
    }

    inline Warrant::Answer JobReload(const std::string& line, const std::string&)
    {
        const Warrant::Order o = Warrant::Read(line);
        Warrant::Answer a; a.asJson = o.json;

        try
        {
            ReadConfig();
            LoadLang();
            SetUpBoardPopups();
            PointsDesk::Init(get<bool>("ArkShop", "Enabled", true), str("ArkShop", "Provider", "Auto"));
            Precinct::WorkOutWhoIAm();
            Precinct::OpenShare();
            Precinct::Beat();

            Docket::Enroll();
        }
        catch (const std::exception& e)
        { a.ok = false; a.Say(Lang::Get("reload_fail", e.what())); return a; }

        a.Say(Lang::Get("reload_ok"));
        a.body["server"] = Precinct::myName;
        a.body["speaker"] = Precinct::amSpeaker;
        a.body["maps_up"] = Precinct::MapsUp();
        a.body["on_hold"] = Store::frozen;
        return a;
    }

    inline Warrant::Answer JobTestDiscord(const std::string& line, const std::string& source)
    {
        const Warrant::Order o = Warrant::Read(line);
        Warrant::Answer a; a.asJson = o.json;

        if (!get<bool>("Discord", "Enabled", false))
        { a.ok = false; a.Say(Lang::Get("discord_off")); a.body["sent"] = false; return a; }

        Notify::note("The webhook works", "I will post bounty news right here. Poked from " + source + ".", 0x329ce9);
        a.Say(Lang::Get("test_sent"));
        a.body["sent"] = true;
        return a;
    }

    struct Slot
    {
        const char* tail;
        Warrant::Job work;
    };

    inline const std::vector<Slot>& Desk()
    {
        static const std::vector<Slot> desk = {
            { "Reload",      &JobReload             },
            { "Place",       &Warrant::Issue        },
            { "Remove",      &Warrant::Revoke       },
            { "Clear",       &Warrant::Revoke       },
            { "List",        &Warrant::JobSheet     },
            { "Info",        &Warrant::JobDossier   },
            { "Where",       &Warrant::JobWhere     },
            { "Level",       &Warrant::JobStanding  },
            { "Top",         &Warrant::JobHunters   },
            { "Hold",        &Warrant::Hold         },
            { "Wanted",      &Warrant::Shout        },
            { "Cluster",     &Warrant::Neighbours   },
            { "Board",       &Warrant::Repaint      },
            { "Panel",       &Warrant::Pane         },
            { "Export",      &Warrant::Dump         },
            { "TestDiscord", &JobTestDiscord        }
        };
        return desk;
    }

    inline void AddCommands()
    {
        auto& c = AsaApi::GetCommands();

        c.AddChatCommand(FString::FromStringUTF8(str("Commands", "BountyCMD", "/bounty")), &CmdBounty);
        c.AddChatCommand(FString::FromStringUTF8(str("Commands", "TopCMD", "/bountytop")), &CmdTop);
        c.AddChatCommand(FString::FromStringUTF8(str("Commands", "MineCMD", "/mybounty")), &CmdMine);
        c.AddChatCommand(FString::FromStringUTF8(str("Commands", "FindCMD", "/bountywho")), &CmdFind);

        for (const Slot& slot : Desk())
        {
            const FString name = FString::FromStringUTF8(std::string(PROJECT_NAME) + "." + slot.tail);
            const Warrant::Job work = slot.work;

            c.AddConsoleCommand(name, [work](APlayerController* pc, FString* msg, bool)
            {
                auto* spc = static_cast<AShooterPlayerController*>(pc);
                if (!DeskOpen(spc))
                {
                    AsaApi::GetApiUtils().SendServerMessage(spc, FColorList::Red, "{}", Lang::Get("adm_no_perm").c_str());
                    return;
                }
                Speak(spc, work(msg->ToStringUTF8(), "the console"));
            });

            c.AddRconCommand(name, [work](RCONClientConnection* conn, RCONPacket* pkt, UWorld*)
            {
                const Warrant::Answer a = work(pkt->Body.ToStringUTF8(), "RCON");
                FString reply = FString::FromStringUTF8(a.Out());
                conn->SendMessageW(pkt->Id, 0, &reply);
            });
        }

        if (isDebug)
            Log::GetLog()->info("Four chat commands and {} staff commands are wired up, on the console and on RCON.",
                Desk().size());
    }

    inline void RemoveCommands()
    {
        auto& c = AsaApi::GetCommands();

        c.RemoveChatCommand(FString::FromStringUTF8(str("Commands", "BountyCMD", "/bounty")));
        c.RemoveChatCommand(FString::FromStringUTF8(str("Commands", "TopCMD", "/bountytop")));
        c.RemoveChatCommand(FString::FromStringUTF8(str("Commands", "MineCMD", "/mybounty")));
        c.RemoveChatCommand(FString::FromStringUTF8(str("Commands", "FindCMD", "/bountywho")));

        for (const Slot& slot : Desk())
        {
            const FString name = FString::FromStringUTF8(std::string(PROJECT_NAME) + "." + slot.tail);
            c.RemoveConsoleCommand(name);
            c.RemoveRconCommand(name);
        }
    }
}
