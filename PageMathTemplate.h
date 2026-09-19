//
// Created by kresi on 17.1.2026..
//

#pragma once

// ****************************************************************
// množenje dvoznamenkastih brojeva sa dvoznamenkastim

#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <string>

#include "RLFileListBrowser.h"
#include "project_info.h"

#include "RLXMLControl.h"
#include "RLGridBoard.h"
#include "RLPage.h"
#include "RLListBrowser.h"
#include "RLEffect.h"

#include "Settings.h"
#include "StringsManager.h"
#include "FileLoader.h"


class PageMathTemplate : public RLPage {
public:

    void set_random_numbers(bool animateChanges = false)
    {
        if (formula == "F001") {
            std::srand(static_cast<unsigned int>(std::time(nullptr)));
            int n1 = 0; while (n1 == 0) n1 = rand() % 10;
            int n2 = 10 - n1;
            int s1 = n1*n2;
            int z3 = 0; while (z3 == 0) z3 = rand() % 10;
            n1 += 10*z3;
            n2 += 10*z3;
            auto res = n1*n2;
            gridControlPtr->clear_grid_helper_messages();
            gridControlPtr->reset_helper_data();
            gridControlPtr->set_values(
                std::to_string(n1),
                std::to_string(n2),
                std::to_string(n1*n2),
                animateChanges
            );
            gridControlPtr->add_helper_data("", S("F001Help01"),"",1,1,1,1, 999);
            gridControlPtr->add_helper_data(
                strprintf("%02i", s1),
                S("F001Help02"),
                "",
                0,1,
                0,1,
                0
                );
        }
    }

    void init(const std::string& formula)
    {
        this->formula = formula;
        helpCmdPtr = std::make_shared<CMD>(CmdID::CMD_HELP_WITH_ANSWER, S("Help"), "help.png");
        resultCmdPtr = std::make_shared<CMD>(CmdID::CMD_SEND_RESULT, S("SendResult"), "SendResult.png");
        if (formula == "F001") {
            set_random_numbers();

            helpButtonPtr = gridControlPtr->addButton(7, SFILE("help","png"), "comicbd.ttf", S("Help"), helpCmdPtr, PL_VMIDDLE | PL_HMIDDLE, 0, {128, 128, 128, 0x50});
            helpButtonFlipEffectId = "flip-help-button-" +
                                      std::to_string(reinterpret_cast<std::uintptr_t>(helpButtonPtr.get()));
            resultButtonPtr = gridControlPtr->addButton(23, "SendResult.png", "comicbd.ttf", "", resultCmdPtr, PL_LEFT | PL_VMIDDLE, 3, {31, 128, 31, 0x50}, "3sc", "0px");
            resultButtonParams = *resultButtonPtr->paramsPtr;
            resultButtonPulsateEffectId = "pulsate-result-button-" +
                                          std::to_string(reinterpret_cast<std::uintptr_t>(resultButtonPtr.get()));
            resultFeedbackPulsateEffectId = "pulsate-result-feedback-" +
                                            std::to_string(reinterpret_cast<std::uintptr_t>(resultButtonPtr.get()));
        }
        recalcPositions();
    }

