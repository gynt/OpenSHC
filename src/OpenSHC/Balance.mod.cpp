#include "OpenSHC/Balance.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Balance {
namespace mod {

    shc::mod::Tunable<int> actual_effect("Balance.actual_effect", 0);

    shc::mod::Tunable<int> apple_farmer_func("Balance.apple_farmer_func", 0);

    shc::mod::Tunable<int> arabbow_building_melee("Balance.arabbow_building_melee", 0);

    shc::mod::Tunable<int> arabbow_rally_running("Balance.arabbow_rally_running", 0);

    shc::mod::Tunable<int> arabsword_building_melee("Balance.arabsword_building_melee", 0);

    shc::mod::Tunable<int> archer_building_melee("Balance.archer_building_melee", 0);

    shc::mod::Tunable<int> armourer_func("Balance.armourer_func", 0);

    shc::mod::Tunable<int> assassin_building_melee("Balance.assassin_building_melee", 0);

    shc::mod::Tunable<int> assassin_rally_running("Balance.assassin_rally_running", 0);

    shc::mod::Tunable<int> baker_func("Balance.baker_func", 0);

    shc::mod::Tunable<int> ballista_damage("Balance.ballista_damage", 0);

    shc::mod::Tunable<int> base_ranges_table("Balance.base_ranges_table", 0);

    shc::mod::Tunable<int> beer_1("Balance.beer_1", 0);

    shc::mod::Tunable<int> beer_2("Balance.beer_2", 0);

    shc::mod::Tunable<int> beer_3("Balance.beer_3", 0);

    shc::mod::Tunable<int> beer_coverage("Balance.beer_coverage", 0);

    shc::mod::Tunable<int> blacksmith_func("Balance.blacksmith_func", 0);

    shc::mod::Tunable<int> brewer_func("Balance.brewer_func", 0);

    shc::mod::Tunable<int> bribe("Balance.bribe", 0);

    shc::mod::Tunable<int> cat_collateral("Balance.cat_collateral", 0);

    shc::mod::Tunable<int> cat_primary("Balance.cat_primary", 0);

    shc::mod::Tunable<int> combat_bonus_memory("Balance.combat_bonus_memory", 0);

    shc::mod::Tunable<int> crossbow_building_melee("Balance.crossbow_building_melee", 0);

    shc::mod::Tunable<int> crowding_1("Balance.crowding_1", 0);

    shc::mod::Tunable<int> crowding_2("Balance.crowding_2", 0);

    shc::mod::Tunable<int> custom_blacksmith_code("Balance.custom_blacksmith_code", 0);

    shc::mod::Tunable<int> custom_fletcher_code("Balance.custom_fletcher_code", 0);

    shc::mod::Tunable<int> custom_poleturner_code("Balance.custom_poleturner_code", 0);

    shc::mod::Tunable<int> dairy_farmer_func("Balance.dairy_farmer_func", 0);

    shc::mod::Tunable<int> dog_threshold("Balance.dog_threshold", 0);

    shc::mod::Tunable<int> enemy_check("Balance.enemy_check", 0);

    shc::mod::Tunable<int> ff_1("Balance.ff_1", 0);

    shc::mod::Tunable<int> ff_2("Balance.ff_2", 0);

    shc::mod::Tunable<int> ff_3("Balance.ff_3", 0);

    shc::mod::Tunable<int> ff_coverage("Balance.ff_coverage", 0);

    shc::mod::Tunable<int> fire_damage_code("Balance.fire_damage_code", 0);

    shc::mod::Tunable<int> firethrower_building_melee("Balance.firethrower_building_melee", 0);

    shc::mod::Tunable<int> firethrower_rally_running("Balance.firethrower_rally_running", 0);

    shc::mod::Tunable<int> flagon_cap("Balance.flagon_cap", 0);

    shc::mod::Tunable<int> flagon_inn_display("Balance.flagon_inn_display", 0);

    shc::mod::Tunable<int> flagon_mul("Balance.flagon_mul", 0);

    shc::mod::Tunable<int> fletcher_func("Balance.fletcher_func", 0);

    shc::mod::Tunable<int> food_1("Balance.food_1", 0);

    shc::mod::Tunable<int> food_2("Balance.food_2", 0);

    shc::mod::Tunable<int> food_3("Balance.food_3", 0);

    shc::mod::Tunable<int> food_point("Balance.food_point", 0);

    shc::mod::Tunable<int> height_advantage("Balance.height_advantage", 0);

    shc::mod::Tunable<int> hops_farmer_func("Balance.hops_farmer_func", 0);

