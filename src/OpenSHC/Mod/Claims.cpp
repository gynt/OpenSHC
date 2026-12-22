#include "OpenSHC/Mod/Claims.hpp"

#include "shc/mod/bind.hpp"

namespace {

/* What a module calls to say the game must not also act on the event being dispatched. Each
 * answers true, so that a module can write `return api["Chat.claimMessage"]()`. */
bool claimChat()
{
    OpenSHC::Mod::claim(OpenSHC::Mod::CK_CHAT);
    return true;
}

bool claimInput()
{
    OpenSHC::Mod::claim(OpenSHC::Mod::CK_INPUT);
    return true;
}

bool claimWindow()
{
    OpenSHC::Mod::claim(OpenSHC::Mod::CK_WINDOW);
    return true;
}

} // namespace

namespace OpenSHC {
namespace Mod {

    namespace {
        bool claimed[CK_COUNT] = { false, false, false };
    }

    void beginClaimable(ClaimKind kind) { claimed[kind] = false; }

    bool wasClaimed(ClaimKind kind) { return claimed[kind]; }

    void claim(ClaimKind kind) { claimed[kind] = true; }


    static shc::mod::Binding bClaimChat = shc::mod::bind("Chat.claimMessage", &claimChat);
    static shc::mod::Binding bClaimInput = shc::mod::bind("Input.claimEvent", &claimInput);
    static shc::mod::Binding bClaimWindow = shc::mod::bind("Window.claimMessage", &claimWindow);

}
}
