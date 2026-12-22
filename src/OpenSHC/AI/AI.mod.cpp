#include "OpenSHC/AI/AI.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace AI {
namespace mod {

    shc::mod::Tunable<bool> behaviorAicOverrides("AI.behaviorAicOverrides", false);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleArabianArcher("AI.behaviorDefaultsInitialRoleArabianArcher", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleArabianSwordsman("AI.behaviorDefaultsInitialRoleArabianSwordsman", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleArcher("AI.behaviorDefaultsInitialRoleArcher", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleAssassin("AI.behaviorDefaultsInitialRoleAssassin", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleCrossbowman("AI.behaviorDefaultsInitialRoleCrossbowman", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleEngineer("AI.behaviorDefaultsInitialRoleEngineer", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleFireThrower("AI.behaviorDefaultsInitialRoleFireThrower", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleHorseArcher("AI.behaviorDefaultsInitialRoleHorseArcher", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleKnight("AI.behaviorDefaultsInitialRoleKnight", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleMaceman("AI.behaviorDefaultsInitialRoleMaceman", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRolePikeman("AI.behaviorDefaultsInitialRolePikeman", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleSlave("AI.behaviorDefaultsInitialRoleSlave", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleSlinger("AI.behaviorDefaultsInitialRoleSlinger", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleSpearman("AI.behaviorDefaultsInitialRoleSpearman", 0);

    shc::mod::Tunable<int> behaviorDefaultsInitialRoleSwordsman("AI.behaviorDefaultsInitialRoleSwordsman", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementArabianArcher("AI.behaviorDefaultsMovementArabianArcher", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementArabianSwordsman("AI.behaviorDefaultsMovementArabianSwordsman", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementArcher("AI.behaviorDefaultsMovementArcher", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementAssassin("AI.behaviorDefaultsMovementAssassin", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementCrossbowman("AI.behaviorDefaultsMovementCrossbowman", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementEngineer("AI.behaviorDefaultsMovementEngineer", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementFireThrower("AI.behaviorDefaultsMovementFireThrower", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementHorseArcher("AI.behaviorDefaultsMovementHorseArcher", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementKnight("AI.behaviorDefaultsMovementKnight", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementMaceman("AI.behaviorDefaultsMovementMaceman", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementPikeman("AI.behaviorDefaultsMovementPikeman", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementSlave("AI.behaviorDefaultsMovementSlave", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementSlinger("AI.behaviorDefaultsMovementSlinger", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementSpearman("AI.behaviorDefaultsMovementSpearman", 0);

    shc::mod::Tunable<int> behaviorDefaultsMovementSwordsman("AI.behaviorDefaultsMovementSwordsman", 0);

    shc::mod::Tunable<bool> behaviorEnabled("AI.behaviorEnabled", false);

    shc::mod::Tunable<bool> enabled("AI.enabled", false);

    shc::mod::Tunable<bool> placesDecorations("AI.placesDecorations", false);

}
}
}
