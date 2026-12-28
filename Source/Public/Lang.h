#pragma once

#include "json.hpp"

#include <map>
#include <string>
#include <fstream>
#include <iterator>

namespace BountyBoard::Lang
{
    inline std::map<std::string, std::string> g_table;

    inline const std::map<std::string, std::string>& Defaults()
    {
        static const std::map<std::string, std::string> d = {
            { "usage_bounty", "Here is how: {} <player> <points>. Their survivor name, their account name, their EOS id or #1 from your last list all work. Not sure? Type {} and I will look them up." },
            { "reload_ok", "I read the config again. Your new settings are live." },
            { "reload_fail", "I tried to reload the config but it did not work. Here is what broke: {}" },
            { "discord_off", "Discord is turned off in the config, so I have nothing to send." },
            { "test_sent", "I sent a test post. Go take a look at your Discord." },
            { "claim_broadcast", "{} just collected the {} point bounty on {}!" },
            { "claim_paid", "You got your mark! I paid you {} points." },
            { "no_permission", "You do not have permission to place a bounty right now." },
            { "min_bounty", "The smallest bounty is {} points." },
            { "max_bounty", "The biggest bounty is {} points." },
            { "target_not_found", "I could not find anyone called {}. Type {} to look a player up, or paste their EOS id." },
            { "target_offline_off", "I know who {} is, but they are offline and this server only lets you hunt someone who is on right now." },
            { "place_offline", "{} is offline at the moment. The price sits on their head until they come back." },
            { "guess_head", "Nobody here is called {}. The closest player I can see is {}." },
            { "guess_took", "You typed {}, and the closest player I could find was {}, so that is who I went with." },
            { "find_close", "Did you mean one of these?" },
            { "many_head", "More than one player looks like {}. Take your pick:" },
            { "pick_row", "{}. {} [{}]" },
            { "pick_row_alias", "{}. {}, playing as {} [{}]" },
            { "pick_how", "Type {} #1 to pick the first one, and add your points, like #1 {}." },
            { "pick_stale", "That list has gone stale. Look them up again with {}." },
            { "revenge_none", "Nobody has killed you lately, so I do not know who you want." },
            { "note_online", "online now" },
            { "note_seen", "last seen {}" },
            { "note_never", "I have never seen them in game" },
            { "ago_now", "just now" },
            { "ago_mins", "{} minutes ago" },
            { "ago_hours", "{} hours ago" },
            { "ago_days", "{} days ago" },
            { "who_head", "Here is who matches {}:" },
            { "who_online_head", "Players you can put a price on right now:" },
            { "who_none", "Nobody here matches {}. Check the spelling, or ask them for their EOS id." },
            { "who_more", "and {} more. Type a few letters to narrow it down." },
            { "adm_many", "More than one player looks like {}." },
            { "adm_many_row", "{}. {}" },
            { "adm_many_pick", "Run it again with the EOS id, or with #1 to take the first one on that list." },
            { "adm_read_as", "You gave me {} and the closest player I have is {}." },
            { "adm_also_saw", "Heads up, {} looked close too. Use an EOS id if I picked the wrong one." },
            { "target_no_id", "I could not read that player's id right now. Try again in a moment." },
            { "no_self", "You can not put a bounty on yourself." },
            { "not_enough_points", "You do not have enough points. This bounty costs {}." },
            { "charge_failed", "I could not take your points. Try again." },
            { "place_ok", "You placed a {} point bounty on {}. The pot is now {}." },
            { "target_warned", "Watch your back. There is a {} point bounty on you!" },
            { "place_broadcast", "{} placed a bounty on {}! The pot is now {}." },
            { "board_empty", "The board is empty right now. Be the first to place a bounty." },
            { "top_header", "Top bounties:" },
            { "top_row", "{}. {} for {} points ({} hunters)" },
            { "hunters_header", "Top bounty hunters:" },
            { "hunters_row", "{}. {} earned {} from {} kills" },
            { "hunters_empty", "No hunters yet. Go claim a bounty!" },
            { "mine_on_you", "There is a {} point bounty on you ({} hunters). Stay sharp." },
            { "mine_clear", "No bounty on your head right now. You are in the clear." },
            { "mine_placed", "You put {} on {}." },
            { "mine_none", "You have no bounties out right now." },
            { "most_wanted", "Most wanted: {} has a {} point bounty. Hunt them down!" },
            { "top_row_house", "{}. {} for {} points, put up by the server" },
            { "board_frozen", "The board is on hold right now, so I can not take new bounties. Ask your staff." },
            { "frozen_no_pay", "The board is on hold, so I am holding that pot until staff open it again." },
            { "lvl_unknown", "I do not know that player's level yet, and my rules say I should not guess. Try again once they have been online." },
            { "lvl_target_low", "They are only level {}. Nobody under level {} can be hunted here." },
            { "lvl_target_high", "They are level {}. Nobody over level {} can be hunted here." },
            { "lvl_placer_low", "You need to be level {} before you can put a bounty on anyone. You are {}." },
            { "lvl_gap", "You can only hunt players within {} levels of you, and they are {} below you." },
            { "lvl_claim_void", "You got {}, but the server protects them now, so there was no pot to pay. The points went back to whoever put it up." },
            { "adm_usage", "Here is how: {}" },
            { "adm_bad_flag", "I do not know the option {}, or you left its value off." },
            { "adm_bad_points", "Give me a whole number of points above zero." },
            { "adm_no_target", "I could not work out who {} is. Try their exact name while they are online, or their EOS id." },
            { "adm_no_bounty", "There is no open bounty on {} right now." },
            { "adm_on_hold", "The board is on hold. Run BountyBoard.Hold off first, or add --force." },
            { "adm_force_hint", "Add --force if you really want this one anyway." },
            { "adm_two_wallets", "Pick one. Either --house so the server pays, or --from <eos> so a player pays." },
            { "adm_house_off", "Server funded bounties are off in your config, so pass --from <eos> to charge a real player." },
            { "adm_from_broke", "{} does not have {} points, so I did not place anything." },
            { "adm_from_refused", "The shop would not take the points off {}, so I did not place anything." },
            { "adm_broadcast", "The server has put a price on {}. The pot is {} points. Go get them!" },
            { "adm_placed", "Done. {} points on {}. The pot is now {}." },
            { "adm_placed_house", "The server paid for that one, so no player was charged." },
            { "adm_replay", "I already handled the ticket {}, so I did nothing twice. Here is what I said the first time." },
            { "adm_removed", "I called off the bounty on {} and sent {} points back to the placers." },
            { "adm_removed_void", "I wiped the {} point bounty on {}. Nobody got anything back." },
            { "adm_board_empty", "Nothing on the board right now." },
            { "adm_list_head", "{} open bounties. Page {} of {}." },
            { "adm_list_row", "{}. {} [{}] {} points, level {}, {} funders" },
            { "adm_list_row_house", "{}. {} [{}] {} points, level {}, put up by the server" },
            { "adm_list_more", "{} more to go. Add --page {} to read the next lot." },
            { "adm_cut_short", "I stopped there so the answer would fit. Ask for fewer rows." },
            { "adm_info_head", "Bounty file on {} [{}]" },
            { "adm_info_level", "I have them at level {}." },
            { "adm_info_level_unknown", "I have never seen their level." },
            { "adm_info_open", "They can be hunted right now." },
            { "adm_info_shut", "They are off limits right now. {}" },
            { "adm_info_none", "There is no money on {} at the moment." },
            { "adm_info_pot", "The pot is {} points from {} players, and {} of that is server money." },
            { "adm_info_age", "It went up {} hours ago." },
            { "adm_info_ends", "It runs out in about {} hours." },
            { "adm_info_never", "It has no end date." },
            { "adm_info_why", "Reason given: {}" },
            { "adm_info_who", "Put up by {}." },
            { "adm_level_line", "{} is level {} and is {}." },
            { "adm_level_online", "online now" },
            { "adm_level_offline", "offline" },
            { "adm_level_blank", "I have never seen {} in game, so I have no level for them." },
            { "adm_hold_on", "The board is on hold. No new bounties and no payouts until you open it." },
            { "adm_hold_off", "The board is running again." },
            { "adm_hold_is_on", "The board is on hold right now." },
            { "adm_hold_is_off", "The board is running." },
            { "adm_wanted_sent", "I called the most wanted out to the server." },
            { "adm_export_note", "{} open bounties in this dump." },
            { "adm_export_big", "There are {} bounties and that is too much for one RCON answer. Use BountyBoard.List with --page instead." },
            { "adm_no_perm", "You do not have the staff node for that. Ask whoever runs your Permissions groups." },
            { "adm_list_far", "There are {} more on the other {} maps in your cluster." },
            { "adm_where_live", "{} is on {} right now." },
            { "adm_where_last", "{} was last seen on {} {}." },
            { "adm_where_stale", "That sighting is older than {} hours, so I will not name the map in public." },
            { "adm_where_lost", "No map in the cluster has seen {} yet, so I cannot say where they are." },
            { "adm_where_off", "Tracking is turned off in my config, so I am not keeping sightings." },
            { "top_header_far", "Top bounties across all {} maps:" },
            { "top_row_far", "{}. {} for {} points on {}" },
            { "top_row_far_house", "{}. {} for {} points on {}, put up by the server" },
            { "most_wanted_far", "Most wanted: {} has a {} point bounty over on {}. Go and get them!" },
            { "most_wanted_at", "Most wanted: {} has a {} point bounty and is {}. Go and get them!" },
            { "most_wanted_moved", "Most wanted: {} has a {} point bounty and just slipped over to {}. Go and get them!" },
            { "top_row_last", "{}. {} for {} points, last on {}" },
            { "trail_here", "right here on {}" },
            { "trail_live", "on {} right now" },
            { "trail_cold", "last seen on {} {}" },
            { "board_title", "Bounty Board" },
            { "board_line", "{} open bounties worth {} points across {} maps." },
            { "board_stamp", "Updated <t:{}:R>" },
            { "board_more_here", "and {} more" },
            { "board_quiet_head", "Quiet right now" },
            { "cl_me", "I am {} with the id {}, running {}." },
            { "cl_share_on", "I am sharing with the rest of the cluster through {}" },
            { "cl_share_off", "I am on my own. No shared cluster folder is set, so this map keeps its own board." },
            { "cl_speaker_me", "I am the one posting the cluster board to Discord." },
            { "cl_speaker_not", "Another map is posting the cluster board, so I stay quiet." },
            { "cl_alone", "No other maps are checking in right now." },
            { "cl_peers_head", "{} other maps are checking in:" },
            { "cl_peer_row", "{} [{}] has {} bounties worth {}, {} players on, heard from {} seconds ago" },
            { "cl_board_sent", "I sent the cluster board off to Discord." },
            { "cl_board_off", "I could not send the board. Check that Discord and Board are both turned on and that a webhook is filled in." },
            { "pane_title", "Bounty Board" },
            { "pane_pong", "Pong! The board and your screen are talking." },
            { "pane_ping", "Ping" },
            { "pane_sub", "{}, {} open bounties" },
            { "pane_sub_far", "Across {} maps" },
            { "pane_sub_empty", "Nothing on the board yet" },
            { "pane_prev", "<" },
            { "pane_next", ">" },
            { "pane_page_tail", ", page {} of {}" },
            { "pane_mine", "My bounties" },
            { "pane_back", "Back to the board" },
            { "pane_place", "Place a bounty" },
            { "pane_place_ask", "Type the player name, then a space, then how many points. A survivor name, an account name or an EOS id all work." },
            { "pan_on", "The in game window is switched on in your config." },
            { "pan_off", "The in game window is switched off in your config. Set Panel Enabled to true if you want it." },
            { "pan_wire_on", "I am listening for button presses from the mod." },
            { "pan_wire_off", "I am NOT listening for button presses. The hook did not take, so no button will ever reach me." },
            { "pan_mod_yes", "I can see the NordBots UI mod and it speaks version {}. We agree." },
            { "pan_mod_old", "I can see the NordBots UI mod but it speaks version {} and I speak {}. I will not send it anything until they match." },
            { "pan_mod_no", "I cannot see a mod singleton. That is fine on its own, because I read the version off a player's buff instead. The lines below are the ones that matter." },
            { "pan_row_yes", "{} is wearing the mod buff, so I can send them a window." },
            { "pan_row_no", "{} is NOT wearing the mod buff, so nothing I send will reach them." },
            { "pan_carry", "{} of the {} players online are wearing the mod buff." },
            { "pan_help", "Add a player name to send that one player a test window." },
            { "pan_need_online", "{} is offline, so there is nobody to send a window to." },
            { "pan_badge_yes", "{} is wearing the mod buff." },
            { "pan_badge_no", "{} is not wearing the mod buff, so the mod cannot draw anything I send." },
            { "pan_sent", "I sent a test window to {}. It has left the server, so anything from here is the mod's side." },
            { "pan_not_sent", "I tried to send a test window to {} and it did not go out. Turn General Debug on and look in ArkApi.log, I write down the reason there." },
            { "pan_no_era", "That player is wearing the mod buff, but nothing on the mod tells me which version it speaks, and Panel RequireHandshake is true, so I am holding the window back. Put an int called NB_ProtocolVersion set to {} on the mod buff, or set RequireHandshake to false." },
            { "pan_blind", "Nothing on the mod tells me which version it speaks, so I am sending anyway and letting the mod skip what it does not understand. Put an int called NB_ProtocolVersion set to {} on the mod buff to make this tidy." },
            { "pan_worn_head", "Here is every buff {} is wearing. The tag comes first, then the folder it came from." },
            { "pan_worn_row", "{}. tag [{}] from {}" },
            { "pan_worn_none", "{} is wearing no buffs at all, so the mod is not handing its buff out. Check BuffsToAdd on the mod singleton." },
            { "pan_worn_untagged", "no tag set" },
            { "pan_tag_hint", "I am looking for a buff tagged {}. If one of the rows above is the mod's buff under a different tag, either set Panel BuffTag to that tag or set the tag in the dev kit to match." },
            { "pan_path_hint", "I am looking for the mod at {}. The folder in the rows above is where the mod really lives, so point Panel SingletonPath at that same folder." },
            { "pane_pick_title", "Who did you mean?" },
            { "pane_pick_sub", "Tap the right player and I will put the price on them." },
            { "pane_mine_title", "My Bounties" },
            { "pane_on_you", "There is a {} point bounty on your head." },
            { "pane_clear", "Nobody is hunting you right now." },
            { "pane_top", "Top hunters" },
            { "pane_top_title", "Top Hunters" },
            { "pane_top_sub", "The hunters earning the most from the board" },
            { "pane_top_right", "{} from {} kills" },
            { "pane_head_pot", "{} points on {} heads" },
            { "pane_head_quiet", "No prices posted right now" },
            { "pane_you_tag", " (you)" },
            { "pane_view", "View" },
            { "pane_left_mins", "{} minutes" },
            { "pane_left_hours", "{} hours" },
            { "pane_left_days", "{} days" },
            { "pane_file_title", "Wanted: {}" },
            { "pane_file_sub", "Take them down and the whole pot is yours." },
            { "pane_file_you", "This one is you. Watch your back." },
            { "pane_file_gone", "That bounty is not on the board any more. Somebody may have just collected it." },
            { "pane_file_price", "Price on their head" },
            { "pane_file_where", "Where" },
            { "pane_file_nowhere", "No fresh sighting" },
            { "pane_file_level", "Level" },
            { "pane_file_map", "Posted on" },
            { "pane_file_backers", "Players who chipped in" },
            { "pane_file_yours", "Your share of the pot" },
            { "pane_file_reason", "Wanted for" },
            { "pane_file_ends", "Runs out in" },
            { "pane_file_add", "Raise the price" },
            { "pane_file_add_ask", "How many points do you want to add? You can type 500, 1k or 2.5k." }
        };
        return d;
    }

