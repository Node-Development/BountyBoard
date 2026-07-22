#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>

namespace BountyBoard::ArkShopBridge
{
    using AddPointsFn   = bool (*)(int, const FString&);
    using SpendPointsFn = bool (*)(int, const FString&);
    using GetPointsFn   = int  (*)(const FString&);

    inline AddPointsFn   addFn   = nullptr;
    inline SpendPointsFn spendFn = nullptr;
    inline GetPointsFn   getFn   = nullptr;
    inline bool linked = false;

    inline void Init(bool wantShop)
    {
        linked = false; addFn = nullptr; spendFn = nullptr; getFn = nullptr;
        if (!wantShop) { Log::GetLog()->info("You turned ArkShop off in the config, so I will keep track of points myself."); return; }

        HMODULE h = GetModuleHandleA("ArkShop.dll");
        if (!h) { Log::GetLog()->warn("I did not find ArkShop.dll, so I will keep track of points myself."); return; }

        addFn   = reinterpret_cast<AddPointsFn>  (GetProcAddress(h, "?AddPoints@Points@ArkShop@@YA_NHAEBVFString@@@Z"));
        spendFn = reinterpret_cast<SpendPointsFn>(GetProcAddress(h, "?SpendPoints@Points@ArkShop@@YA_NHAEBVFString@@@Z"));
        getFn   = reinterpret_cast<GetPointsFn>  (GetProcAddress(h, "?GetPoints@Points@ArkShop@@YAHAEBVFString@@@Z"));

        linked = (addFn && spendFn && getFn);
        if (linked)
            Log::GetLog()->info("I found ArkShop and linked up. Bounties will pay out in shop points.");
        else
            Log::GetLog()->warn("I found ArkShop.dll but I could not reach its points calls, so I will keep track of points myself.");
    }

    inline int  GetPoints(const FString& eos)             { return (linked && getFn)   ? getFn(eos)         : 0;     }
    inline bool SpendPoints(int amount, const FString& e) { return (linked && spendFn) ? spendFn(amount, e) : false; }
    inline bool AddPoints(int amount, const FString& e)   { return (linked && addFn)   ? addFn(amount, e)   : false; }
}

namespace BountyBoard::PermissionsBridge
{
    using HasPermFn = bool (*)(const FString&, const FString&);

    inline HasPermFn pHasPerm = nullptr;
    inline bool linked = false;

    inline void Init(bool wantPerms)
    {
        linked = false; pHasPerm = nullptr;
        if (!wantPerms) { Log::GetLog()->info("You turned the Permissions check off in the config, so anyone can place a bounty."); return; }

        HMODULE h = GetModuleHandleA("Permissions.dll");
        if (!h) { Log::GetLog()->warn("I did not find Permissions.dll, so anyone can place a bounty."); return; }

        pHasPerm = reinterpret_cast<HasPermFn>(GetProcAddress(h, "?IsPlayerHasPermission@Permissions@@YA_NAEBVFString@@0@Z"));

        linked = (pHasPerm != nullptr);
        if (linked)
            Log::GetLog()->info("I found Permissions and linked up. I will check who may place a bounty.");
        else
            Log::GetLog()->warn("I found Permissions.dll but I could not reach its check, so I will let everyone place bounties for now.");
    }

    inline bool HasPermission(const FString& eos, const FString& perm)
    {
        return (linked && pHasPerm) ? pHasPerm(eos, perm) : true;
    }
    inline bool allowed(const FString& eos, const FString& perm)
    {
        return (linked && pHasPerm) ? pHasPerm(eos, perm) : false;
    }
}
