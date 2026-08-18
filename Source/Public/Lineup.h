#pragma once

#include "BountyBoard.h"
#include "Store.h"
#include "Shorthand.h"
#include "Lang.h"

#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cctype>
#include <cstddef>

namespace BountyBoard::Lineup
{
    using Shorthand::Plain;
    using Shorthand::Tight;
    using Shorthand::Bare;
    using Shorthand::Typos;
    using Shorthand::Starts;
    using Shorthand::Inside;
    using Shorthand::HexId;
    using Shorthand::AllDigits;
    using Shorthand::ReadStake;
    using Shorthand::Chop;

    inline constexpr int markId = 100;
    inline constexpr int markFloor = 30;
    inline constexpr int markGap = 4;
    inline constexpr std::size_t partFloor = 3;

    enum class Kind { Survivor = 0, Account = 1, Older = 2, Tribe = 3 };

    struct Tag
    {
        std::string plain;
        std::string tight;
        std::string bare;
        Kind kind = Kind::Survivor;
    };

    struct Face
    {
        std::string eos;
        std::string survivor;
        std::string account;
        std::string tribe;
        std::vector<std::string> older;
        long long numberId = 0;
        long long lastSeen = 0;
        int level = 0;
        bool online = false;
        AShooterPlayerController* pc = nullptr;
        std::vector<Tag> tags;
        int mark = 0;
        bool guessed = false;

        std::string Label() const
        {
            if (!survivor.empty()) return survivor;
            if (!account.empty()) return account;
            return eos;
        }
    };

    struct Ask
    {
        std::string typed;
        std::string plain;
        std::string tight;
        std::string bare;
        std::string wantEos;
        long long wantNumber = 0;
        int wantSlot = 0;
        bool revenge = false;
        bool onlySurvivor = false;
        bool onlyAccount = false;
        bool onlyTribe = false;
        std::size_t shortest = 3;
        int room = 0;
    };

    struct Callout
    {
        bool solved = false;
        bool crowded = false;
        bool expired = false;
        bool noKiller = false;
        bool guessed = false;
        Face pick;
        std::vector<Face> board;
        std::string typed;
        long long carried = 0;
    };

    struct Slate
    {
        long long at = 0;
        long long stake = 0;
        std::vector<std::string> ids;
        std::vector<std::string> shown;
    };

    struct Grudge
    {
        std::string eos;
        std::string name;
        long long at = 0;
    };

    inline std::unordered_map<std::string, Slate> pending;
    inline std::unordered_map<std::string, Grudge> grudges;

    inline bool WantsSurvivor() { return get<bool>("Targeting", "MatchCharacterName", true); }
    inline bool WantsAccount()  { return get<bool>("Targeting", "MatchPlatformName", true); }
    inline bool WantsTribe()    { return get<bool>("Targeting", "MatchTribeName", true); }
    inline bool WantsOlder()    { return get<bool>("Targeting", "MatchOldNames", true); }
    inline bool WantsOffline()  { return get<bool>("Targeting", "AllowOffline", true); }
    inline bool WantsTypos()    { return get<bool>("Targeting", "FuzzyTypos", true); }
    inline bool WantsRevenge()  { return get<bool>("Targeting", "RevengeTarget", true); }
    inline bool AsksFirst()     { return get<bool>("Targeting", "ConfirmNearMiss", true); }

    inline int TypoRoom()   { const int n = get<int>("Targeting", "MaxTypos", 2); return n < 0 ? 0 : (std::min)(n, 4); }
    inline int TypoFloor()  { const int n = get<int>("Targeting", "MinTypoLength", 3); return n < 2 ? 2 : n; }

    inline int RoomForLength(int room, std::size_t len)
    {
        if (len <= 4) return (std::min)(room, 1);
        if (len <= 7) return (std::min)(room, 2);
        return room;
    }

