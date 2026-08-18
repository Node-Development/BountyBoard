#pragma once

#include "API/ARK/Ark.h"

#include "json.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <ctime>
#include <string>
#include <vector>

namespace NordPanel
{
    struct Identity
    {
        const char* name{ "" };
        const char* cmd{ "" };
        const char* head{ "" };
        int era{ 2 };
        void (*onPing)(AShooterPlayerController*) { nullptr };
        void (*onHome)(AShooterPlayerController*) { nullptr };
        void (*onClick)(AShooterPlayerController*, const std::string&, const std::vector<std::string>&) { nullptr };
    };

    inline Identity me;

    inline constexpr const char* stockMastPath =
        "Blueprint'/NordBotsUI/NordBotsUI_Singleton.NordBotsUI_Singleton'";
    inline constexpr const char* stockBadgeTag = "NordBotsUIBuff";
    inline constexpr const char* stockBadgePath = "NordBotsUI/Buff_NordBotsUI";
    inline constexpr long long lookAgainSeconds = 30;

    inline nlohmann::json knobs = nlohmann::json::object();
    inline bool chatty = false;

    inline TWeakObjectPtr<AActor> mast;
    inline bool looked = false;
    inline bool live = false;
    inline bool wireOn = false;
    inline int modEra = 0;
    inline long long lookedAt = 0;
    inline bool moanedMissing = false;
    inline bool moanedOld = false;
    inline bool moanedNoEra = false;
    inline bool blind = false;
    inline bool moanedParcel = false;
    inline bool heardEcho = false;

    inline void Configure(const nlohmann::json& panelBlock, bool debugFlag)
    {
        knobs = panelBlock.is_object() ? panelBlock : nlohmann::json::object();
        chatty = debugFlag;
    }

    template <typename T>
    inline T Knob(const char* key, T fallback)
    {
        try
        {
            return knobs.contains(key) ? knobs[key].get<T>() : fallback;
        }
        catch (const std::exception&)
        {
            return fallback;
        }
    }

    inline std::string KnobText(const char* key, const char* fallback)
    {
        return knobs.contains(key) && knobs[key].is_string()
            ? knobs[key].get<std::string>() : std::string(fallback);
    }

    inline bool WantIt() { return Knob<bool>("Enabled", true); }
    inline std::string BadgeTag() { return KnobText("BuffTag", stockBadgeTag); }
    inline std::string BadgePath() { return KnobText("BuffPath", stockBadgePath); }
    inline std::string MastPath() { return KnobText("SingletonPath", stockMastPath); }
    inline bool NeedsShake() { return Knob<bool>("RequireHandshake", false); }

    inline int PerPage()
    {
        const int asked = Knob<int>("RowsPerPage", 8);
        return asked < 1 ? 1 : (std::min)(asked, 12);
    }

    inline int TopCount()
    {
        const int asked = Knob<int>("TopCount", 10);
        return asked < 1 ? 1 : (std::min)(asked, 12);
    }

    inline std::string PanelWire() { return std::string(me.head) + "Panel"; }
    inline std::string PingWire() { return std::string(me.head) + "Ping"; }
    inline std::string EchoWire() { return std::string(me.head) + "Got"; }

    inline long long Tick() { return static_cast<long long>(std::time(nullptr)); }

    inline std::string Lower(std::string s)
    {
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }

    inline std::vector<std::string> Split(const std::string& line)
    {
        std::vector<std::string> out;
        std::string cur;
        for (char c : line)
        {
            if (c == ' ' || c == '\t')
            {
                if (!cur.empty()) { out.push_back(cur); cur.clear(); }
            }
            else
            {
                cur += c;
            }
        }
        if (!cur.empty()) out.push_back(cur);
        return out;
    }

    inline std::string WhoIs(AShooterPlayerController* pc)
    {
        if (pc == nullptr)
            return std::string("Unknown");

        try
        {
            const std::string name = AsaApi::IApiUtils::GetCharacterName(pc).ToStringUTF8();
            return name.empty() ? std::string("Unknown") : name;
        }
        catch (const std::exception&)
        {
            return std::string("Unknown");
        }
    }

    inline std::string Spell(const FName& name)
    {
        FString out;
        name.ToString(out);
        return out.ToStringUTF8();
    }

