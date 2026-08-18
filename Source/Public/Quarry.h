#pragma once

#include "BountyBoard.h"
#include "Store.h"
#include "Lineup.h"
#include "Lang.h"

#include <string>
#include <vector>

namespace BountyBoard::Quarry
{
    struct Verdict
    {
        bool open = true;
        std::string say;
        std::string tag;
    };

    inline bool RulesOn() { return get<bool>("Levels", "Enabled", true); }

    inline bool AnyRuleSet()
    {
        return get<int>("Levels", "MinTargetLevel", 0) > 0
            || get<int>("Levels", "MaxTargetLevel", 0) > 0
            || get<int>("Levels", "MinPlacerLevel", 0) > 0
            || get<int>("Levels", "MaxLevelsBelowPlacer", 0) > 0;
    }

    inline int ReadLevel(AShooterCharacter* body)
    {
        if (!body) return 0;
        try
        {
            UPrimalCharacterStatusComponent* stats = body->MyCharacterStatusComponentField();
            if (!stats) return 0;
            const int grown = stats->BaseCharacterLevelField() + static_cast<int>(stats->ExtraCharacterLevelField());
            return grown > 0 ? grown : 0;
        }
        catch (...) { return 0; }
    }

    inline int ReadLevel(AShooterPlayerController* pc)
    {
        if (!pc) return 0;
        try { return ReadLevel(pc->GetPlayerCharacter()); }
        catch (...) { return 0; }
    }

    inline void KeepOld(std::vector<std::string>& older, const std::string& was, const std::string& now)
    {
        if (was.empty() || was == now) return;
        if (now.empty()) return;
        for (const std::string& one : older) if (one == was) return;

        older.push_back(was);
        while (older.size() > 3) older.erase(older.begin());
    }

    inline void Remember(const std::string& eos, const std::string& name, int level)
    {
        if (eos.empty()) return;

        Store::Seen& row = Store::seen[eos];
        const bool moved = (level > 0 && level != row.level)
            || (!name.empty() && name != row.name);

        if (!name.empty()) { KeepOld(row.older, row.name, name); row.name = name; }
        if (level > 0) row.level = level;
        row.at = Store::Now();

        if (moved)
        {
            Store::MarkDirty();
            if (isDebug && level > 0)
                Log::GetLog()->info("I now have {} at level {}.", name.empty() ? eos : name, level);
        }
    }

    inline void Note(AShooterPlayerController* pc, const std::string& eos)
    {
        if (!pc || eos.empty()) return;

        Store::Seen& row = Store::seen[eos];
        bool moved = false;

        const std::string account = Lineup::AccountNameOf(pc);
        if (!account.empty() && account != row.name)
        { KeepOld(row.older, row.name, account); row.name = account; moved = true; }

        const std::string survivor = Lineup::SurvivorNameOf(pc);
        if (!survivor.empty() && survivor != row.survivor)
        { KeepOld(row.older, row.survivor, survivor); row.survivor = survivor; moved = true; }

        const std::string tribe = Lineup::TribeNameOf(pc);
        if (!tribe.empty() && tribe != row.tribe) { row.tribe = tribe; moved = true; }

        const long long numberId = Lineup::NumberIdOf(pc);
        if (numberId != 0 && numberId != row.numberId) { row.numberId = numberId; moved = true; }

        const int level = ReadLevel(pc);
        if (level > 0 && level != row.level) { row.level = level; moved = true; }

        row.at = Store::Now();

        if (moved)
        {
            Store::MarkDirty();
            if (isDebug)
                Log::GetLog()->info("I wrote down who {} is. Survivor {}, account {}, tribe {}, player id {}.",
                    eos, row.survivor.empty() ? "none yet" : row.survivor,
                    row.name.empty() ? "none yet" : row.name,
                    row.tribe.empty() ? "none" : row.tribe, row.numberId);
        }
    }

    inline void NoteBody(AShooterCharacter* body, const std::string& eos)
    {
        if (!body || eos.empty()) return;

        Store::Seen& row = Store::seen[eos];
        bool moved = false;

        try
        {
            const std::string survivor = body->PlayerNameField().ToStringUTF8();
            if (!survivor.empty() && survivor != row.survivor)
            { KeepOld(row.older, row.survivor, survivor); row.survivor = survivor; moved = true; }
        }
        catch (...) {}

        const int level = ReadLevel(body);
        if (level > 0 && level != row.level) { row.level = level; moved = true; }

        row.at = Store::Now();
        if (moved) Store::MarkDirty();
    }

