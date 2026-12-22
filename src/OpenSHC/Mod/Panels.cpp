#include "OpenSHC/Mod/Panels.hpp"

#include <string.h>

#include "shc/mod/registry.hpp"

#include "OpenSHC/Mod/ItemList.hpp"
#include "OpenSHC/Mod/TextOverrides.hpp"
#include "OpenSHC/UI/Panels.mod.hpp"

#include "OpenSHC/Text/TextAlignment.hpp"
#include "OpenSHC/UI/Enums/RoundedBoxEdgeRoundingLevel.hpp"
#include "OpenSHC/UI/Enums/BuildingsAndStatusMenuTabType.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"
#include "OpenSHC/UI/Enums/MenuViewType.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"

namespace OpenSHC {
namespace Mod {

    namespace {

        namespace Tabs = OpenSHC::UI::Enums;

        /* A panel's name, for a module to match on. Only the panels a module asks for are named:
         * a name is a promise that the thing behind it will stay the same, and the game has a
         * hundred tabs no module has ever wanted. An unnamed panel answers null, which a module
         * reads as "not mine" without having to know the difference. */
        struct PanelName {
            int tab;
            const char* name;
        };

        const PanelName PANEL_NAMES[] = {
            /* The recruiting buildings: smarter-recruits puts a stance selector and a rally
             * button on each. */
            { Tabs::BASMTT_BARRACKS_OR_MPMENU_MODEM, "Barracks" },
            { Tabs::BASMTT_MERCENARYPOST, "MercenaryPost" },
            { Tabs::BASMTT_ENGINEERSGUILD, "EngineersGuild" },
            { Tabs::BASMTT_TUNNELERSGUILD, "TunnelersGuild" },
            { Tabs::BASMTT_CATHEDRAL, "Cathedral" },
            /* automarket's toggle and gold reserve. The game calls the building a marketplace
             * and the panel "Market" is what UCP3's module called it, so both names answer. */
            { Tabs::BASMTT_MARKETPLACE, "Market" },
            { Tabs::BASMTT_MARKETPLACE_STONKS, "Market" },
            { Tabs::BASMTT_MARKETPLACE_FOOD, "Market" },
            { Tabs::BASMTT_MARKETPLACE_RESOURCE, "Market" },
            { Tabs::BASMTT_MARKETPLACE_WEAPONS, "Market" },
            { Tabs::BASMTT_MARKETPLACE_TRADE, "Market" },
            /* outpost-control's second page. */
            { Tabs::BASMTT_OUTPOST, "Outpost" },
            /* The rest are panels smarter-buildings offers a Repair button on, which is every
             * building that can be damaged and has no repair button of its own. */
            { Tabs::BASMTT_GRANARY_OR_MPMENU_TCPIP, "Granary" },
            { Tabs::BASMTT_STOCKPILE, "Stockpile" },
            { Tabs::BASMTT_ARMORY, "Armory" },
            { Tabs::BASMTT_KEEP_OR_MPMENU_IPX, "Keep" },
            { Tabs::BASMTT_STABLES, "Stables" },
            { Tabs::BASMTT_GATEHOUSE, "Gatehouse" },
            { Tabs::BASMTT_TOWER, "Tower" },
            { Tabs::BASMTT_QUARRY, "Quarry" },
            { Tabs::BASMTT_TUNNELENTRANCE, "TunnelEntrance" },
            { 0, 0 }
        };

        /* The modal dialogs a module adds to, by the game's own modal id. */
        const PanelName MODAL_NAMES[] = { { OpenSHC::UI::Enums::MMT_ALLIES, "AlliedLord" },
            { OpenSHC::UI::Enums::MMT_ALLIES_SEND_GOODS, "AlliedLord" }, { 0, 0 } };

        ::OpenSHC::mod::ItemList items;
        const char* builtFor = 0;

        /* Where a module's controls are drawn. The game's panel occupies the bottom strip of the
         * screen; a control's own x and y are relative to that strip's top left corner, so a
         * module placing a button at 20,20 puts it in the same place whatever the resolution. */
        int panelLeft()
        {
            return 0;
        }

        int panelTop()
        {
            /* The panel strip is the bottom 200 pixels, as the game's own items are laid out. */
            return DAT_ViewportRenderState.screenPixelHeight - 200;
        }

        /* A control's label: either one of the game's text slots, or a module's own string. The
         * framework interns module strings, so what arrives here is always a plain string. */
        const char* labelOf(const ::OpenSHC::mod::Item& item)
        {
            return item.label != 0 ? item.label : "";
        }