    inline int Choices()    { const int n = get<int>("Targeting", "ShowChoices", 5); return n < 2 ? 2 : (std::min)(n, 9); }
    inline int PickWindow() { const int n = get<int>("Targeting", "PickSeconds", 90); return n < 10 ? 10 : n; }
    inline int OfflineDays(){ const int n = get<int>("Targeting", "OfflineDays", 30); return n < 0 ? 0 : n; }
    inline int RevengeMins(){ const int n = get<int>("Targeting", "RevengeMinutes", 30); return n < 1 ? 1 : n; }

    inline std::string Ago(long long seconds)
    {
        if (seconds < 90) return Lang::Get("ago_now");
        if (seconds < 5400) return Lang::Get("ago_mins", seconds / 60);
        if (seconds < 172800) return Lang::Get("ago_hours", seconds / 3600);
        return Lang::Get("ago_days", seconds / 86400);
    }

    inline std::string EosOfPc(AShooterPlayerController* pc)
    {
        if (!pc) return "";
        try { return AsaApi::GetApiUtils().GetEOSIDFromController(pc).ToStringUTF8(); }
        catch (...) { return ""; }
    }

    inline std::string AccountNameOf(AShooterPlayerController* pc)
    {
        if (!pc) return "";
        try { return AsaApi::GetApiUtils().GetSteamName(pc).ToStringUTF8(); }
        catch (...) { return ""; }
    }

    inline std::string SurvivorNameOf(AShooterPlayerController* pc)
    {
        if (!pc) return "";

        try
        {
            AShooterCharacter* body = pc->GetPlayerCharacter();
            if (body != nullptr)
            {
                const std::string got = body->PlayerNameField().ToStringUTF8();
                if (!got.empty()) return got;
            }
        }
        catch (...) {}

        try
        {
            auto* state = static_cast<AShooterPlayerState*>(pc->PlayerStateField().Get());
            if (state != nullptr)
            {
                const std::string got = state->MyPlayerDataStructField().PlayerNameField().ToStringUTF8();
                if (!got.empty()) return got;
            }
        }
        catch (...) {}

        return "";
    }

    inline std::string TribeNameOf(AShooterPlayerController* pc)
    {
        if (!pc) return "";
        try
        {
            auto* state = static_cast<AShooterPlayerState*>(pc->PlayerStateField().Get());
            if (state != nullptr) return state->MyTribeDataField().TribeNameField().ToStringUTF8();
        }
        catch (...) {}
        return "";
    }

    inline long long NumberIdOf(AShooterPlayerController* pc)
    {
        if (!pc) return 0;
        try { return static_cast<long long>(pc->LinkedPlayerIDField()); }
        catch (...) { return 0; }
    }

    struct Wanted
    {
        bool survivor = true;
        bool account = true;
        bool older = true;
        bool tribe = true;
        bool offline = true;
        long long cutoff = 0;
    };

    inline void Dress(Face& face, const Wanted& look)
    {
        auto add = [&face](const std::string& raw, Kind kind)
        {
            if (raw.empty()) return;
            Tag tag;
            tag.plain = Plain(raw);
            if (tag.plain.empty()) return;
            tag.tight = Tight(tag.plain);
            tag.bare = Bare(tag.plain);
            tag.kind = kind;
            for (const Tag& had : face.tags)
                if (had.plain == tag.plain && had.kind == tag.kind) return;
            face.tags.push_back(tag);
        };

        if (look.survivor) add(face.survivor, Kind::Survivor);
        if (look.account) add(face.account, Kind::Account);
        if (look.older) for (const std::string& one : face.older) add(one, Kind::Older);
        if (look.tribe) add(face.tribe, Kind::Tribe);
    }