    inline std::string CameFrom(UObjectBase* thing)
    {
        if (thing == nullptr)
            return "";

        std::string own = Spell(thing->NamePrivateField());

        UObject* outer = thing->OuterPrivateField();
        if (outer == nullptr)
            return own;

        return Spell(outer->NamePrivateField()) + "." + own;
    }

    inline std::string Money(long long amount)
    {
        std::string digits = std::to_string(amount);
        for (int at = static_cast<int>(digits.size()) - 3; at > 0; at -= 3)
            digits.insert(static_cast<std::size_t>(at), ",");
        return digits;
    }

    inline void Forget()
    {
        mast = TWeakObjectPtr<AActor>();
        looked = false;
        live = false;
        lookedAt = 0;
        modEra = 0;
    }

    inline AActor* Mast()
    {
        if (mast)
            return mast;

        UWorld* world = AsaApi::GetApiUtils().GetWorld();
        if (world == nullptr)
            return nullptr;

        UClass* shape = UVictoryCore::BPLoadClass(FString::FromStringUTF8(MastPath()));
        if (shape == nullptr)
            return nullptr;

        TArray<AActor*> standing;
        UGameplayStatics::GetAllActorsOfClass(world, shape, &standing);
        if (standing.Num() == 0)
            return nullptr;

        AActor* first = standing[0];
        if (first == nullptr)
            return nullptr;

        mast = GetWeakReference(first);
        return mast;
    }

    inline bool Live()
    {
        if (!WantIt())
            return false;

        if (live)
            return true;

        const long long now = Tick();
        if (looked && now - lookedAt < lookAgainSeconds)
            return false;

        looked = true;
        lookedAt = now;
        live = false;

        try
        {
            AActor* pole = Mast();
            if (pole == nullptr)
            {
                if (chatty && !moanedMissing)
                {
                    moanedMissing = true;
                    Log::GetLog()->info("There is no mod singleton at {}. That is fine on its own, since I read the version off a player's buff instead. Run the Panel diagnostic command if a window will not draw.", MastPath());
                }
                return false;
            }

            FProperty* era = pole->FindProperty(FName("NB_ProtocolVersion"));
            if (era == nullptr)
                return false;

            const int found = era->Get<int>(pole);
            modEra = found;

            if (found != me.era)
            {
                if (!moanedOld)
                {
                    moanedOld = true;
                    Log::GetLog()->warn("The NordBots UI mod on this server speaks version {} and I speak version {}. I am leaving the window switched off so nothing breaks. Update whichever one is behind.", found, me.era);
                }
                return false;
            }

            live = true;
        }
        catch (const std::exception& trouble)
        {
            live = false;
            if (!moanedMissing)
            {
                moanedMissing = true;
                Log::GetLog()->warn("I found the NordBots UI mod but could not read it, so I am leaving the window off. It told me: {}", trouble.what());
            }
        }

        return live;
    }

    inline APrimalBuff* Badge(AShooterPlayerController* pc)
    {
        if (pc == nullptr)
            return nullptr;

        AShooterCharacter* body = pc->GetPlayerCharacter();
        if (body == nullptr)
            return nullptr;

        TArray<APrimalBuff*> worn;
        body->GetBuffs(&worn);

        const std::string wantTag = Lower(BadgeTag());
        const std::string wantPath = Lower(BadgePath());

        std::string wantAsset = wantPath;
        const std::size_t slash = wantAsset.find_last_of('/');
        if (slash != std::string::npos)
            wantAsset = wantAsset.substr(slash + 1);

        APrimalBuff* byAsset = nullptr;
        APrimalBuff* byPath = nullptr;

        for (APrimalBuff* one : worn)
        {
            if (one == nullptr)
                continue;

            FString spelled;
            one->CustomTagField().ToString(spelled);

            if (!wantTag.empty() && Lower(spelled.ToStringUTF8()) == wantTag)
                return one;

            if (wantPath.empty())
                continue;

            const std::string from = Lower(CameFrom(one->ClassPrivateField()));

            std::string asset = from;
            const std::size_t dot = asset.find_last_of('.');
            if (dot != std::string::npos)
                asset = asset.substr(dot + 1);
            if (asset.size() > 2 && asset.compare(asset.size() - 2, 2, "_c") == 0)
                asset.resize(asset.size() - 2);

            if (byAsset == nullptr && !wantAsset.empty() && asset == wantAsset)
                byAsset = one;

            if (byPath == nullptr && from.find(wantPath) != std::string::npos)
                byPath = one;
        }

        return byAsset != nullptr ? byAsset : byPath;
    }

