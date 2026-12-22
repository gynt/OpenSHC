#include "OpenSHC/UI/Editor.mod.hpp"

// No STRONGHOLDCRUSADER marker: cmake/generate-openshc-sources.py puts
// marker-less files last in link order, after every global, so these
// definitions cannot run before the game's own initialisers.

namespace OpenSHC {
namespace UI {
namespace Editor {
namespace mod {

    shc::mod::HookPoint<void (const char* /*menu*/, ::OpenSHC::mod::ItemList&)> buildEditorMenu("UI.Editor.buildEditorMenu");

    shc::mod::StepPoint<const char* (int /*button*/)> editorTooltip("UI.Editor.editorTooltip");

    shc::mod::StepPoint<bool (void)> redrawEditorMenu("UI.Editor.redrawEditorMenu");

    shc::mod::StepPoint<int (int /*treeType*/, int /*brushSize*/)> treeGrowthStage("UI.Editor.treeGrowthStage");

}
}
}
}
