#include "OpenSHC/Game.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace Game {
namespace mod {

    shc::mod::StepPoint<bool (int /*playerID*/)> castleCrumblesOnDefeat("Game.castleCrumblesOnDefeat");

    shc::mod::Event<void ()> contentReady("Game.contentReady");

    shc::mod::Event<void (int /*week*/, int /*month*/, int /*year*/)> dayPassed("Game.dayPassed");

    shc::mod::Event<void ()> ended("Game.ended");

    shc::mod::Event<void (int /*performerUnitID*/)> fairArrived("Game.fairArrived");

    shc::mod::Event<void ()> frameBegan("Game.frameBegan");

    shc::mod::StepPoint<int (int /*side*/)> invasionOwner("Game.invasionOwner");

    shc::mod::Tunable<bool> mapSettings("Game.mapSettings", false);

    shc::mod::Event<void (int /*mission*/)> missionStarting("Game.missionStarting");

    shc::mod::Event<void ()> replayViewReady("Game.replayViewReady");

    shc::mod::Tunable<bool> runMapEventsInSkirmish("Game.runMapEventsInSkirmish", false);

    shc::mod::StepPoint<int (int /*unitType*/, int /*unitID*/)> speed("Game.speed");

    shc::mod::Event<void ()> started("Game.started");

    shc::mod::Event<void ()> startedFromMap("Game.startedFromMap");

    shc::mod::Event<void ()> tickEnded("Game.tickEnded");

}
}
}