    shc::mod::Tunable<int> horsearcher_building_melee("Balance.horsearcher_building_melee", 0);

    shc::mod::Tunable<int> hunter_func("Balance.hunter_func", 0);

    shc::mod::Tunable<int> iron_subtract("Balance.iron_subtract", 0);

    shc::mod::Tunable<int> iron_wait("Balance.iron_wait", 0);

    shc::mod::Tunable<int> ironminer_func("Balance.ironminer_func", 0);

    shc::mod::Tunable<int> keep_menu("Balance.keep_menu", 0);

    shc::mod::Tunable<int> killing_pit_dmg("Balance.killing_pit_dmg", 0);

    shc::mod::Tunable<int> knight_building_melee("Balance.knight_building_melee", 0);

    shc::mod::Tunable<int> large_town_threshold("Balance.large_town_threshold", 0);

    shc::mod::Tunable<int> leather_per_cowess("Balance.leather_per_cowess", 0);

    shc::mod::Tunable<int> lord_building_melee("Balance.lord_building_melee", 0);

    shc::mod::Tunable<int> maceman_building_melee("Balance.maceman_building_melee", 0);

    shc::mod::Tunable<int> mango_primary("Balance.mango_primary", 0);

    shc::mod::Tunable<int> mangonel_damage("Balance.mangonel_damage", 0);

    shc::mod::Tunable<int> min_peasants("Balance.min_peasants", 0);

    shc::mod::Tunable<int> minimap_unit_size("Balance.minimap_unit_size", 0);

    shc::mod::Tunable<int> monk_building_melee("Balance.monk_building_melee", 0);

    shc::mod::Tunable<int> multi_reload_func("Balance.multi_reload_func", 0);

    shc::mod::Tunable<int> negative_troop_combat_bonus_visual("Balance.negative_troop_combat_bonus_visual", 0);

    shc::mod::Tunable<int> neutral_level_1("Balance.neutral_level_1", 0);

    shc::mod::Tunable<int> neutral_level_2("Balance.neutral_level_2", 0);

    shc::mod::Tunable<int> neutral_level_3("Balance.neutral_level_3", 0);

    shc::mod::Tunable<int> neutral_level_4("Balance.neutral_level_4", 0);

    shc::mod::Tunable<int> non_rax_unit_cost_func("Balance.non_rax_unit_cost_func", 0);

    shc::mod::Tunable<int> non_rax_unit_display_cost_func("Balance.non_rax_unit_display_cost_func", 0);

    shc::mod::Tunable<int> oneshot_threshold("Balance.oneshot_threshold", 0);

    shc::mod::Tunable<int> pikeman_building_melee("Balance.pikeman_building_melee", 0);

    shc::mod::Tunable<int> pitch_ditch_costaddr("Balance.pitch_ditch_costaddr", 0);

    shc::mod::Tunable<int> pitchman_func("Balance.pitchman_func", 0);

    shc::mod::Tunable<int> poleturner_func("Balance.poleturner_func", 0);

    shc::mod::Tunable<int> pop_gathering("Balance.pop_gathering", 0);

    shc::mod::Tunable<int> pop_report("Balance.pop_report", 0);

    shc::mod::Tunable<int> pop_reset_popularity_limit("Balance.pop_reset_popularity_limit", 0);

    shc::mod::Tunable<int> pop_reset_population_limit("Balance.pop_reset_population_limit", 0);

    shc::mod::Tunable<int> pop_reset_value("Balance.pop_reset_value", 0);

    shc::mod::Tunable<int> positive_troop_combat_bonus_visual("Balance.positive_troop_combat_bonus_visual", 0);

    shc::mod::Tunable<int> productivity("Balance.productivity", 0);

    shc::mod::Tunable<int> proj_archtype_table("Balance.proj_archtype_table", 0);

    shc::mod::Tunable<int> proj_velocity_table("Balance.proj_velocity_table", 0);

    shc::mod::Tunable<int> quarry_grunt_func("Balance.quarry_grunt_func", 0);

    shc::mod::Tunable<int> ram_damage("Balance.ram_damage", 0);

    shc::mod::Tunable<int> ram_target_kind("Balance.ram_target_kind", 0);

    shc::mod::Tunable<int> range_split1("Balance.range_split1", 0);

    shc::mod::Tunable<int> range_split10("Balance.range_split10", 0);

    shc::mod::Tunable<int> range_split11("Balance.range_split11", 0);

    shc::mod::Tunable<int> range_split12("Balance.range_split12", 0);

