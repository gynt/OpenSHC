/**
  The command stream, as modules see it.

  Stronghold Crusader is lockstep: a command is scheduled for a tick and every machine executes
  the same commands in the same order on that tick. That property is what every careful UCP3
  module works to preserve - autosave goes through the game's save command, ally-deliveries
  through the stock commands, automarket through the trade command - and it is what recorder
  needs in order to record and replay a game at all.

  So the framework exposes the stream rather than asking modules to intercept input:

    Synchrony::mod::commandQueued     every command, as it is scheduled (an event: observing it
                                     is free and cannot change anything)
    Synchrony::mod::commandsForTick   where the commands for a tick come from (a step point: a
                                     replay answers it; returning `current` leaves the game's
                                     own local input and network)

  framework/modules/recorder/engine/points.md and framework/modules/protocol/engine/points.md
  are the two halves of this.
*/

#pragma once

namespace OpenSHC {
namespace mod {

    // A command as a module sees it: what kind, whose, and its payload, with no pointer into
    // engine state. `data` points at the command's own bytes and is valid only for the duration
    // of the dispatch, which is why the script runtime copies what it keeps.
    struct Command {
        int kind;
        int playerID;
        int tick;
        const unsigned char* data;
        int size;

        Command() : kind(0), playerID(0), tick(0), data(0), size(0) {}
    };

    // A read-only view of the commands scheduled for one tick. A replay hands one back; the
    // engine never takes ownership of it, so the module keeps its own storage alive for the
    // duration of the call - which is how `commandsForTick` avoids an allocation per tick.
    struct CommandList {
        const Command* commands;
        int count;

        CommandList() : commands(0), count(0) {}
        CommandList(const Command* first, int howMany) : commands(first), count(howMany) {}
    };

    // A module-to-module message, carried on the same stream so that it arrives on the same tick
    // on every machine. See protocol.
    struct Payload {
        const unsigned char* data;
        int size;

        Payload() : data(0), size(0) {}
        Payload(const unsigned char* bytes, int howMany) : data(bytes), size(howMany) {}
    };

}
}
