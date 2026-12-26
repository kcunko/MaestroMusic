#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <utility>

#include "RLPage.h"
#include "RLXMLControl.h"
#include "commands.h"
#include "project_info.h"
#include "template/rlcontrols/RLGridItem.h"
#include "RLInstrumentLibraryDialog.h"
#include "ScorePlaybackSettings.h"

class PageMain : public RLPage {
public:
    PageMain(r::Rectangle position, std::function<void()> openPlayground, audio::InstrumentLibrary& library)
        : RLPage("MainMenu", position), openPlayground(std::move(openPlayground)), library(library)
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
        menuGridPtr->addIconTextButton(
            1 - delta,
            "Playground.png",
            S("Playground"),
            std::make_shared<CMD>(CMD_PLAYGROUND, S("Playground"), "Playground.png")
        );
        menuGridPtr->addIconTextButton(
            2 - delta,
            "Scores.png",
            S("Scores"),
            std::make_shared<CMD>(CMD_SCORES, S("Scores"), "Scores.png")
        );
        menuGridPtr->addIconTextButton(
            3 - delta,
            "Theory.png",
            S("Theory"),
            std::make_shared<CMD>(CMD_THEORY, S("Theory"), "Theory.png")
        );
        menuGridPtr->addIconTextButton(
            4 - delta,
            "settings.png",
            S("Settings"),
            std::make_shared<CMD>(CMD_SETTINGS, S("Settings"), "settings.png")
        );
        addControl(menuGridPtr, RLPlacement::PL_HMIDDLE | RLPlacement::PL_VMIDDLE);

        const std::string statusBar = strprintf(R"(<div align="right" padding="5px" bgcolor="190,190,190"><text margin-bottom="1sc" font="comicbd.ttf" height="1.5sc" bgcolor="black" padding-left="0.5px">%s</text></div>)", APP_VERSION);
        statusBarPtr = std::make_shared<RLXMLControl>(statusBar);
        addControl(statusBarPtr, RLPlacement::PL_BOTTOM);

        panels = {{{titleBannerPtr, 1.18}, {messageTitleBannerPtr, 0.99},
            {menuGridPtr, 0.99}, {statusBarPtr, 0.99}}};
        recalcPositions();
        capturePanelHeights();
        openedAt = r::GetTime();
        updateAnimation();
    }

    ~PageMain() override
    {
        titleBannerPtr->releaseRenderResources();
        messageTitleBannerPtr->releaseRenderResources();
        statusBarPtr->releaseRenderResources();
    }

    void setPosition(r::Rectangle position) override
    {
        RLPage::setPosition(position);
        capturePanelHeights();
        updateAnimation();
    }

    CMDPtr processCommands() override
    {
        if (instrumentSettings) {
            if (instrumentSettings->update()) {
                removeControl(instrumentSettings, RLInstrumentLibraryDialog::placement);
                instrumentSettings.reset();
            }
            updateAnimation();
            return nullptr;
        }
        const auto command = menuGridPtr->processCommands();
        if (command && command->id == CMD_PLAYGROUND && !closing) {
            closing = true;
            closingAt = r::GetTime();
        }
        if (command && command->id == CMD_SETTINGS && !closing) {
            instrumentSettings = std::make_shared<RLInstrumentLibraryDialog>(library, scorePlayback::defaultPatch,
                scorePlayback::setDefaultPatch, [this](const std::string& id) {
                    return scorePlayback::countUsers(library.snapshot(), id);
                }, std::nullopt, RLInstrumentLibraryDialog::SavePatch{},
                RLInstrumentLibraryDialog::ArticulationSettings{scorePlayback::articulationPatch, scorePlayback::setArticulationPatch});
            addControl(instrumentSettings, RLInstrumentLibraryDialog::placement);
            setModalControl(instrumentSettings);
        }
        updateAnimation();
        return nullptr;
    }

private:
    struct Panel {
        RLBaseControlPtr control;
        double duration;
        float fullHeight = 0;
    };

    void capturePanelHeights()
    {
        for (auto& panel : panels) panel.fullHeight = panel.control->drawRectPtr->height;
    }

    void updateAnimation()
    {
        const auto now = r::GetTime();
        bool allClosed = closing;
        for (const auto& panel : panels) {
            const double elapsed = closing
                ? std::min(closingAt - openedAt, panel.duration) - (now - closingAt)
                : now - openedAt;
            // Same doubling per frame as the accelerated unfold, evaluated
            // against elapsed time so a click can reverse it in place.
            const double progress = std::clamp(elapsed, 0.0, panel.duration);
            const auto fps = std::max(1, syssettings.getInt("FPS"));
            const double fraction = (std::exp2(progress * fps) - 1) /
                (std::exp2(panel.duration * fps) - 1);
            auto& rectangle = *panel.control->drawRectPtr;
            rectangle.height = panel.fullHeight * static_cast<float>(fraction);
            allClosed &= progress == 0;
        }
        if (allClosed && !transitionRequested) {
            transitionRequested = true;
            openPlayground();
        }
    }

    std::function<void()> openPlayground;
    audio::InstrumentLibrary& library;
    std::shared_ptr<RLInstrumentLibraryDialog> instrumentSettings;
    RLXMLControlPtr titleBannerPtr;
    RLXMLControlPtr messageTitleBannerPtr;
    RLGridItemPtr menuGridPtr;
    RLXMLControlPtr statusBarPtr;
    std::array<Panel, 4> panels{};
    double openedAt = 0;
    double closingAt = 0;
    bool closing = false;
    bool transitionRequested = false;
};

typedef std::shared_ptr<PageMain> PageMainMenuPtr;
