//
// Created by kresi on 16.12.2025..
//

#include "MainScreenRenderer.h"
#include "PageMathTemplate.h"

void MainScreenRenderer::initializePages()
{
    auto pPtr = std::make_shared<PageMathTemplate>(
        "M01", r::Rectangle{0, 0, float(screenW), float(screenH)});
    pPtr->init();
    addPage(pPtr);

    pPtr = std::make_shared<PageMathTemplate>(
        "M02", r::Rectangle{0, 0, float(screenW), float(screenH)});
    pPtr->init();
    addPage(pPtr);

    pPtr = std::make_shared<PageMathTemplate>(
        "M03", r::Rectangle{0, 0, float(screenW), float(screenH)});
    pPtr->init();
    addPage(pPtr);

}