    struct Worn
    {
        std::string tag;
        std::string from;
    };

    inline std::vector<Worn> Wearing(AShooterPlayerController* pc)
    {
        std::vector<Worn> out;
        if (pc == nullptr)
            return out;

        AShooterCharacter* body = pc->GetPlayerCharacter();
        if (body == nullptr)
            return out;

        TArray<APrimalBuff*> worn;
        body->GetBuffs(&worn);

        for (APrimalBuff* one : worn)
        {
            if (one == nullptr)
                continue;

            Worn row;
            row.tag = Spell(one->CustomTagField());
            row.from = CameFrom(one->ClassPrivateField());
            out.push_back(row);
        }

        return out;
    }

    struct Envelope
    {
        static constexpr int head = 0x10;

        std::vector<unsigned char> block;
        UScriptStruct* shape{ nullptr };
        UFunction* fn{ nullptr };

        explicit Envelope(AShooterPlayerController* pc)
        {
            if (pc == nullptr)
                return;

            UClass* cls = pc->ClassPrivateField();
            if (cls == nullptr)
                return;

            UFunction* found = cls->FindFunctionByName(
                FName("ClientProcessNetExecCommandBP"), EIncludeSuperFlag::IncludeSuper);
            if (found == nullptr)
                return;

            UScriptStruct* inner = FindScriptStruct<FBPNetExecParams>();
            if (inner == nullptr)
                return;

            const int innerSize = inner->PropertiesSizeField();
            const int totalSize = found->PropertiesSizeField();
            if (innerSize <= 0 || totalSize != head + innerSize)
                return;

            block.assign(static_cast<std::size_t>(totalSize), 0);
            inner->InitializeStruct(block.data() + head, 1);
            shape = inner;
            fn = found;
        }

        ~Envelope()
        {
            if (shape != nullptr && !block.empty())
                shape->DestroyStruct(block.data() + head, 1);
        }

        Envelope(const Envelope&) = delete;
        Envelope& operator=(const Envelope&) = delete;

        bool Ready() const { return fn != nullptr && shape != nullptr && !block.empty(); }

        FBPNetExecParams* Inside()
        {
            return reinterpret_cast<FBPNetExecParams*>(block.data() + head);
        }

        void Address(AActor* forActor, const std::string& wireName)
        {
            *reinterpret_cast<AActor**>(block.data()) = forActor;
            *reinterpret_cast<FName*>(block.data() + 0x8) = FName(wireName.c_str());
        }
    };

    inline bool ShookHands(APrimalBuff* badge)
    {
        if (live)
            return true;

        if (badge == nullptr)
            return false;

        try
        {
            FProperty* era = badge->FindProperty(FName("NB_ProtocolVersion"));

            if (era != nullptr)
            {
                const int found = era->Get<int>(badge);
                modEra = found;

                if (found == me.era)
                {
                    live = true;
                    return true;
                }

                if (!moanedOld)
                {
                    moanedOld = true;
                    Log::GetLog()->warn("The NordBots UI mod on this server speaks version {} and I speak version {}. I am leaving the window switched off so nothing breaks. Update whichever one is behind.", found, me.era);
                }
                return false;
            }

            if (NeedsShake())
            {
                if (!moanedNoEra)
                {
                    moanedNoEra = true;
                    Log::GetLog()->warn("I found the mod's buff on a player, but nothing on the mod tells me which version it speaks, and Panel RequireHandshake is true, so I am holding the window back. Put an int called NB_ProtocolVersion set to {} on the mod's buff or its singleton, or set RequireHandshake to false.", me.era);
                }
                return false;
            }

            if (!moanedNoEra)
            {
                moanedNoEra = true;
                Log::GetLog()->warn("I cannot read a version number off the NordBots UI mod, so I am sending windows anyway and letting the mod skip anything it does not understand. Put an int called NB_ProtocolVersion set to {} on the mod's buff and this note goes away.", me.era);
            }

            blind = true;
            return true;
        }
        catch (const std::exception&)
        {
            return false;
        }
    }

