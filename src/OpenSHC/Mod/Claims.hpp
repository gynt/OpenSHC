/**
  Claiming an event: a module saying the game must not also act on it.

  Three of the modules dispatch to handlers of their own and then need the game to leave the event
  alone - `chat` when a handler answered a message, `custom-hotkeys` when a key was bound to an
  action, `winProcHandler` when a handler dealt with a window message. In UCP3 this is the hard
  part of all three: the module has to find and suppress the game's own handler, which is why
  smooth-zoom's notes record that Custom Hotkeys keeps a handled wheel notch from the game so that
  its "wheel jumps through the keeps" does not fire.

  Here the engine asks. Each of these is published, and the engine then asks whether anything
  claimed it before it does its own part. A claim lasts for the one dispatch it was made in: it is
  cleared before each publish, so a module that claims a message has not claimed the next one.

  Three flags rather than one because the three events are dispatched from different places and
  can be in flight at once - a key pressed while a chat line arrives over the network - and one
  flag would have the key claim the message.
*/

#pragma once

namespace OpenSHC {
namespace Mod {

    enum ClaimKind {
        CK_CHAT = 0,     // a chat line a handler answered
        CK_INPUT = 1,    // a key or a wheel notch bound to an action
        CK_WINDOW = 2,   // a window message a handler dealt with
        CK_COUNT = 3
    };

    // Clears the claim before a dispatch, and asks after it. Both are a load and a store: this is
    // on the input path, which runs every frame.
    void beginClaimable(ClaimKind kind);
    bool wasClaimed(ClaimKind kind);

    // What a module calls, through `Chat.claimMessage`, `Input.claimEvent` and
    // `Window.claimMessage`. A claim made outside a dispatch is recorded and cleared unread,
    // which is the harmless reading of a module that claims something nobody asked about.
    void claim(ClaimKind kind);

}
}
