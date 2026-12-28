#pragma once

#include "BountyBoard.h"
#include "Store.h"
#include "Precinct.h"
#include "Lineup.h"
#include "Lang.h"

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace BountyBoard::Trail
{
    struct Sighting
    {
        bool known = false;
        bool online = false;
        bool here = false;
        bool cold = false;
        std::string server;
        long long at = 0;
    };

    inline std::unordered_map<std::string, std::string> lastTold;
    inline std::unordered_set<std::string> hereNow;
    inline long long hereAt = 0;

    inline bool On() { return get<bool>("Tracking", "Enabled", true); }

    inline int ColdHours()
    {
        const int n = get<int>("Tracking", "ColdAfterHours", 72);
        return n < 0 ? 0 : n;
    }

    inline const std::unordered_set<std::string>& HereNow()
    {
        const long long now = Store::Now();
        if (now != hereAt)
        {
            hereAt = now;
            hereNow.clear();
            for (const std::string& eos : Precinct::WhoIsOnline()) hereNow.insert(eos);
        }
        return hereNow;
    }

    inline Sighting Find(const std::string& eos)
    {
        Sighting best;
        if (eos.empty() || !On()) return best;

        const long long now = Store::Now();

        if (HereNow().count(eos) != 0)
        {
            best.known = true;
            best.online = true;
            best.here = true;
            best.server = Precinct::myName;
            best.at = now;
        }
        else
        {
            auto mine = Store::seen.find(eos);
            if (mine != Store::seen.end() && mine->second.at > 0)
            {
                best.known = true;
                best.here = true;
                best.server = Precinct::myName;
                best.at = mine->second.at;
            }
        }

        for (const Precinct::Peer& p : Precinct::peers)
        {
            for (const Precinct::Mark& m : p.trail)
            {
                if (m.eos != eos) continue;

                const bool better = !best.known
                    || (m.on && !best.online)
                    || (m.on == best.online && m.at > best.at);

                if (better)
                {
                    best.known = true;
                    best.online = m.on;
                    best.here = false;
                    best.server = p.name;
                    best.at = m.at;
                }
            }
        }

        if (best.known && !best.online)
        {
            const long long cold = static_cast<long long>(ColdHours()) * 3600;
            if (cold > 0 && best.at > 0 && now - best.at > cold) best.cold = true;
        }

        if (best.server.empty()) best.known = false;
        return best;
    }

    inline bool Worth(const Sighting& spot)
    {
        return spot.known && !spot.cold && !spot.server.empty();
    }

    inline std::string MapOf(const Sighting& spot, const std::string& fallback)
    {
        return Worth(spot) ? spot.server : fallback;
    }

    inline std::string Phrase(const Sighting& spot)
    {
        if (!Worth(spot)) return std::string();

        if (spot.online)
            return Lang::Get(spot.here ? "trail_here" : "trail_live", spot.server.c_str());

        const long long gap = Store::Now() - spot.at;
        return Lang::Get("trail_cold", spot.server.c_str(), Lineup::Ago(gap < 0 ? 0 : gap).c_str());
    }

    inline std::string Where(const std::string& eos) { return Phrase(Find(eos)); }

    inline bool Crossed(const std::string& eos, const Sighting& spot)
    {
        if (!Worth(spot)) return false;

        auto told = lastTold.find(eos);
        const bool moved = told != lastTold.end() && told->second != spot.server;
        lastTold[eos] = spot.server;
        return moved;
    }

    inline void Forget(const std::string& eos) { lastTold.erase(eos); }
}