    inline bool Ready(AShooterPlayerController* pc)
    {
        if (pc == nullptr || !WantIt())
            return false;

        Live();
        return ShookHands(Badge(pc));
    }

    inline bool Hand(AShooterPlayerController* pc, const std::string& payload)
    {
        if (pc == nullptr || !WantIt())
            return false;

        Live();

        try
        {
            APrimalBuff* badge = Badge(pc);
            if (badge == nullptr)
            {
                if (chatty)
                    Log::GetLog()->info("I had a window ready for {} but they are not wearing the mod's buff, so there was nothing to send it through. They may still be loading in, or the mod's buff is not tagged {}.",
                        WhoIs(pc), BadgeTag());
                return false;
            }

            if (!ShookHands(badge))
                return false;

            Envelope note(pc);
            if (!note.Ready())
            {
                if (!moanedParcel)
                {
                    moanedParcel = true;
                    Log::GetLog()->warn("I cannot build the little parcel a window travels in, so no window will reach a player. The game update likely moved the function or its shape, and I will not guess at memory. Chat commands still work fine.");
                }
                return false;
            }

            note.Address(badge, PanelWire());
            note.Inside()->StringParam1Field() = FString::FromStringUTF8(payload);
            pc->ProcessEvent(note.fn, note.block.data());

            if (chatty)
                Log::GetLog()->info("I pushed a window of {} characters at {} on {}, aimed at the buff {}. Anything after this is the mod's side of the fence.",
                    payload.size(), WhoIs(pc), PanelWire(), CameFrom(badge->ClassPrivateField()));

            return true;
        }
        catch (const std::exception& trouble)
        {
            if (chatty)
                Log::GetLog()->info("A panel would not go out to a player. {}", trouble.what());
            return false;
        }
    }

    struct Slip
    {
        std::string face;
        std::string under;
        std::string home;
        nlohmann::json rows = nlohmann::json::array();
        nlohmann::json keys = nlohmann::json::array();

        void Row(const std::string& left,
                 const std::string& right,
                 const char* tint = "white",
                 const std::string& buttonId = "",
                 const std::string& buttonText = "")
        {
            nlohmann::json one = { { "l", left }, { "r", right }, { "c", tint } };

            if (!buttonId.empty() && !buttonText.empty())
            {
                one["bid"] = buttonId;
                one["bt"] = buttonText;
            }

            rows.push_back(one);
        }

        void Key(const std::string& id, const std::string& label)
        {
            keys.push_back({ { "id", id }, { "t", label } });
        }

        void Ask(const std::string& id, const std::string& label, const std::string& prompt)
        {
            keys.push_back({ { "id", id }, { "t", label }, { "ask", prompt } });
        }

        std::string Out() const
        {
            nlohmann::json pane;
            pane["v"] = me.era;
            pane["panel"] = me.name;
            pane["cmd"] = me.cmd;
            pane["home"] = home;
            pane["title"] = face;
            pane["sub"] = under;
            pane["rows"] = rows;
            pane["buttons"] = keys;
            return pane.dump();
        }
    };

    inline void Route(AShooterPlayerController* pc, const std::string& wire, const std::string& payload)
    {
        if (pc == nullptr)
            return;

        if (chatty)
            Log::GetLog()->info("A button press reached me from {} on {} carrying [{}]. I can {} answer it.",
                WhoIs(pc), wire, payload, Ready(pc) ? "and will" : "not");

        if (Lower(wire) == Lower(EchoWire()))
        {
            if (!heardEcho)
            {
                heardEcho = true;
                Log::GetLog()->info("The mod on {}'s screen received my window and said so. The pipe works both ways. From here it is only the drawing left.", WhoIs(pc));
            }
            else if (chatty)
            {
                Log::GetLog()->info("{} received a window.", WhoIs(pc));
            }
            return;
        }

        if (!WantIt())
            return;

        if (Lower(wire) == Lower(PingWire()))
        {
            if (me.onPing) me.onPing(pc);
            return;
        }

        const std::vector<std::string> bits = Split(payload);
        if (bits.empty())
        {
            if (me.onHome) me.onHome(pc);
            return;
        }

        if (bits[0] == "ping")
        {
            if (me.onPing) me.onPing(pc);
            return;
        }

        if (bits[0] != me.name)
            return;

        const std::string id = bits.size() > 1 ? bits[1] : std::string();

        if (id == "ping")
        {
            if (me.onPing) me.onPing(pc);
            return;
        }

        if (me.onClick)
            me.onClick(pc, id, bits);
        else if (me.onHome)
            me.onHome(pc);
    }

