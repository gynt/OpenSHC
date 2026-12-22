#include "OpenSHC/AI/AI.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace AI {
namespace mod {

    shc::mod::Tunable<bool> behaviorAicOverrides("AI.behaviorAicOverrides", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleArabianArcher("AI.behaviorDefaultsInitialRoleArabianArcher", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleArabianSwordsman("AI.behaviorDefaultsInitialRoleArabianSwordsman", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleArcher("AI.behaviorDefaultsInitialRoleArcher", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleAssassin("AI.behaviorDefaultsInitialRoleAssassin", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleCrossbowman("AI.behaviorDefaultsInitialRoleCrossbowman", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleEngineer("AI.behaviorDefaultsInitialRoleEngineer", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleFireThrower("AI.behaviorDefaultsInitialRoleFireThrower", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleHorseArcher("AI.behaviorDefaultsInitialRoleHorseArcher", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleKnight("AI.behaviorDefaultsInitialRoleKnight", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleMaceman("AI.behaviorDefaultsInitialRoleMaceman", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRolePikeman("AI.behaviorDefaultsInitialRolePikeman", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleSlave("AI.behaviorDefaultsInitialRoleSlave", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleSlinger("AI.behaviorDefaultsInitialRoleSlinger", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleSpearman("AI.behaviorDefaultsInitialRoleSpearman", false);

    shc::mod::Tunable<bool> behaviorDefaultsInitialRoleSwordsman("AI.behaviorDefaultsInitialRoleSwordsman", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementArabianArcher("AI.behaviorDefaultsMovementArabianArcher", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementArabianSwordsman("AI.behaviorDefaultsMovementArabianSwordsman", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementArcher("AI.behaviorDefaultsMovementArcher", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementAssassin("AI.behaviorDefaultsMovementAssassin", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementCrossbowman("AI.behaviorDefaultsMovementCrossbowman", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementEngineer("AI.behaviorDefaultsMovementEngineer", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementFireThrower("AI.behaviorDefaultsMovementFireThrower", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementHorseArcher("AI.behaviorDefaultsMovementHorseArcher", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementKnight("AI.behaviorDefaultsMovementKnight", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementMaceman("AI.behaviorDefaultsMovementMaceman", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementPikeman("AI.behaviorDefaultsMovementPikeman", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementSlave("AI.behaviorDefaultsMovementSlave", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementSlinger("AI.behaviorDefaultsMovementSlinger", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementSpearman("AI.behaviorDefaultsMovementSpearman", false);

    shc::mod::Tunable<bool> behaviorDefaultsMovementSwordsman("AI.behaviorDefaultsMovementSwordsman", false);

    shc::mod::Tunable<bool> behaviorEnabled("AI.behaviorEnabled", false);

    shc::mod::Tunable<bool> enabled("AI.enabled", false);

    shc::mod::Tunable<bool> placesDecorations("AI.placesDecorations", false);

}
}
}
