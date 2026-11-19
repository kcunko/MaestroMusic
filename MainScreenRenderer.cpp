//
// Created by kresi on 16.12.2025..
//

#include "MainScreenRenderer.h"
#include "PageMain.h"

void MainScreenRenderer::initializePages() {
    replacePages();

    auto pPtr = std::make_shared<PageMain>(
        r::Rectangle{0, 0, float(screenW), float(screenH)}
    );
    addPage(pPtr);
}

void MainScreenRenderer::handleGameCommand(CmdID command)
{
}


bool MainScreenRenderer::preDraw() {
    if (mainMenuRequested) {
        mainMenuRequested = false;
        initializePages();
    }

    return ScreenRenderer::preDraw();
}

void MainScreenRenderer::requestMainMenu() {
    mainMenuRequested = true;
}

void MainScreenRenderer::shutdown() {
    // Destroy page effects and textures while their managers/window still exist.
    replacePages();
}

void MainScreenRenderer::replacePages() {
    pages.clear();
    currentPage = 0;
    lastPage.reset();
    transitionPos = 0;
    transitionStep = 0;
    RecalcPageBullets();
}
