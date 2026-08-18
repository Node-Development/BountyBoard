#pragma once

#include "BountyBoard.h"
#include "Game.h"
#include "Docket.h"

namespace BountyBoard::Sig
{
    inline constexpr const char* Die = "AShooterCharacter.Die(float,FDamageEvent&,AController*,AActor*)";
}

DECLARE_HOOK(AShooterCharacter_Die, bool, AShooterCharacter*, float, const FDamageEvent*, AController*, AActor*);

inline bool Hook_AShooterCharacter_Die(AShooterCharacter* self, float dmg, const FDamageEvent* ev,
    AController* killer, AActor* causer)
{
    try { BountyBoard::Game::OnDeath(self, killer); } catch (...) {}
    return AShooterCharacter_Die_original(self, dmg, ev, killer, causer);
}

namespace BountyBoard::Hooks
{
    inline void Set()
    {
        try { AsaApi::GetHooks().SetHook(Sig::Die, &Hook_AShooterCharacter_Die, &AShooterCharacter_Die_original); }
        catch (const std::exception& e)
        { Log::GetLog()->error("I could not hook the death event. Here is what broke: {}. Bounties can still be placed but I can not pay them out.", e.what()); }

        NordPanel::Wire();
    }

    inline void Remove()
    {
        try { AsaApi::GetHooks().DisableHook(Sig::Die, &Hook_AShooterCharacter_Die); } catch (...) {}
        NordPanel::Unwire();
    }
}