    inline std::vector<Face> Roster()
    {
        Wanted look;
        look.survivor = WantsSurvivor();
        look.account = WantsAccount();
        look.older = WantsOlder();
        look.tribe = WantsTribe();
        look.offline = WantsOffline();

        const long long days = static_cast<long long>(OfflineDays());
        look.cutoff = days > 0 ? Store::Now() - days * 86400 : 0;

        std::unordered_map<std::string, Face> byId;

        try
        {
            auto& list = AsaApi::GetApiUtils().GetWorld()->PlayerControllerListField();
            for (TWeakObjectPtr<APlayerController> weak : list)
            {
                auto* pc = static_cast<AShooterPlayerController*>(weak.Get());
                if (pc == nullptr) continue;

                const std::string eos = EosOfPc(pc);
                if (eos.empty()) continue;

                Face face;
                face.eos = eos;
                face.pc = pc;
                face.online = true;
                face.survivor = SurvivorNameOf(pc);
                face.account = AccountNameOf(pc);
                face.tribe = TribeNameOf(pc);
                face.numberId = NumberIdOf(pc);
                face.lastSeen = Store::Now();
                byId[eos] = face;
            }
        }
        catch (...) {}

        for (const auto& [eos, row] : Store::seen)
        {
            auto found = byId.find(eos);
            if (found != byId.end())
            {
                Face& face = found->second;
                if (face.survivor.empty()) face.survivor = row.survivor;
                if (face.account.empty()) face.account = row.name;
                if (face.tribe.empty()) face.tribe = row.tribe;
                if (face.numberId == 0) face.numberId = row.numberId;
                if (face.level == 0) face.level = row.level;
                face.older = row.older;
                continue;
            }

            if (!look.offline) continue;
            if (look.cutoff > 0 && row.at > 0 && row.at < look.cutoff) continue;

            Face face;
            face.eos = eos;
            face.survivor = row.survivor;
            face.account = row.name;
            face.tribe = row.tribe;
            face.older = row.older;
            face.numberId = row.numberId;
            face.level = row.level;
            face.lastSeen = row.at;
            byId[eos] = face;
        }

        for (const auto& [eos, bounty] : Store::bounties)
        {
            if (byId.find(eos) != byId.end()) continue;
            if (!look.offline) continue;

            Face face;
            face.eos = eos;
            face.survivor = bounty.targetName;
            byId[eos] = face;
        }

        std::vector<Face> out;
        out.reserve(byId.size());
        for (auto& [eos, face] : byId)
        {
            Dress(face, look);
            out.push_back(face);
        }
        return out;
    }

    inline Ask Read(const std::string& typed)
    {
        Ask q;
        q.typed = typed;
        q.shortest = static_cast<std::size_t>(TypoFloor());
        q.room = WantsTypos() ? TypoRoom() : 0;

        std::string body = typed;
        const std::size_t colon = body.find(':');

        if (colon != std::string::npos && colon > 0 && colon + 1 < body.size())
        {
            const std::string head = Plain(body.substr(0, colon));
            const std::string rest = body.substr(colon + 1);

            const bool idHead = head == "id" || head == "pid" || head == "playerid";

            if (head == "eos" || (idHead && HexId(rest)))
            {
                q.wantEos = rest;
                body.clear();
            }
            else if (idHead)
            {
                if (AllDigits(rest)) { try { q.wantNumber = std::stoll(rest); } catch (const std::exception&) {} }
                body.clear();
            }
            else if (head == "name" || head == "steam" || head == "account")
            { q.onlyAccount = true; body = rest; }
            else if (head == "char" || head == "survivor" || head == "player")
            { q.onlySurvivor = true; body = rest; }
            else if (head == "tribe")
            { q.onlyTribe = true; body = rest; }
        }

        if (!q.wantEos.empty() || q.wantNumber > 0)
        {
            q.plain = Plain(q.typed);
            q.tight = Tight(q.plain);
            q.bare = Bare(q.plain);
            return q;
        }

        const std::string quiet = Plain(body);

        if (!quiet.empty() && quiet[0] == '#' && AllDigits(quiet.substr(1)))
        {
            try { q.wantSlot = std::stoi(quiet.substr(1)); }
            catch (const std::exception&) { q.wantSlot = 0; }
        }
        else if (WantsRevenge() && (quiet == "last" || quiet == "killer" || quiet == "revenge"))
        {
            q.revenge = true;
        }
        else if (HexId(body))
        {
            q.wantEos = body;
        }
        else if (AllDigits(body) && body.size() >= 4)
        {
            try { q.wantNumber = std::stoll(body); }
            catch (const std::exception&) { q.wantNumber = 0; }
        }

        q.plain = quiet;
        q.tight = Tight(quiet);
        q.bare = Bare(quiet);
        return q;
    }

