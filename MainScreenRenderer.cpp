//
// Created by kresi on 16.12.2025..
//

#include "MainScreenRenderer.h"
#include "PageMain.h"
#include "RLAudioPlaygroundPage.h"

void MainScreenRenderer::initializePages() {
    replacePages();

    auto pPtr = std::make_shared<PageMain>(
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this] { pendingPage = PageRequest::Playground; }
    );
    addPage(pPtr);
}

void MainScreenRenderer::initializePlayground() {
    replacePages();
    addPage(std::make_shared<RLAudioPlaygroundPage>(
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this] { pendingPage = PageRequest::MainMenu; }
    ));
}

bool MainScreenRenderer::preDraw() {
    const auto request = pendingPage;
    pendingPage = PageRequest::None;
    if (request == PageRequest::MainMenu) initializePages();
    if (request == PageRequest::Playground) initializePlayground();
    return ScreenRenderer::preDraw();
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