    inline bool Ours(const FName& name, std::string& wireOut, std::string& payloadOut, const FBPNetExecParams* params)
    {
        FString spelled;
        name.ToString(spelled);

        const std::string tag = spelled.ToStringUTF8();
        if (tag.rfind(me.head, 0) != 0)
            return false;

        wireOut = tag;
        payloadOut.clear();

        if (params != nullptr)
        {
            FBPNetExecParams* loose = const_cast<FBPNetExecParams*>(params);
            payloadOut = loose->StringParam1Field().ToStringUTF8();
        }

        return true;
    }

    inline AShooterPlayerController* FindLive(const std::string& token)
    {
        if (token.empty())
            return nullptr;

        UWorld* world = AsaApi::GetApiUtils().GetWorld();
        if (world == nullptr)
            return nullptr;

        const std::string want = Lower(token);
        AShooterPlayerController* byName = nullptr;

        auto& list = world->PlayerControllerListField();
        for (TWeakObjectPtr<APlayerController> one : list)
        {
            auto* pc = static_cast<AShooterPlayerController*>(one.Get());
            if (pc == nullptr)
                continue;

            const std::string eos = AsaApi::GetApiUtils().GetEOSIDFromController(pc).ToStringUTF8();
            if (!eos.empty() && Lower(eos) == want)
                return pc;

            if (byName == nullptr)
            {
                const std::string name = Lower(WhoIs(pc));
                if (!name.empty() && name.find(want) != std::string::npos)
                    byName = pc;
            }
        }

        return byName;
    }

    inline std::vector<std::string> Report(AShooterPlayerController* target)
    {
        std::vector<std::string> out;

        out.push_back(WantIt()
            ? "The in game window is switched on in the config."
            : "The in game window is switched off in the config, so nothing will draw until Panel Enabled is true.");

        out.push_back(wireOn
            ? "I am listening for button presses from the mod."
            : "I am not listening for button presses, so clicks from the mod cannot reach me. The hook did not take at boot.");

        const bool open = Live();
        if (open)
            out.push_back("I can see the mod and it speaks version " + std::to_string(modEra) + ", which matches mine.");
        else if (modEra > 0 && modEra != me.era)
            out.push_back("The mod speaks version " + std::to_string(modEra) + " and I speak version " + std::to_string(me.era) + ", so the window stays off until one of us is updated.");
        else
            out.push_back("I have not seen the mod's singleton yet. That can be fine, since I also read the version off a player's buff.");

        if (target == nullptr)
        {
            out.push_back("Name a player after the command and I will check what they are wearing and try to send them a test window.");
            return out;
        }

        const std::string who = WhoIs(target);
        const bool wearing = Badge(target) != nullptr;

        out.push_back(wearing
            ? who + " is wearing the mod's buff, so I have a way to reach their screen."
            : who + " is not wearing the mod's buff, so I have no way to reach their screen. They may not have the mod installed, or it has not finished loading.");

        const std::vector<Worn> worn = Wearing(target);
        if (worn.empty())
        {
            out.push_back(who + " is not wearing any buffs at all right now.");
        }
        else
        {
            out.push_back("Here is every buff on " + who + ", with its tag and where it came from.");
            int at = 1;
            for (const Worn& row : worn)
            {
                if (at > 15)
                    break;
                const std::string tag = row.tag.empty() || row.tag == "None" ? std::string("[no tag set]") : row.tag;
                out.push_back(std::to_string(at) + ". tag " + tag + " from " + row.from);
                ++at;
            }
        }

        if (!wearing)
        {
            out.push_back("I look for the tag " + BadgeTag() + " first, then for a buff from " + BadgePath() + ".");
            out.push_back("I look for the singleton at " + MastPath() + ".");
        }

        const bool canSend = Ready(target);
        if (wearing && !canSend)
            out.push_back("They wear the buff but the handshake failed, so I am not sending. I want version " + std::to_string(me.era) + ".");

        if (canSend && blind)
            out.push_back("I could not read a version number anywhere, so I am sending anyway and trusting the mod to skip what it does not know.");

        if (canSend && me.onPing != nullptr)
        {
            me.onPing(target);
            out.push_back("I just tried to push a small test window at " + who + ". If nothing drew on their screen, the mod side is the half to look at.");
        }

        return out;
    }
}

