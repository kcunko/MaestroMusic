//
// Created by kresi on 16.12.2025..
//

#include "MainScreenRenderer.h"
#include "PageMain.h"
#include "RLAudioPlaygroundPage.h"
#include "AudioRecording.h"

void MainScreenRenderer::initializePages() {
    replacePages();
    if (!instrumentLibrary) {
        std::filesystem::path root;
        try {
            root = audio::recordingDirectory().parent_path() / "Instruments";
        } catch (const std::exception&) {}
        instrumentLibrary = std::make_unique<audio::InstrumentLibrary>(std::move(root),
            std::filesystem::u8path(r::GetApplicationDirectory()) / "UprightPianoKW-small.7z");
    }

    auto pPtr = std::make_shared<PageMain>(
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this] { pendingPage = PageRequest::Playground; }, *instrumentLibrary
    );
    addPage(pPtr);
}

void MainScreenRenderer::initializePlayground() {
    replacePages();
    addPage(std::make_shared<RLAudioPlaygroundPage>(
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this] { pendingPage = PageRequest::MainMenu; }, *instrumentLibrary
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
    instrumentLibrary.reset();
}

void MainScreenRenderer::replacePages() {
    pages.clear();
    currentPage = 0;
    lastPage.reset();
    transitionPos = 0;
    transitionStep = 0;
    RecalcPageBullets();
}
