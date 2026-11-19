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

class PageMain : public RLPage {
public:
    PageMain(
        r::Rectangle position
    )
        : RLPage("MainMenu", position)
    {
        int delta = 0;
        int grid_x = 6;
        int grid_y = 1;

        const std::string titleBanner = strprintf(
            R"(<div align="center" bgcolor="0,0,0"><img name="%s" height="50sc"/><br/></div>)",
            APP_ICON
        );
        titleBannerPtr = std::make_shared<RLXMLControl>(titleBanner);
        addControl(titleBannerPtr, RLPlacement::PL_TOP);

        const std::string messageTitleBanner = strprintf(
            R"(<div align="center" padding="15px" bgcolor="205,255,205"><text font="comicbd.ttf" height="3.5sc" align="center">%s</text></div>)",
            S("MainMenuCaption").c_str()
        );
        messageTitleBannerPtr = std::make_shared<RLXMLControl>(messageTitleBanner);
        addControl(messageTitleBannerPtr, RLPlacement::PL_TOP);

        if (rl_global_params.window_size.x < rl_global_params.window_size.y) {
            delta = 1;
            grid_x = 2;
            grid_y = 2;
        }

        menuGridPtr = std::make_shared<RLGridItem>(grid_x, grid_y);
        menuGridPtr->setCellBordersVisible(false);
        practiceButtonPtr = menuGridPtr->addIconTextButton(
            1 - delta,
            "Playground.png",
            S("Playground"),
            std::make_shared<CMD>(CMD_PLAYGROUND, S("Playground"), "Playground.png")
        );
        gameButtonPtr = menuGridPtr->addIconTextButton(
            2 - delta,
            "Scores.png",
            S("Scores"),
            std::make_shared<CMD>(CMD_SCORES, S("Scores"), "Scores.png")
        );
        gameButtonPtr = menuGridPtr->addIconTextButton(
            3 - delta,
            "Theory.png",
            S("Theory"),
            std::make_shared<CMD>(CMD_THEORY, S("Theory"), "Theory.png")
        );
        gameButtonPtr = menuGridPtr->addIconTextButton(
            4 - delta,
            "Settings.png",
            S("Settings"),
            std::make_shared<CMD>(CMD_SETTINGS, S("Settings"), "Settings.png")
        );
        addControl(menuGridPtr, RLPlacement::PL_HMIDDLE | RLPlacement::PL_VMIDDLE);

        const std::string statusBar = strprintf(R"(<div align="right" padding="5px" bgcolor="190,190,190"><text margin-bottom="1sc" font="comicbd.ttf" height="1.5sc" bgcolor="black" padding-left="0.5px">%s</text></div>)", APP_VERSION);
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

        if (command->id == CMD_PLAYGROUND) {
        } else if (command->id == CMD_SCORES) {
        } else if (command->id == CMD_THEORY) {
        } else if (command->id == CMD_SETTINGS) {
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
            500,
            10.0f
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
    std::string practiceEffectId;
    std::string gameEffectId;
    bool navigationInProgress = false;
};

typedef std::shared_ptr<PageMain> PageMainMenuPtr;