    PageMathTemplate(const std::string& name, r::Rectangle position) : RLPage(name, position) {

        const std::string& tbs = strprintf(
            R"(<div align="center" padding="10px" bgcolor="skyblue"><img name="%s" height="5sc"/><text font="comicbd.ttf" height="5sc" bgcolor="black" padding-left="15px">%s %s</text></div>)",
            APP_ICON, APP_NAME, APP_VERSION
            );
        titleBannerPtr = std::make_shared<RLXMLControl>(tbs);
        addControl(titleBannerPtr, RLPlacement::PL_TOP);

        const std::string& mbs = strprintf(
            R"(<div align="center" padding="15px" bgcolor="205,250,205"><text font="comicbd.ttf" height="4sc" align="center">%s</text></div>)",
            S("F001Title").c_str()
        );
        messageTitleBannerPtr = std::make_shared<RLXMLControl>(mbs);
        addControl(messageTitleBannerPtr, RLPlacement::PL_TOP);

        const std::string& mbs2 = strprintf(
            R"(<div align="center" margin="15px" padding="15px" bgcolor="235,250,225"><text font="comicbd.ttf" height="3sc" bullets="true" align="center">%s</text></div>)",
            S("F001Desc").c_str()
        );
        messageDescBannerPtr = std::make_shared<RLXMLControl>(mbs2);
        addControl(messageDescBannerPtr, RLPlacement::PL_TOP);

        const std::string& mbs3 = strprintf(
            R"(<div align="center" margin="15px" margin-top="0px" border="skyblue" padding="15px" bgcolor="255,225,225"><text font="comicbd.ttf" height="3sc" align="center">%s</text></div>)",
            S("F001Rule").c_str()
        );
        messageRuleBannerPtr = std::make_shared<RLXMLControl>(mbs3);
        addControl(messageRuleBannerPtr, RLPlacement::PL_TOP);

        gridControlPtr = std::make_shared<RLGridBoard>(GBL_OPERACIJE_NAD_DVA_BROJA);

        gridControlPtr->set_item_background_image("planck.png");
        addControl(gridControlPtr, RLPlacement::PL_HMIDDLE);

        const std::string& mbs4 = strprintf(R"(<div align="center" padding="15px" bgcolor="190,190,190"></div>)");
        statusBarPtr = std::make_shared<RLXMLControl>(mbs4);
        addControl(statusBarPtr, RLPlacement::PL_BOTTOM);

        recalcPositions();

        RLEffectPtr ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(titleBannerPtr->drawRectPtr, 1180);
        effectsmanager.add("unfoldtitle2nd", ePtr, std::bind(&PageMathTemplate::onEffectFinished, this, "unfoldtitle2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(messageTitleBannerPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmessagetitle2nd", ePtr, std::bind(&PageMathTemplate::onEffectFinished, this, "unfoldmessage2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(messageDescBannerPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmessagedesc2nd", ePtr, std::bind(&PageMathTemplate::onEffectFinished, this, "unfoldmessage2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(messageRuleBannerPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmessagerule2nd", ePtr, std::bind(&PageMathTemplate::onEffectFinished, this, "unfoldmessage2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(gridControlPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmath2nd", ePtr, std::bind(&PageMathTemplate::onEffectFinished, this, "unfoldmessage2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(statusBarPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldstatus2nd", ePtr, std::bind(&PageMathTemplate::onEffectFinished, this, "unfoldmessage2nd"));
    }

    void onEffectFinished(const std::string& ef)
    {
    }

    bool processCommands() override {
        CMDPtr cmd = gridControlPtr->processCommands();
        if (!cmd) return false;

        if (cmd->id == CmdID::CMD_HELP_WITH_ANSWER) {
            effectsmanager.effects.erase(helpButtonFlipEffectId);
            RLEffectPtr effect = std::make_shared<RLFlipAndRollEffect>(
                helpButtonPtr->getFlipAnglePtr(),
                helpButtonPtr->getFlipActivePtr(),
                1500,
                30.0f
            );
            effectsmanager.add(helpButtonFlipEffectId, effect, [](const std::string&) {});
            gridControlPtr->show_helper_for_result();
            return true;
        }
        if (cmd->id == CmdID::CMD_SEND_RESULT) {
            effectsmanager.effects.erase(resultButtonPulsateEffectId);
            RLEffectPtr effect = std::make_shared<RLPulsateEffect>(
                resultButtonPtr->getPulsateScalePtr(),
                resultButtonPtr->getPulsateActivePtr(),
                300,
                4.0f
            );
            effectsmanager.add(
                resultButtonPulsateEffectId,
                effect,
                [this](const std::string&) { showResultFeedback(); }
            );
            return true;
        }
        return false;
    }

protected:
    void showResultFeedback()
    {
        const bool isResultCorrect = gridControlPtr->is_result_correct();
        *resultButtonPtr->paramsPtr = resultButtonParams;
        resultButtonPtr->paramsPtr->type = DIT_IMAGE;
        resultButtonPtr->paramsPtr->image_resource_name =
            isResultCorrect ? "thick.png" : "x.png";
        resultButtonPtr->paramsPtr->cmdPtr.reset();
        resultButtonPtr->paramsPtr->bgcolor = std::make_shared<r::Color>(r::WHITE);
        resultButtonPtr->paramsPtr->border_thickness = 0;

        effectsmanager.effects.erase(resultFeedbackPulsateEffectId);
        RLEffectChainPtr effectChain = std::make_shared<RLEffectChain>();
        effectChain->add(std::make_shared<RLPulsateEffect>(
            resultButtonPtr->getPulsateScalePtr(),
            resultButtonPtr->getPulsateActivePtr(),
            2000,
            25.0f
        ));
        if (!isResultCorrect) {
            const RLDrawItemPtr resultItem = gridControlPtr->get_result_draw_item();
            effectChain->add(std::make_shared<RLPulsateEffect>(
                resultItem->getPulsateScalePtr(),
                resultItem->getPulsateActivePtr(),
                600,
                6.0f
            ));
        }
        effectsmanager.addChain(
            resultFeedbackPulsateEffectId,
            effectChain,
            [this, isResultCorrect](const std::string&) {
                *resultButtonPtr->paramsPtr = resultButtonParams;
                if (isResultCorrect) {
                    set_random_numbers(true);
                }
                resultButtonPtr->bRedraw = true;
            }
        );
    }

    RLXMLControlPtr titleBannerPtr;
    RLXMLControlPtr messageTitleBannerPtr;
    RLXMLControlPtr messageDescBannerPtr;
    RLXMLControlPtr messageRuleBannerPtr;
    RLGridBoardPtr gridControlPtr;
    RLXMLControlPtr statusBarPtr;

    CMDPtr helpCmdPtr, resultCmdPtr;
    RLDrawItemPtr helpButtonPtr;
    RLDrawItemPtr resultButtonPtr;
    RLDrawItemParams resultButtonParams;
    std::string helpButtonFlipEffectId;
    std::string resultButtonPulsateEffectId;
    std::string resultFeedbackPulsateEffectId;
    std::string formula;
};
