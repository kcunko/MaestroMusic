//
// Created by kresi on 16.12.2025..
//

#include "MainScreenRenderer.h"
#include "PageMainMenu.h"
#include "PagePlayGameStart.h"
#include "PageRunFormula.h"
#include "NetLink.h"

#include <sstream>

namespace {
std::vector<MathTask> configuredGameTasks(bool allowRemoteOptions = false)
{
    std::map<std::string, int> options;
    netlink.get_local_int_options(options);
    if (allowRemoteOptions && netlink.is_connected()) {
        std::string payload;
        if (netlink.get_data("game_options", "", payload)) {
            std::istringstream lines(payload);
            std::string line;
            while (std::getline(lines, line)) {
                const auto senderSeparator = line.find(':');
                if (senderSeparator != std::string::npos) {
                    options.clear();
                    line.erase(0, senderSeparator + 1);
                }
                const auto separator = line.find('=');
                if (separator == std::string::npos || separator == 0) continue;
                try {
                    options[line.substr(0, separator)] = std::stoi(line.substr(separator + 1));
                } catch (...) {
                }
            }
        }
    }
    const auto level = options.find("level");
    return generate_game_tasks(options, level == options.end() ? 0 : level->second);
}
}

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

    auto pPtr = std::make_shared<PageRunFormula>(
        "M01",
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this]() {
            requestMainMenu();
        }
    );
    pPtr->init();
    addPage(pPtr);

    pPtr = std::make_shared<PageRunFormula>(
        "M02",
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this]() {
            requestMainMenu();
        }
    );
    pPtr->init();
    addPage(pPtr);

    pPtr = std::make_shared<PageRunFormula>(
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

    auto pPtr = std::make_shared<PagePlayGameStart>(
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this](CmdID command) {
            handleGameCommand(command);
        },
        [this]() {
            requestMainMenu();
        }
    );
    addPage(pPtr);
}

void MainScreenRenderer::handleGameCommand(CmdID command)
{
    if (command == CMD_START_SOLO) {
        startSoloGame();
    } else if (command == CMD_START_MULTIPLAYER) {
        startMultiplayerGame(false);
    } else if (command == CMD_START_MULTIPLAYER_TEAMS) {
        startMultiplayerGame(true);
    }
}

void MainScreenRenderer::startSoloGame()
{
    auto tasks = configuredGameTasks();
    if (tasks.empty()) {
        const RLPagePtr page = getCurrentPage();
        if (page) page->addMessageBox(
            "Odaberite barem jedan zadatak za igru.",
            static_cast<float>(screenW) * 0.1f,
            static_cast<float>(screenH) * 0.15f,
            static_cast<float>(screenW) * 0.8f);
        return;
    }

    replacePages();
    auto game = std::make_shared<PageRunFormula>(
        std::move(tasks),
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this]() { requestMainMenu(); });
    game->init();
    addPage(game);
}

void MainScreenRenderer::startMultiplayerGame(bool bTeams)
{
    auto tasks = configuredGameTasks(true);
    if (tasks.empty()) {
        const RLPagePtr page = getCurrentPage();
        if (page) page->addMessageBox(
            "Konfiguracija zadataka nije dostupna na ovom uređaju.",
            static_cast<float>(screenW) * 0.1f,
            static_cast<float>(screenH) * 0.15f,
            static_cast<float>(screenW) * 0.8f);
        return;
    }

    (void)bTeams;
    replacePages();
    auto game = std::make_shared<PageRunFormula>(
        std::move(tasks),
        r::Rectangle{0, 0, float(screenW), float(screenH)},
        [this]() { requestMainMenu(); });
    game->init();
    addPage(game);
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
