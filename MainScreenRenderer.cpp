//
// Created by kresi on 16.12.2025..
//

#include "MainScreenRenderer.h"
#include "PageF01x02.h"

void MainScreenRenderer::initializePages()
{
    auto title = S("Number up to 10");
    RLPageDo10Ptr pPtr = std::make_shared<PageF01x02>(
        title, r::Rectangle{0, 0, float(screenW), float(screenH)});
    addPage(title, pPtr);
}
