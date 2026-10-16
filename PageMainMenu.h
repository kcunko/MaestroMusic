#pragma once

#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>

#include "RLEffect.h"
#include "RLPage.h"
#include "RLXMLControl.h"
#include "commands.h"
#include "project_info.h"
#include "template/rlcontrols/RLGridItem.h"

class PageMainMenu : public RLPage {
public:
    PageMainMenu(
        r::Rectangle position,
        std::function<void()> openPractice,
        std::function<void()> openGame
    )
        : RLPage("MainMenu", position),
          openPractice(std::move(openPractice)),
          openGame(std::move(openGame))
    {
        if (!this->openPractice || !this->openGame) {
            throw std::invalid_argument("Main menu navigation callbacks must be provided.");
        }

        const std::string titleBanner = strprintf(
            R"(<div align="center" padding="10px" bgcolor="skyblue"><img name="%s" height="5sc"/><text font="comicbd.ttf" height="5sc" bgcolor="black" padding-left="15px">%s %s</text></div>)",
            APP_ICON,
            APP_NAME,
            APP_VERSION
        );
        titleBannerPtr = std::make_shared<RLXMLControl>(titleBanner);
        addControl(titleBannerPtr, RLPlacement::PL_TOP);

        const std::string messageTitleBanner = strprintf(
            R"(<div align="center" padding="15px" bgcolor="205,255,205"><text font="comicbd.ttf" height="4sc" align="center">%s</text></div>)",
            S("MainMenuTitle").c_str()
        );
        messageTitleBannerPtr = std::make_shared<RLXMLControl>(messageTitleBanner);
        addControl(messageTitleBannerPtr, RLPlacement::PL_TOP);

        menuGridPtr = std::make_shared<RLGridItem>(4, 1);
        menuGridPtr->setCellBordersVisible(false);
        practiceButtonPtr = menuGridPtr->addIconTextButton(
            1,
            "book.png",
            S("Practice"),
            std::make_shared<CMD>(CMD_OPEN_PRACTICE, S("Practice"), "book.png")
        );
        gameButtonPtr = menuGridPtr->addIconTextButton(
            2,
            "stopwatch.png",
            S("Game"),
            std::make_shared<CMD>(CMD_OPEN_GAME, S("Game"), "stopwatch.png")
        );
        addControl(menuGridPtr, RLPlacement::PL_HMIDDLE | RLPlacement::PL_VMIDDLE);

        const std::string statusBar = R"(<div align="center" padding="15px" bgcolor="190,190,190"></div>)";
        statusBarPtr = std::make_shared<RLXMLControl>(statusBar);
        addControl(statusBarPtr, RLPlacement::PL_BOTTOM);

        practiceEffectId = "flip-main-menu-practice-" +
                           std::to_string(reinterpret_cast<std::uintptr_t>(practiceButtonPtr.get()));
        gameEffectId = "flip-main-menu-game-" +
                       std::to_string(reinterpret_cast<std::uintptr_t>(gameButtonPtr.get()));

        recalcPositions();
        startEntranceEffects();
    }

    CMDPtr processCommands() override
    {
        const CMDPtr command = menuGridPtr->processCommands();
        if (!command || navigationInProgress) {
            return nullptr;
        }

        if (command->id == CMD_OPEN_PRACTICE) {
            startNavigation(practiceButtonPtr, practiceEffectId, openPractice);
        } else if (command->id == CMD_OPEN_GAME) {
            startNavigation(gameButtonPtr, gameEffectId, openGame);
        }

        return nullptr;
    }

private:
    void startEntranceEffects()
    {
        startUnfoldEffect("MainMenu-unfoldtitle2nd", titleBannerPtr->drawRectPtr, 1180);
        startUnfoldEffect(
            "MainMenu-unfoldmessagetitle2nd",
            messageTitleBannerPtr->drawRectPtr,
            990
        );
        startUnfoldEffect("MainMenu-unfoldmath2nd", menuGridPtr->drawRectPtr, 990);
        startUnfoldEffect("MainMenu-unfoldstatus2nd", statusBarPtr->drawRectPtr, 990);
    }

    void startUnfoldEffect(
        const std::string& effectId,
        const RectanglePtr& drawRectPtr,
        int durationMs
    )
    {
        effectsmanager.effects.erase(effectId);

        RLEffectPtr effect = std::make_shared<RLEffect>(ACCELERATED);
        effect->unfoldTop(drawRectPtr, durationMs);
        effectsmanager.add(effectId, effect, [](const std::string&) {});
    }

    void startNavigation(
        const RLDrawItemPtr& button,
        const std::string& effectId,
        const std::function<void()>& openPage
    )
    {
        navigationInProgress = true;
        effectsmanager.effects.erase(effectId);

        RLEffectPtr effect = std::make_shared<RLFlipAndRollEffect>(
            button->getFlipAnglePtr(),
            button->getFlipActivePtr(),
            1500,
            30.0f
        );
        effectsmanager.add(
            effectId,
            effect,
            [openPage](const std::string&) {
                openPage();
            }
        );
    }

    RLXMLControlPtr titleBannerPtr;
    RLXMLControlPtr messageTitleBannerPtr;
    RLGridItemPtr menuGridPtr;
    RLXMLControlPtr statusBarPtr;
    RLDrawItemPtr practiceButtonPtr;
    RLDrawItemPtr gameButtonPtr;
    std::function<void()> openPractice;
    std::function<void()> openGame;
    std::string practiceEffectId;
    std::string gameEffectId;
    bool navigationInProgress = false;
};

typedef std::shared_ptr<PageMainMenu> PageMainMenuPtr;
