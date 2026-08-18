#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "BountyBoard.h"
#include <cctype>
#include <string>

namespace BountyBoard::PointsDesk
{
    using AddPointsFn   = bool (*)(int, const FString&);
    using SpendPointsFn = bool (*)(int, const FString&);
    using GetPointsFn   = int  (*)(const FString&);

    using WHandFn = bool (*)(const FString&, const int&);
    using WTakeFn = bool (*)(const FString&, const int&);
    using WReadFn = int  (*)(const FString&);

    inline AddPointsFn   addFn   = nullptr;
    inline SpendPointsFn spendFn = nullptr;
    inline GetPointsFn   getFn   = nullptr;

    inline WHandFn wHandFn = nullptr;
    inline WTakeFn wTakeFn = nullptr;
    inline WReadFn wReadFn = nullptr;

    inline bool linked = false;
    inline bool onWShop = false;
    inline std::string tillName = "none";

    inline void Forget()
    {
        addFn = nullptr; spendFn = nullptr; getFn = nullptr;
        wHandFn = nullptr; wTakeFn = nullptr; wReadFn = nullptr;
        linked = false; onWShop = false; tillName = "none";
    }

    inline std::string Plain(const std::string& raw)
    {
        std::string out;
        for (const char c : raw)
            out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return out;
    }

    inline bool ReachArkShop()
    {
        HMODULE h = GetModuleHandleA("ArkShop.dll");
        if (!h) return false;

        addFn   = reinterpret_cast<AddPointsFn>  (GetProcAddress(h, "?AddPoints@Points@ArkShop@@YA_NHAEBVFString@@@Z"));
        spendFn = reinterpret_cast<SpendPointsFn>(GetProcAddress(h, "?SpendPoints@Points@ArkShop@@YA_NHAEBVFString@@@Z"));
        getFn   = reinterpret_cast<GetPointsFn>  (GetProcAddress(h, "?GetPoints@Points@ArkShop@@YAHAEBVFString@@@Z"));

        if (addFn && spendFn && getFn)
        {
            linked = true; onWShop = false; tillName = "ArkShop";
            return true;
        }

        addFn = nullptr; spendFn = nullptr; getFn = nullptr;
        Log::GetLog()->warn("ArkShop is running here but it did not answer me about points, so I can not use it for bounties.");
        return false;
    }

    inline bool ReachWShop()
    {
        HMODULE h = GetModuleHandleA("WShop.dll");
        if (!h) return false;

        wHandFn = reinterpret_cast<WHandFn>(GetProcAddress(h, "?AddPointsToPlayer@WShop@@YA_NAEBVFString@@AEBH@Z"));
        wTakeFn = reinterpret_cast<WTakeFn>(GetProcAddress(h, "?SpendPlayersPoints@WShop@@YA_NAEBVFString@@AEBH@Z"));
        wReadFn = reinterpret_cast<WReadFn>(GetProcAddress(h, "?GetPlayerPoints@WShop@@YAHAEBVFString@@@Z"));

        if (wHandFn && wTakeFn && wReadFn)
        {
            linked = true; onWShop = true; tillName = "WShop";
            return true;
        }

        wHandFn = nullptr; wTakeFn = nullptr; wReadFn = nullptr;
        Log::GetLog()->warn("WShop is running here but it did not answer me about points, so I can not use it for bounties.");
        return false;
    }

    inline void Init(bool wantShop, const std::string& wanted)
    {
        Forget();
        if (!wantShop) { if (isDebug) Log::GetLog()->info("You turned the points shop off in the config, so I will keep track of points myself."); return; }

        const std::string pick = Plain(wanted);

        if (pick == "arkshop")
            ReachArkShop();
        else if (pick == "wshop")
            ReachWShop();
        else
        {
            if (!pick.empty() && pick != "auto")
                Log::GetLog()->warn("I do not know a shop called {}. Write ArkShop, WShop, or Auto in the Provider setting. For now I will take whichever one is running.", wanted);
            if (!ReachArkShop())
                ReachWShop();
        }

        if (linked)
        {
            if (isDebug)
                Log::GetLog()->info("{} is holding the points, so bounties are paid from there.", tillName);
            return;
        }

        Log::GetLog()->warn("I could not reach a points shop, so I will keep track of points myself. Install ArkShop or WShop if you want bounties paid from your shop.");
    }

    inline int  GetPoints(const FString& eos)
    {
        if (!linked) return 0;
        return onWShop ? wReadFn(eos) : getFn(eos);
    }
    inline bool SpendPoints(int amount, const FString& e)
    {
        const bool ok = !linked ? false : (onWShop ? wTakeFn(e, amount) : spendFn(amount, e));
        if (isDebug)
            Log::GetLog()->info("Taking {} points off {} answered {}.",
                amount, e.ToStringUTF8(), ok ? "paid" : "refused");
        return ok;
    }
    inline bool AddPoints(int amount, const FString& e)
    {
        const bool ok = !linked ? false : (onWShop ? wHandFn(e, amount) : addFn(amount, e));
        if (isDebug)
            Log::GetLog()->info("Handing {} points to {} answered {}.",
                amount, e.ToStringUTF8(), ok ? "done" : "refused");
        return ok;
    }
}

namespace BountyBoard::PermissionsBridge
{
    using HasPermFn = bool (*)(const FString&, const FString&);

    inline HasPermFn pHasPerm = nullptr;
    inline bool linked = false;

    inline void Init(bool wantPerms)
    {
        linked = false; pHasPerm = nullptr;
        if (!wantPerms) { if (isDebug) Log::GetLog()->info("You turned the Permissions check off in the config, so anyone can place a bounty."); return; }

        HMODULE h = GetModuleHandleA("Permissions.dll");
        if (!h) { Log::GetLog()->warn("I did not find Permissions.dll, so anyone can place a bounty."); return; }

        pHasPerm = reinterpret_cast<HasPermFn>(GetProcAddress(h, "?IsPlayerHasPermission@Permissions@@YA_NAEBVFString@@0@Z"));

        linked = (pHasPerm != nullptr);
        if (linked)
        {
            if (isDebug)
                Log::GetLog()->info("I found Permissions and linked up. I will check who may place a bounty.");
        }
        else
            Log::GetLog()->warn("I found Permissions.dll but I could not reach its check, so I will let everyone place bounties for now.");
    }

    inline bool HasPermission(const FString& eos, const FString& perm)
    {
        const bool ok = (linked && pHasPerm) ? pHasPerm(eos, perm) : true;
        if (isDebug)
            Log::GetLog()->info("I asked Permissions about {} for {} and got {}.",
                perm.ToStringUTF8(), eos.ToStringUTF8(), ok ? "yes" : "no");
        return ok;
    }
    inline bool allowed(const FString& eos, const FString& perm)
    {
        const bool ok = (linked && pHasPerm) ? pHasPerm(eos, perm) : false;
        if (isDebug)
            Log::GetLog()->info("I asked Permissions about {} for {} and got {}.",
                perm.ToStringUTF8(), eos.ToStringUTF8(), ok ? "yes" : "no");
        return ok;
    }
}