    struct Grade
    {
        int mark = 0;
        bool guess = false;
    };

    inline Grade Weigh(const Tag& tag, const Ask& q)
    {
        Grade out;

        if (q.onlySurvivor && tag.kind != Kind::Survivor) return out;
        if (q.onlyAccount && tag.kind != Kind::Account) return out;
        if (q.onlyTribe && tag.kind != Kind::Tribe) return out;
        if (!q.onlyTribe && tag.kind == Kind::Tribe && q.plain.size() < partFloor) return out;

        int mark = 0;

        if (tag.plain == q.plain) mark = 90;
        else if (!q.tight.empty() && tag.tight == q.tight) mark = 82;
        else if (!q.bare.empty() && tag.bare == q.bare) mark = 74;
        else if (!q.plain.empty() && Starts(tag.plain, q.plain)) mark = 66;
        else if (!q.tight.empty() && Starts(tag.tight, q.tight)) mark = 62;
        else if (q.tight.size() >= partFloor && Inside(tag.tight, q.tight)) mark = 54;
        else if (q.bare.size() >= partFloor && Inside(tag.bare, q.bare)) mark = 46;
        else if (q.room > 0
            && q.tight.size() >= q.shortest
            && tag.tight.size() >= q.shortest)
        {
            const std::size_t shorter = (std::min)(q.tight.size(), tag.tight.size());
            const int allowed = RoomForLength(q.room, shorter);
            if (allowed > 0)
            {
                const int slips = Typos(tag.tight, q.tight, allowed + 1);
                if (slips > 0 && slips <= allowed) { mark = 38 - (slips - 1) * 4; out.guess = true; }
                else if (slips > 0 && slips <= allowed + 1) { mark = 26; out.guess = true; }
            }
        }

        if (mark == 0) return out;

        switch (tag.kind)
        {
        case Kind::Survivor: mark += 3; break;
        case Kind::Account:  mark += 2; break;
        case Kind::Older:    mark -= 6; break;
        case Kind::Tribe:    mark -= 12; break;
        }

        out.mark = mark;
        return out;
    }

    inline void Offer(const std::string& askerEos, const std::vector<Face>& board, long long stake)
    {
        if (askerEos.empty()) return;

        Slate slate;
        slate.at = Store::Now();
        slate.stake = stake;
        for (const Face& one : board)
        {
            slate.ids.push_back(one.eos);
            slate.shown.push_back(one.Label());
        }
        pending[askerEos] = slate;
    }

    inline void Tidy()
    {
        const long long now = Store::Now();
        const long long window = static_cast<long long>(PickWindow());

        for (auto it = pending.begin(); it != pending.end();)
        {
            if (now - it->second.at > window) it = pending.erase(it);
            else ++it;
        }

        const long long grudgeWindow = static_cast<long long>(RevengeMins()) * 60;
        for (auto it = grudges.begin(); it != grudges.end();)
        {
            if (now - it->second.at > grudgeWindow) it = grudges.erase(it);
            else ++it;
        }
    }

    inline void RememberKill(const std::string& victimEos, const std::string& killerEos, const std::string& killerName)
    {
        if (victimEos.empty() || killerEos.empty() || victimEos == killerEos) return;

        Grudge one;
        one.eos = killerEos;
        one.name = killerName;
        one.at = Store::Now();
        grudges[victimEos] = one;
    }