    inline int Recall(const std::string& eos)
    {
        auto found = Store::seen.find(eos);
        return found == Store::seen.end() ? 0 : found->second.level;
    }

    inline std::string NameFor(const std::string& eos)
    {
        auto found = Store::seen.find(eos);
        return found == Store::seen.end() ? std::string("") : found->second.name;
    }

    inline int LevelFor(const std::string& eos, AShooterPlayerController* pc)
    {
        const int live = ReadLevel(pc);
        if (live > 0)
        {
            Remember(eos, "", live);
            return live;
        }
        return Recall(eos);
    }

    inline void Sweep()
    {
        try
        {
            auto& list = AsaApi::GetApiUtils().GetWorld()->PlayerControllerListField();
            for (TWeakObjectPtr<APlayerController> weak : list)
            {
                auto* pc = static_cast<AShooterPlayerController*>(weak.Get());
                if (!pc) continue;

                const std::string eos = AsaApi::GetApiUtils().GetEOSIDFromController(pc).ToStringUTF8();
                if (eos.empty()) continue;

                Note(pc, eos);
            }
        }
        catch (...) {}
    }

    inline void Forget()
    {
        const int days = get<int>("Levels", "RememberDays", 30);
        if (days <= 0) return;

        const long long cutoff = Store::Now() - static_cast<long long>(days) * 86400;

        std::vector<std::string> stale;
        for (auto& [eos, row] : Store::seen)
            if (row.at > 0 && row.at < cutoff && Store::bounties.find(eos) == Store::bounties.end())
                stale.push_back(eos);

        for (const auto& eos : stale) Store::seen.erase(eos);
        if (!stale.empty()) Store::MarkDirty();
    }

    inline bool BlocksUnknown()
    {
        const std::string how = str("Levels", "WhenLevelUnknown", "allow");
        return how == "block" || how == "Block" || how == "BLOCK";
    }

    inline Verdict MayBeHunted(int targetLevel, int placerLevel)
    {
        Verdict call;
        if (!RulesOn() || !AnyRuleSet()) return call;

        const int floorLevel = get<int>("Levels", "MinTargetLevel", 0);
        const int ceilLevel = get<int>("Levels", "MaxTargetLevel", 0);
        const int placerFloor = get<int>("Levels", "MinPlacerLevel", 0);
        const int drop = get<int>("Levels", "MaxLevelsBelowPlacer", 0);
        const bool shy = BlocksUnknown();

        if (targetLevel <= 0 && shy)
        {
            call.open = false;
            call.tag = "level_unknown";
            call.say = Lang::Get("lvl_unknown");
            return call;
        }

        if (targetLevel > 0 && floorLevel > 0 && targetLevel < floorLevel)
        {
            call.open = false;
            call.tag = "target_too_low";
            call.say = Lang::Get("lvl_target_low", targetLevel, floorLevel);
            return call;
        }

        if (targetLevel > 0 && ceilLevel > 0 && targetLevel > ceilLevel)
        {
            call.open = false;
            call.tag = "target_too_high";
            call.say = Lang::Get("lvl_target_high", targetLevel, ceilLevel);
            return call;
        }

        if (placerFloor > 0)
        {
            if (placerLevel <= 0 && shy)
            {
                call.open = false;
                call.tag = "level_unknown";
                call.say = Lang::Get("lvl_unknown");
                return call;
            }
            if (placerLevel > 0 && placerLevel < placerFloor)
            {
                call.open = false;
                call.tag = "placer_too_low";
                call.say = Lang::Get("lvl_placer_low", placerFloor, placerLevel);
                return call;
            }
        }

        if (drop > 0 && placerLevel > 0 && targetLevel > 0 && placerLevel - targetLevel > drop)
        {
            call.open = false;
            call.tag = "gap_too_big";
            call.say = Lang::Get("lvl_gap", drop, placerLevel - targetLevel);
            return call;
        }

        return call;
    }

    inline Verdict StillHuntable(int targetLevel)
    {
        return MayBeHunted(targetLevel, 0);
    }
}
