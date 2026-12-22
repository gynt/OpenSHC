#include "OpenSHC/Legacy.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Legacy {
namespace mod {

    shc::mod::Tunable<bool> ai_access("Legacy.ai_access", false);

    shc::mod::Tunable<bool> ai_addattack("Legacy.ai_addattack", false);

    shc::mod::Tunable<int> ai_addattackValue("Legacy.ai_addattackValue", 0);

    shc::mod::Tunable<bool> ai_assaultswitch("Legacy.ai_assaultswitch", false);

    shc::mod::Tunable<bool> ai_attacklimit("Legacy.ai_attacklimit", false);

    shc::mod::Tunable<int> ai_attacklimitValue("Legacy.ai_attacklimitValue", 0);

    shc::mod::Tunable<bool> ai_attacktarget("Legacy.ai_attacktarget", false);

    shc::mod::Tunable<bool> ai_attackwave("Legacy.ai_attackwave", false);

    shc::mod::Tunable<int> ai_attackwaveValue("Legacy.ai_attackwaveValue", 0);

    shc::mod::Tunable<bool> ai_buywood("Legacy.ai_buywood", false);

    shc::mod::Tunable<bool> ai_defense("Legacy.ai_defense", false);

    shc::mod::Tunable<bool> ai_demolish("Legacy.ai_demolish", false);

    shc::mod::Tunable<bool> ai_fix_crusader_archers_pitch("Legacy.ai_fix_crusader_archers_pitch", false);

    shc::mod::Tunable<bool> ai_fix_laddermen_with_enclosed_keep("Legacy.ai_fix_laddermen_with_enclosed_keep", false);

    shc::mod::Tunable<bool> ai_housing("Legacy.ai_housing", false);

    shc::mod::Tunable<bool> ai_nosleep("Legacy.ai_nosleep", false);

    shc::mod::Tunable<bool> ai_rebuild("Legacy.ai_rebuild", false);

    shc::mod::Tunable<bool> ai_recruitinterval("Legacy.ai_recruitinterval", false);

    shc::mod::Tunable<bool> ai_recruitstate_initialtimer("Legacy.ai_recruitstate_initialtimer", false);

    shc::mod::Tunable<int> ai_recruitstate_initialtimerValue("Legacy.ai_recruitstate_initialtimerValue", 0);

    shc::mod::Tunable<bool> ai_resources_rebuy("Legacy.ai_resources_rebuy", false);

    shc::mod::Tunable<bool> ai_tethers("Legacy.ai_tethers", false);

    shc::mod::Tunable<bool> ai_towerengines("Legacy.ai_towerengines", false);

    shc::mod::Tunable<bool> fix_apple_orchard_build_size("Legacy.fix_apple_orchard_build_size", false);

    shc::mod::Tunable<bool> o_armory_marketplace_weapon_order_fix("Legacy.o_armory_marketplace_weapon_order_fix", false);

    shc::mod::Tunable<bool> o_change_siege_engine_spawn_position_catapult("Legacy.o_change_siege_engine_spawn_position_catapult", false);

    shc::mod::Tunable<bool> o_default_multiplayer_speed("Legacy.o_default_multiplayer_speed", false);

    shc::mod::Tunable<int> o_default_multiplayer_speedValue("Legacy.o_default_multiplayer_speedValue", 0);

    shc::mod::Tunable<bool> o_disable_border_scrolling("Legacy.o_disable_border_scrolling", false);

    shc::mod::Tunable<bool> o_engineertent("Legacy.o_engineertent", false);

    shc::mod::Tunable<bool> o_fast_placing("Legacy.o_fast_placing", false);

    shc::mod::Tunable<bool> o_firecooldown("Legacy.o_firecooldown", false);

    shc::mod::Tunable<int> o_firecooldownValue("Legacy.o_firecooldownValue", 0);

    shc::mod::Tunable<bool> o_fix_baker_disappear("Legacy.o_fix_baker_disappear", false);

    shc::mod::Tunable<bool> o_fix_fletcher_bug("Legacy.o_fix_fletcher_bug", false);

    shc::mod::Tunable<bool> o_fix_ladderclimb("Legacy.o_fix_ladderclimb", false);

    shc::mod::Tunable<bool> o_fix_map_sending("Legacy.o_fix_map_sending", false);

    shc::mod::Tunable<bool> o_fix_moat_digging_unit_disappearing("Legacy.o_fix_moat_digging_unit_disappearing", false);

    shc::mod::Tunable<bool> o_fix_rapid_deletion_bug("Legacy.o_fix_rapid_deletion_bug", false);

    shc::mod::Tunable<bool> o_freetrader("Legacy.o_freetrader", false);

    shc::mod::Tunable<bool> o_gamespeed("Legacy.o_gamespeed", false);

    shc::mod::Tunable<bool> o_healer("Legacy.o_healer", false);

    shc::mod::Tunable<bool> o_increase_path_update_tick_rate("Legacy.o_increase_path_update_tick_rate", false);

    shc::mod::Tunable<bool> o_keys("Legacy.o_keys", false);

    shc::mod::Tunable<bool> o_moatvisibility("Legacy.o_moatvisibility", false);

    shc::mod::Tunable<bool> o_onlyai("Legacy.o_onlyai", false);

    shc::mod::Tunable<bool> o_override_identity_menu("Legacy.o_override_identity_menu", false);

    shc::mod::Tunable<bool> o_playercolor("Legacy.o_playercolor", false);

    shc::mod::Tunable<bool> o_responsivegates("Legacy.o_responsivegates", false);

    shc::mod::Tunable<bool> o_restore_arabian_engineer_speech("Legacy.o_restore_arabian_engineer_speech", false);

    shc::mod::Tunable<bool> o_seed_modification_possibility_title("Legacy.o_seed_modification_possibility_title", false);

    shc::mod::Tunable<bool> o_shfy("Legacy.o_shfy", false);

    shc::mod::Tunable<bool> o_stop_player_keep_rotation("Legacy.o_stop_player_keep_rotation", false);

    shc::mod::Tunable<bool> o_xtreme("Legacy.o_xtreme", false);

    shc::mod::Tunable<bool> u_arabwall("Legacy.u_arabwall", false);

    shc::mod::Tunable<bool> u_arabxbow("Legacy.u_arabxbow", false);

    shc::mod::Tunable<bool> u_fireballistafix("Legacy.u_fireballistafix", false);

    shc::mod::Tunable<bool> u_fix_applefarm_blocking("Legacy.u_fix_applefarm_blocking", false);

    shc::mod::Tunable<bool> u_fix_lord_animation_stuck_movement("Legacy.u_fix_lord_animation_stuck_movement", false);

    shc::mod::Tunable<bool> u_laddermen("Legacy.u_laddermen", false);

    shc::mod::Tunable<bool> u_priest_range_check("Legacy.u_priest_range_check", false);

    shc::mod::Tunable<bool> u_priest_range_restriction("Legacy.u_priest_range_restriction", false);

    shc::mod::Tunable<bool> u_spearmen("Legacy.u_spearmen", false);

    shc::mod::Tunable<bool> u_spearmen_run("Legacy.u_spearmen_run", false);

    shc::mod::Tunable<bool> u_tanner_fix("Legacy.u_tanner_fix", false);

}
}
}
