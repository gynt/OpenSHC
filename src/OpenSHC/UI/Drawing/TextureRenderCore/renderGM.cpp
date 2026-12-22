#include "../TextureRenderCore.func.hpp"

#include "OpenSHC/IO/Graphics/GmImageType.hpp"
#include "OpenSHC/Mod/Pictures.hpp"

#include "OpenSHC/Globals/DAT_GMImageHeaders.hpp"
#include "OpenSHC/Globals/DAT_GMImageOffsets.hpp"
#include "OpenSHC/Globals/GMFirstPictureIndex.hpp"

namespace OpenSHC {
namespace UI {
    namespace Drawing {

        // FUNCTION: STRONGHOLDCRUSADER 0x00455300
        void TextureRenderCore::renderGM(eGM gmID, int imageID, int drawX, int drawY)
        {
            // A picture a module put in place of this one. The one place every interface picture
            // is drawn from, so the one place a substitution has to be consulted: map-png puts a
            // map's own picture on the lobby screen, and aiSwapper a character's portrait on his
            // panel. A substitution rather than an overwrite, so the game's own picture is still
            // there for everything that has not been told otherwise, and so unloading a module
            // puts the original back by forgetting rather than by restoring.
            {
                int withSheet = 0;
                int withPicture = 0;
                if (Mod::pictureSubstitution((int) gmID, imageID, &withSheet, &withPicture)) {
                    gmID = (eGM) withSheet;
                    imageID = withPicture;
                }
            }

            // imageID counts from 1 within the gm file
            int const imageIndex = GMFirstPictureIndex[gmID] + imageID - 1;
            ushort* const source = (ushort*)(this->gmProcessedImageData + DAT_GMImageOffsets[imageIndex]);
            OpenSHC::IO::Graphics::GmImageTypeInt const imageType = this->gmFileHeaderColorpaletteArray[gmID].ImageType;
            // One call per arm, as the original (one test with ||: quick_diff 1.0000 -> 0.6585)
            if (imageType == OpenSHC::IO::Graphics::GIT_InterfaceElement) {
                this->renderFunctionResponsibleForManyGameObjects(drawX, drawY,
                    DAT_GMImageHeaders.imh[imageIndex].width, DAT_GMImageHeaders.imh[imageIndex].height, source);
            } else if (imageType == OpenSHC::IO::Graphics::GIT_CompressedImage) {
                this->renderFunctionResponsibleForManyGameObjects(drawX, drawY,
                    DAT_GMImageHeaders.imh[imageIndex].width, DAT_GMImageHeaders.imh[imageIndex].height, source);
            } else if (imageType == OpenSHC::IO::Graphics::GIT_Animation) {
                this->renderUnitAnimation(drawX, drawY, DAT_GMImageHeaders.imh[imageIndex].width,
                    DAT_GMImageHeaders.imh[imageIndex].height, (byte*)source);
            }
        }

    }
}
}