    shc::mod::Tunable<int> range_split2("Balance.range_split2", 0);

    shc::mod::Tunable<int> range_split3("Balance.range_split3", 0);

    shc::mod::Tunable<int> range_split4("Balance.range_split4", 0);

    shc::mod::Tunable<int> range_split5("Balance.range_split5", 0);

    shc::mod::Tunable<int> range_split6("Balance.range_split6", 0);

    shc::mod::Tunable<int> range_split7("Balance.range_split7", 0);

    shc::mod::Tunable<int> range_split8("Balance.range_split8", 0);

    shc::mod::Tunable<int> range_split9("Balance.range_split9", 0);

    shc::mod::Tunable<int> religion_1("Balance.religion_1", 0);

    shc::mod::Tunable<int> religion_2("Balance.religion_2", 0);

    shc::mod::Tunable<int> religion_3("Balance.religion_3", 0);

    shc::mod::Tunable<int> reload_amount("Balance.reload_amount", 0);

    shc::mod::Tunable<int> resting_factor("Balance.resting_factor", 0);

    shc::mod::Tunable<int> scan_range_arabbow_1("Balance.scan_range_arabbow_1", 0);

    shc::mod::Tunable<int> scan_range_arabbow_2("Balance.scan_range_arabbow_2", 0);

    shc::mod::Tunable<int> scan_range_archer("Balance.scan_range_archer", 0);

    shc::mod::Tunable<int> scan_range_fbal_1("Balance.scan_range_fbal_1", 0);

    shc::mod::Tunable<int> scan_range_fbal_2("Balance.scan_range_fbal_2", 0);

    shc::mod::Tunable<int> scan_range_firethrower_1("Balance.scan_range_firethrower_1", 0);

    shc::mod::Tunable<int> scan_range_horse_archer("Balance.scan_range_horse_archer", 0);

    shc::mod::Tunable<int> scan_range_mango("Balance.scan_range_mango", 0);

    shc::mod::Tunable<int> scan_range_slinger_1("Balance.scan_range_slinger_1", 0);

    shc::mod::Tunable<int> scan_range_slinger_2("Balance.scan_range_slinger_2", 0);

    shc::mod::Tunable<int> scan_range_slinger_3("Balance.scan_range_slinger_3", 0);

    shc::mod::Tunable<int> scan_range_towerbal_1("Balance.scan_range_towerbal_1", 0);

    shc::mod::Tunable<int> scan_range_towerbal_2("Balance.scan_range_towerbal_2", 0);

    shc::mod::Tunable<int> scan_range_xbow("Balance.scan_range_xbow", 0);

    shc::mod::Tunable<int> scan_range_xbow_2("Balance.scan_range_xbow_2", 0);

    shc::mod::Tunable<int> siege_initial_ammo("Balance.siege_initial_ammo", 0);

    shc::mod::Tunable<int> siege_projectile_func("Balance.siege_projectile_func", 0);

    shc::mod::Tunable<int> slave_building_melee("Balance.slave_building_melee", 0);

    shc::mod::Tunable<int> slinger_building_melee("Balance.slinger_building_melee", 0);

    shc::mod::Tunable<int> slinger_rally_running("Balance.slinger_rally_running", 0);

    shc::mod::Tunable<int> spearman_building_melee("Balance.spearman_building_melee", 0);

    shc::mod::Tunable<int> spearmen_run("Balance.spearmen_run", 0);

    shc::mod::Tunable<int> swordsman_building_melee("Balance.swordsman_building_melee", 0);

    shc::mod::Tunable<int> tanner_func("Balance.tanner_func", 0);

    shc::mod::Tunable<int> tax("Balance.tax", 0);

    shc::mod::Tunable<int> tax_popularity_offset("Balance.tax_popularity_offset", 0);

    shc::mod::Tunable<int> treb_collateral_penalty("Balance.treb_collateral_penalty", 0);

    shc::mod::Tunable<int> treb_primary("Balance.treb_primary", 0);

    shc::mod::Tunable<int> tunneller_building_melee("Balance.tunneller_building_melee", 0);

    shc::mod::Tunable<int> unit_gold_jumplist("Balance.unit_gold_jumplist", 0);

    shc::mod::Tunable<int> unit_power_levels("Balance.unit_power_levels", 0);

    shc::mod::Tunable<int> wheatfarmer_func("Balance.wheatfarmer_func", 0);

    shc::mod::Tunable<int> woodcutter_func("Balance.woodcutter_func", 0);

}
}
}