        void drawItem(const ::OpenSHC::mod::Item& item)
        {
            const int x = panelLeft() + item.x;
            const int y = panelTop() + item.y;
            const int right = x + (item.width > 0 ? item.width : 80);
            const int bottom = y + (item.height > 0 ? item.height : 16);

            switch (item.kind) {
            case ::OpenSHC::mod::IK_LABEL:
                DAT_TextManagerObject.renderTextToScreenNoBlend(labelOf(item), x, y,
                    OpenSHC::Text::TTA_LEFT, 0xFFFFFF, 0, 0);
                break;
            case ::OpenSHC::mod::IK_TOGGLE:
                /* A box that is filled when the toggle is on, and the label beside it. The game
                 * has no toggle of its own - its options are pictures - so this is the
                 * framework's, drawn out of the game's own primitives so that it sits in the
                 * panel rather than on top of it. */
                DAT_PencilRenderCore.drawBorderBox(x, y, x + 12, y + 12, 0x7BEF);
                if (item.value != 0) {
                    DAT_PencilRenderCore.drawColorBox(x + 3, y + 3, x + 9, y + 9, 0xFFFF);
                }
                DAT_TextManagerObject.renderTextToScreenNoBlend(labelOf(item), x + 18, y,
                    OpenSHC::Text::TTA_LEFT, 0xFFFFFF, 0, 0);
                break;
            case ::OpenSHC::mod::IK_NUMBER_BOX: {
                DAT_PencilRenderCore.drawBorderBox(x, y, right, bottom, 0x7BEF);
                char number[16];
                int value = item.value;
                int digits = 0;
                char reversed[16];
                if (value <= 0) {
                    reversed[digits++] = '0';
                }
                while (value > 0 && digits < 15) {
                    reversed[digits++] = (char)('0' + (value % 10));
                    value /= 10;
                }
                for (int i = 0; i < digits; ++i) {
                    number[i] = reversed[digits - 1 - i];
                }
                number[digits] = 0;
                DAT_TextManagerObject.renderTextToScreenNoBlend(
                    number, x + 4, y + 2, OpenSHC::Text::TTA_LEFT, 0xFFFFFF, 0, 0);
                DAT_TextManagerObject.renderTextToScreenNoBlend(labelOf(item), right + 6, y + 2,
                    OpenSHC::Text::TTA_LEFT, 0xFFFFFF, 0, 0);
                break;
            }
            case ::OpenSHC::mod::IK_PAGE:
                /* A page is not drawn: it is a module saying that its other controls belong to a
                 * page of its own, and the framework draws those only while that page is up. */
                break;
            default:
                /* Buttons, picture buttons, sliders, troop rows and portraits all draw as a
                 * bordered box with a label, which is what the game's own plain buttons are. A
                 * picture button draws its picture when the module gave one. */
                DAT_PencilRenderCore.drawBoxWithRoundedEdges(x, y, right, bottom,
                    OpenSHC::UI::Enums::RBERL_SLIGHT);
                DAT_TextManagerObject.renderTextToScreenNoBlend(labelOf(item),
                    x + (right - x) / 2, y + 2, OpenSHC::Text::TTA_CENTER, 0xFFFFFF, 0, 0);
                break;
            }
        }

        /* The engine's half of building a panel: the game drew it already. */
        void noPanelBody(const char*, ::OpenSHC::mod::ItemList&) {}

        bool withinItem(const ::OpenSHC::mod::Item& item, int x, int y)
        {
            const int left = panelLeft() + item.x;
            const int top = panelTop() + item.y;
            const int right = left + (item.width > 0 ? item.width : 80);
            const int bottom = top + (item.height > 0 ? item.height : 16);
            return x >= left && x < right && y >= top && y < bottom;
        }

    } // namespace

    const char* panelName()
    {
        /* A modal dialog is in front of the panel, so it answers first. */
        const int modal = DAT_MenuModalComposition1.activeModalDialogID;
        for (int m = 0; MODAL_NAMES[m].name != 0; ++m) {
            if (MODAL_NAMES[m].tab == modal) {
                return MODAL_NAMES[m].name;
            }
        }
        if (DAT_GameCore.currentMenuViewType != OpenSHC::UI::Enums::MVT_BUILDING_AND_STATUS_MENU) {
            return 0;
        }
        const int tab = DAT_GameCore.activeMenuTab.tabType;
        for (int i = 0; PANEL_NAMES[i].name != 0; ++i) {
            if (PANEL_NAMES[i].tab == tab) {
                return PANEL_NAMES[i].name;
            }
        }
        return 0;
    }

    void drawPanelControls()
    {
        if (!UI::mod::buildPanel.active()) {
            return;
        }
        const char* const name = panelName();
        if (name == 0) {
            builtFor = 0;
            return;
        }

        /* Rebuilt every time the panel is drawn, not cached by name: a module's controls depend
         * on the state they report - how many deliveries are standing, whether this building can
         * be repaired - and a cached list would show the player last frame's answer. The list is
         * a fixed array, so rebuilding it allocates nothing. */
        items = ::OpenSHC::mod::ItemList();
        /* An around point: each module that subscribed adds what it wants and then lets the next
         * one run. The engine's own part of building a panel is nothing - the game has already
         * drawn it - so the body is empty, and a module that does not continue keeps the panel
         * to itself, which is the one thing an around point lets it say. */
        UI::mod::buildPanel.invoke(&noPanelBody, name, items);
        builtFor = name;

        for (int i = 0; i < items.count(); ++i) {
            drawItem(items.at(i));
        }
    }

    bool handlePanelClick(int x, int y)
    {
        if (builtFor == 0 || items.count() == 0) {
            return false;
        }
        for (int i = items.count() - 1; i >= 0; --i) {
            ::OpenSHC::mod::Item& item = items.at(i);
            if (item.kind == ::OpenSHC::mod::IK_LABEL || item.kind == ::OpenSHC::mod::IK_PAGE) {
                continue; /* nothing to click */
            }
            if (!withinItem(item, x, y)) {
                continue;
            }
            /* A toggle flips before its module hears about it, so that the module is told the
             * value it is being asked to act on rather than the one it is replacing. */
            if (item.kind == ::OpenSHC::mod::IK_TOGGLE) {
                item.value = item.value != 0 ? 0 : 1;
            }
            if (item.callback != 0) {
                shc::mod::callCallback(item.callback, item.value);
            }
            return true;
        }
        return false;
    }

}
}
