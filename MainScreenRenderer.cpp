//
// Created by kresi on 16.12.2025..
//

#include "MainScreenRenderer.h"
#include "PageMainMenu.h"
#include "PagePracticeFormulas.h"

void MainScreenRenderer::initializePages() {
    replacePages();

    auto pPtr = std::make_shared<PageMainMenu>(
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this]() {
            initializePracticePages();
        },
        [this]() {
            initializeGamePage();
        }
    );
    addPage(pPtr);
}

void MainScreenRenderer::initializePracticePages() {
    replacePages();

    auto pPtr = std::make_shared<PagePracticeFormulas>(
        "M01",
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this]() {
            requestMainMenu();
        }
    );
    pPtr->init();
    addPage(pPtr);

    pPtr = std::make_shared<PagePracticeFormulas>(
        "M02",
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this]() {
            requestMainMenu();
        }
    );
    pPtr->init();
    addPage(pPtr);

    pPtr = std::make_shared<PagePracticeFormulas>(
        "M03",
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this]() {
            requestMainMenu();
        }
    );
    pPtr->init();
    addPage(pPtr);
}

void MainScreenRenderer::initializeGamePage() {
    replacePages();

    auto pPtr = std::make_shared<PagePracticeFormulas>(
        "M01",
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this]() {
            requestMainMenu();
        }
    );
    pPtr->init();
    addPage(pPtr);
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

void MainScreenRenderer::replacePages() {
    pages.clear();
    currentPage = 0;
    lastPage.reset();
    transitionPos = 0;
    transitionStep = 0;
    RecalcPageBullets();
}