DECLARE_HOOK(AActor_ServerHandleNetExecCommand, bool,
    AActor*, APlayerController*, FName, FBPNetExecParams*);
DECLARE_HOOK(APrimalPlayerController_ServerProcessNetExecCommand_Implementation, void,
    APrimalPlayerController*, AActor*, FName, FBPNetExecParams*);

inline bool Hook_AActor_ServerHandleNetExecCommand(
    AActor* self, APlayerController* fromPC, FName commandName, FBPNetExecParams* execParams)
{
    std::string wire;
    std::string payload;
    bool mine = false;

    if (fromPC != nullptr)
    {
        try { mine = NordPanel::Ours(commandName, wire, payload, execParams); }
        catch (...) { mine = false; }
    }

    const bool handled = AActor_ServerHandleNetExecCommand_original(
        self, fromPC, commandName, execParams);

    if (!mine || fromPC == nullptr)
        return handled;

    try
    {
        NordPanel::Route(static_cast<AShooterPlayerController*>(fromPC), wire, payload);
    }
    catch (...)
    {
    }

    return handled;
}

inline void Hook_APrimalPlayerController_ServerProcessNetExecCommand_Implementation(
    APrimalPlayerController* self, AActor* forActor, FName commandName, FBPNetExecParams* execParams)
{
    std::string wire;
    std::string payload;
    bool mine = false;

    if (self != nullptr)
    {
        try { mine = NordPanel::Ours(commandName, wire, payload, execParams); }
        catch (...) { mine = false; }
    }

    APrimalPlayerController_ServerProcessNetExecCommand_Implementation_original(
        self, forActor, commandName, execParams);

    if (!mine || self == nullptr)
        return;

    try
    {
        NordPanel::Route(static_cast<AShooterPlayerController*>(self), wire, payload);
    }
    catch (...)
    {
    }
}

namespace NordPanel
{
    inline constexpr const char* actorDoorSig =
        "AActor.ServerHandleNetExecCommand(APlayerController*,FName,FBPNetExecParams&)";
    inline constexpr const char* pcDoorSig =
        "APrimalPlayerController.ServerProcessNetExecCommand_Implementation(AActor*,FName,FBPNetExecParams)";

    inline int wiredDoor = 0;

    inline void Wire()
    {
        wireOn = false;
        wiredDoor = 0;

        try
        {
            if (AsaApi::GetHooks().SetHook(actorDoorSig,
                &Hook_AActor_ServerHandleNetExecCommand,
                &AActor_ServerHandleNetExecCommand_original))
            {
                wireOn = true;
                wiredDoor = 1;
                if (chatty)
                    Log::GetLog()->info("I am listening for mod button presses at {}.", actorDoorSig);
                return;
            }
        }
        catch (const std::exception&)
        {
        }

        try
        {
            if (AsaApi::GetHooks().SetHook(pcDoorSig,
                &Hook_APrimalPlayerController_ServerProcessNetExecCommand_Implementation,
                &APrimalPlayerController_ServerProcessNetExecCommand_Implementation_original))
            {
                wireOn = true;
                wiredDoor = 2;
                if (chatty)
                    Log::GetLog()->info("I am listening for mod button presses at {}.", pcDoorSig);
                return;
            }
        }
        catch (const std::exception&)
        {
        }

        Log::GetLog()->warn("The game would not let me listen for button presses from the NordBots UI mod at either place I know, so the in game window will not answer. Chat commands are unaffected. A game update most likely moved things again, and a plugin update from NordBots.cc will bring the window back.");
    }

    inline void Unwire()
    {
        wireOn = false;

        if (wiredDoor == 1)
        {
            try
            {
                AsaApi::GetHooks().DisableHook(actorDoorSig,
                    &Hook_AActor_ServerHandleNetExecCommand);
            }
            catch (...) {}
        }

        if (wiredDoor == 2)
        {
            try
            {
                AsaApi::GetHooks().DisableHook(pcDoorSig,
                    &Hook_APrimalPlayerController_ServerProcessNetExecCommand_Implementation);
            }
            catch (...) {}
        }

        wiredDoor = 0;
    }
}
