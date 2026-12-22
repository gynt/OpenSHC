/**
  The framework's own game command.

  A module action that changes the game must run on the same tick on every machine. The game's
  commands cover the game's own buttons; a module that invents an action - a standing delivery, a
  message to its counterpart on another machine - needs one of its own, and this is it.

  Queued with `queueModCommand`, carried by Synchrony::Commands::ModCommand in command slot 8,
  and executed by `runModCommand` on the tick every machine agrees on.
*/

#pragma once

namespace OpenSHC {
namespace Mod {

    // How many bytes a module command carries. Fixed, because the game's command block is fixed:
    // a command is transmitted as a block of this size whatever it holds. Large enough for the
    // actions the modules have (the largest is a module-to-module message), small enough that
    // sending one costs no more than one of the game's own commands.
    enum { MOD_COMMAND_PAYLOAD = 256 };

    // What kind of module action a command carries.
    enum ModCommandKind {
        MCK_NONE = 0,
        MCK_SEND_GOODS = 1,     // ally-deliveries: goods from one player to another, minus a tax
        MCK_MODULE_MESSAGE = 2  // protocol: bytes for the same module on every machine
    };

    // The command being queued. Written by `queueModCommand` and read by the command function in
    // the same breath, exactly as the game's own commands use DAT_GameCommandParam0.
    extern int modCommandKind;
    extern unsigned char modCommandPayload[MOD_COMMAND_PAYLOAD];

    // Queue one. `payload` is copied; `size` beyond MOD_COMMAND_PAYLOAD is refused rather than
    // truncated, because half a message is worse than none. Answers whether it was queued.
    bool queueModCommand(int kind, const unsigned char* payload, int size);

    // Run one, on the tick every machine reached it. `playerID` is who sent it.
    void runModCommand(int kind, int playerID, const unsigned char* payload);

}
}
