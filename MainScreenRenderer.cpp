//
// Created by kresi on 16.12.2025..
//

#include "MainScreenRenderer.h"
#include "RLPage2zputa2zSuma10.h"

void MainScreenRenderer::init(int screenW, int screenH)
{
    this->screenW = screenW;
    this->screenH = screenH;

    assetmanager.clearTextures();

    if (pages.empty()) {

        // initialize all controls

        auto title = S("Number up to 10");
        RLPageDo10Ptr pPtr = std::make_shared<RLPage2zputa2zSuma10>(title, r::Rectangle {0, 0, float(screenW), float(screenH)});
        addPage(title, pPtr);

    } else {
        for (auto &pPtr: pages) {
            pPtr->setPosition({0, 0, float(screenW), float(screenH)});
        }
    }
    r::SetGesturesEnabled(r::GESTURE_TAP|r::GESTURE_DOUBLETAP|r::GESTURE_SWIPE_RIGHT|r::GESTURE_SWIPE_LEFT|r::GESTURE_SWIPE_UP|r::GESTURE_SWIPE_DOWN);
}