    inline Callout ById(const std::string& eos, const std::vector<Face>& roster)
    {
        Callout out;
        for (const Face& one : roster)
        {
            if (one.eos != eos) continue;
            out.solved = true;
            out.pick = one;
            out.pick.mark = markId;
            return out;
        }

        if (HexId(eos))
        {
            Face made;
            made.eos = eos;
            out.solved = true;
            out.pick = made;
            out.pick.mark = markId;
        }
        return out;
    }

    inline Callout Search(AShooterPlayerController* asker, const std::string& typed)
    {
        Callout out;
        out.typed = typed;

        const std::string askerEos = asker ? EosOfPc(asker) : std::string("console");
        const Ask q = Read(typed);
        const std::vector<Face> roster = Roster();

        if (q.wantSlot > 0)
        {
            auto slate = pending.find(askerEos);
            if (slate == pending.end()
                || Store::Now() - slate->second.at > static_cast<long long>(PickWindow())
                || slate->second.ids.empty())
            { out.expired = true; return out; }

            const std::size_t want = static_cast<std::size_t>(q.wantSlot);
            if (want > slate->second.ids.size()) { out.expired = true; return out; }

            out.carried = slate->second.stake;
            Callout hit = ById(slate->second.ids[want - 1], roster);
            hit.typed = typed;
            hit.carried = out.carried;
            return hit;
        }

        if (q.revenge)
        {
            auto grudge = grudges.find(askerEos);
            if (grudge == grudges.end()
                || Store::Now() - grudge->second.at > static_cast<long long>(RevengeMins()) * 60)
            { out.noKiller = true; return out; }

            Callout hit = ById(grudge->second.eos, roster);
            if (!hit.solved) { out.noKiller = true; return out; }

            hit.typed = typed;
            if (hit.pick.survivor.empty() && hit.pick.account.empty())
                hit.pick.survivor = grudge->second.name;
            return hit;
        }

        if (!q.wantEos.empty()) return ById(q.wantEos, roster);

        if (q.wantNumber > 0)
        {
            for (const Face& one : roster)
            {
                if (one.numberId != q.wantNumber) continue;
                out.solved = true;
                out.pick = one;
                out.pick.mark = markId;
                return out;
            }
        }

        if (q.plain.empty()) return out;

        std::vector<Face> scored;
        for (const Face& one : roster)
        {
            Grade best;
            for (const Tag& tag : one.tags)
            {
                const Grade got = Weigh(tag, q);
                if (got.mark > best.mark) best = got;
            }
            if (best.mark <= 0) continue;

            Face copy = one;
            copy.mark = best.mark + (one.online ? 6 : 0);
            copy.guessed = best.guess;
            scored.push_back(copy);
        }

        if (scored.empty()) return out;

        std::sort(scored.begin(), scored.end(), [](const Face& a, const Face& b)
        {
            if (a.mark != b.mark) return a.mark > b.mark;
            if (a.online != b.online) return a.online;
            if (a.lastSeen != b.lastSeen) return a.lastSeen > b.lastSeen;
            return a.Label() < b.Label();
        });

        const std::size_t shown = static_cast<std::size_t>(Choices());
        for (std::size_t i = 0; i < scored.size() && i < shown; ++i) out.board.push_back(scored[i]);

        if (scored[0].mark < markFloor) return out;

        const bool tie = scored.size() > 1
            && scored[1].mark >= markFloor
            && scored[0].mark - scored[1].mark <= markGap;

        if (tie)
        {
            out.crowded = true;
            out.board.clear();
            for (std::size_t i = 0; i < scored.size() && i < shown; ++i)
                if (scored[i].mark >= markFloor) out.board.push_back(scored[i]);
            return out;
        }

        out.solved = true;
        out.pick = scored[0];
        out.guessed = scored[0].guessed;
        return out;
    }
}