    inline void OverlayFile(const std::string& path)
    {
        std::ifstream f(path);
        if (!f.is_open()) return;
        try
        {
            nlohmann::json j;
            f >> j;
            if (j.is_object())
                for (auto it = j.begin(); it != j.end(); ++it)
                    if (it.value().is_string())
                        g_table[it.key()] = it.value().get<std::string>();
        }
        catch (...) {}
    }

    inline int TopUpFile(const std::string& path, const std::map<std::string, std::string>& want)
    {
        std::ifstream in(path);
        if (!in.is_open()) return 0;

        const std::string raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        in.close();

        nlohmann::ordered_json have;
        try { have = nlohmann::ordered_json::parse(raw); }
        catch (...) { return 0; }
        if (!have.is_object()) return 0;

        int added = 0;
        for (const auto& pair : want)
        {
            if (have.contains(pair.first)) continue;
            have[pair.first] = pair.second;
            ++added;
        }
        if (added == 0) return 0;

        std::ofstream bak(path + ".bak", std::ios::trunc);
        if (!bak.is_open()) return 0;
        bak << raw;
        bak.close();

        std::ofstream out(path, std::ios::trunc);
        if (!out.is_open()) return 0;
        out << have.dump(2) << "\n";
        return added;
    }

    inline void Load(const std::string& langCode, const std::string& langDir, bool topUp)
    {
        g_table = Defaults();

        if (topUp)
        {
            const int addedEn = TopUpFile(langDir + "/en.json", Defaults());
            if (addedEn > 0)
                Log::GetLog()->info("I added {} new lines to lang/{}.json. Nothing you wrote was touched, and the old file is saved as a .bak.", addedEn, "en");

            if (!langCode.empty() && langCode != "en")
            {
                const int addedOwn = TopUpFile(langDir + "/" + langCode + ".json", Defaults());
                if (addedOwn > 0)
                    Log::GetLog()->info("I added {} new lines to lang/{}.json. Nothing you wrote was touched, and the old file is saved as a .bak.", addedOwn, langCode);
            }
        }

        OverlayFile(langDir + "/en.json");
        if (!langCode.empty() && langCode != "en")
            OverlayFile(langDir + "/" + langCode + ".json");
    }

    inline std::string Get(const char* key)
    {
        auto it = g_table.find(key);
        return it != g_table.end() ? it->second : std::string(key);
    }

    template <typename T, typename... A>
    inline std::string Get(const char* key, T&& first, A&&... rest)
    {
        const std::string s = Get(key);
        try { return fmt::format(s, first, rest...); }
        catch (...) { return s; }
    }
}
