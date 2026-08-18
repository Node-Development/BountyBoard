#pragma once

#include "Ark/AsaApiUtilsMessagingManager.h"

#include "BountyBoard.h"

#include <optional>
#include <string>

namespace BountyBoard
{
    inline bool boardModReady{ false };
    inline bool boardMoaned{ false };

    struct BoardPopupStyle
    {
        bool Enabled{ true };
        bool Echo{ true };
        double Seconds{ 6.0 };
        double Scale{ 1.0 };
        Position Spot{ Position::Center };
        Position Align{ Position::Center };
        FLinearColor Backdrop{ 0.0f, 0.0f, 0.0f, 0.55f };
        FString Sender;

        static Position BoardSpot(const std::string& name, Position fallback)
        {
            if (name == "Left" || name == "left")
            return Position::Left;
        if (name == "Right" || name == "right")
            return Position::Right;
        if (name == "Center" || name == "center")
            return Position::Center;
        return fallback;
        }

        void Read(const nlohmann::json& root)
        {
            if (!root.contains("ApiUtilsMod") || !root["ApiUtilsMod"].is_object())
                return;

            const nlohmann::json& node = root["ApiUtilsMod"];

            Enabled = node.value("Enabled", Enabled);
            Echo = node.value("AlsoShowInChat", Echo);
            Seconds = node.value("MessageSeconds", Seconds);
            Scale = node.value("TextScale", Scale);
            Spot = BoardSpot(node.value("ScreenPosition", std::string("Center")), Spot);
            Align = BoardSpot(node.value("TextAlign", std::string("Center")), Align);

            if (node.contains("BackdropColor") && node["BackdropColor"].is_array()
                && node["BackdropColor"].size() >= 4)
            {
                const nlohmann::json& tint = node["BackdropColor"];
                Backdrop = FLinearColor(tint[0].get<float>(), tint[1].get<float>(),
                    tint[2].get<float>(), tint[3].get<float>());
            }
        }
    };

    inline BoardPopupStyle popupStyle;

    inline std::string BoardMapWord()
    {
        try
        {
            UWorld* w = AsaApi::GetApiUtils().GetWorld();
            if (w)
            {
                FString mn;
                w->GetMapName(&mn);
                return MapLabel(mn.ToStringUTF8());
            }
        }
        catch (const std::exception&)
        {
        }
        return std::string("");
    }

    inline FString BoardSender(const std::string& raw)
    {
        std::string out = raw;

        const std::string map = BoardMapWord();
        for (std::string::size_type at = out.find("{map}"); at != std::string::npos; at = out.find("{map}"))
            out.replace(at, 5, map);

        const std::string server = config.contains("Discord") && config["Discord"].is_object()
            ? config["Discord"].value("ServerName", std::string(""))
            : std::string("");
        for (std::string::size_type at = out.find("{server}"); at != std::string::npos; at = out.find("{server}"))
            out.replace(at, 8, server);

        return FString::FromStringUTF8(out);
    }

    inline FString BoardTint(FLinearColor c, const FString& msg)
    {
        const std::string opener = fmt::format(
            "<RichColor Color=\"{:.3f}, {:.3f}, {:.3f}, {:.3f}\">",
            c.R, c.G, c.B, c.A);

        const std::string plain = msg.ToStringUTF8();

        std::string out;
        std::string::size_type from = 0;

        for (;;)
        {
            std::string::size_type stop = plain.find('\n', from);
            const bool last = stop == std::string::npos;

            if (last)
                stop = plain.size();

            std::string one = plain.substr(from, stop - from);

            if (!one.empty() && one.back() == '\r')
                one.pop_back();

            if (!one.empty())
            {
                out.append(opener);
                out.append(one);
                out.append("</>");
            }

            if (last)
                break;

            out.append("\n");
            from = stop + 1;
        }

        return FString::FromStringUTF8(out);
    }

    class BoardPopupWriter : public AsaApiUtilsMessagingManager
    {
    public:
        std::optional<std::string> MeetsRequirementsToWork() override
        {
            return {};
        }

    protected:
        void SendServerMessage_Impl(AShooterPlayerController* pc, FLinearColor color, const FString& msg) override
        {
            if (!pc)
                return;

            if (boardModReady && popupStyle.Enabled)
            {
                SendNotificationPrettyToPlayer(pc, msg, popupStyle.Backdrop, color,
                    popupStyle.Scale, popupStyle.Seconds, popupStyle.Align, popupStyle.Spot, false);

                if (popupStyle.Echo)
                    BoardChatLine(pc, color, msg);
                return;
            }

            BoardChatLine(pc, color, msg);
        }

        void SendNotification_Impl(AShooterPlayerController* pc, FLinearColor color, float scale,
            float seconds, UTexture2D* icon, const FString& msg) override
        {
            if (!pc)
                return;

            const double useScale = scale > 0.0f ? static_cast<double>(scale) : popupStyle.Scale;
            const double useSeconds = seconds > 0.0f ? static_cast<double>(seconds) : popupStyle.Seconds;

            if (boardModReady && popupStyle.Enabled)
            {
                SendNotificationPrettyToPlayer(pc, msg, popupStyle.Backdrop, color,
                    useScale, useSeconds, popupStyle.Align, popupStyle.Spot, false);
                return;
            }

            pc->ClientServerNotification(&msg, color, static_cast<float>(useScale),
                static_cast<float>(useSeconds), icon, nullptr, 1);
        }

    private:
        void BoardChatLine(AShooterPlayerController* pc, FLinearColor color, const FString& msg)
        {
            if (popupStyle.Sender.IsEmpty())
            {
                static const FString serverTag = "Server";
                pc->ClientServerChatDirectMessage(&msg, color, false, &serverTag);
                return;
            }

            FPrimalChatMessage line;
            line.SenderName = popupStyle.Sender;
            line.Message = BoardTint(color, msg);
            line.UserId = pc->GetEOSId();
            pc->ClientChatMessage(line);
        }
    };

    inline void SetUpBoardPopups()
    {
        BoardPopupStyle fresh;
        fresh.Read(config);
        fresh.Sender = BoardSender(config.value("SenderName", std::string("")));
        popupStyle = fresh;

        try
        {
            boardModReady = AsaApiModUtils::GetSingleton() != nullptr;
        }
        catch (const std::exception&)
        {
            boardModReady = false;
        }

        try
        {
            AsaApi::GetApiUtils().SetMessagingManager<BoardPopupWriter>();
        }
        catch (const std::exception& error)
        {
            Log::GetLog()->warn("The ApiUtils mod would not take my bounty notices, so I am posting them the plain way. It told me: {}", error.what());
            return;
        }

        if (popupStyle.Enabled && !boardModReady && !boardMoaned)
        {
            boardMoaned = true;
            Log::GetLog()->warn("You turned on the ApiUtils mod for me but it is missing from this server. Bounty news stays as plain chat until the mod is installed or you set Enabled to false.");
        }

        if (isDebug)
            Log::GetLog()->info("Bounty pop ups through the ApiUtils mod are {}.", popupStyle.Enabled && boardModReady ? "on" : "off");
    }
}
