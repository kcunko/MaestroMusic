//
// Created by kresi on 17.1.2026..
//

#pragma once

#include <string>

#include "RLFileListBrowser.h"
#include "project_info.h"

#include "RLXMLControl.h"
#include "RLMathBoard.h"
#include "RLPage.h"
#include "RLListBrowser.h"
#include "RLEffect.h"

#include "Settings.h"
#include "StringsManager.h"
#include "FileLoader.h"


class RLPageDo10 : public RLPage{

public:
    RLPageDo10(const std::string& name, r::Rectangle position) : RLPage(name, position) {

        const std::string& tbs = strprintf(
            R"(<div align="center" padding="10px" bgcolor="skyblue"><img name="%s" height="80"/><text font="comicbd.ttf" height="70" bgcolor="black" padding-left="15px">%s %s</text></div>)",
            APP_ICON, APP_NAME, APP_VERSION
            );
        titleBannerPtr = std::make_shared<RLXMLControl>(tbs);
        addControl(titleBannerPtr, RLPlacement::PL_TOP);

        const std::string& mbs = strprintf(
            R"(<div align="center" padding="15px" bgcolor="205,250,205"><text font="comicbd.ttf" height="80" align="center">%s</text></div>)",
            S("MultiplyAround10Title").c_str()
        );
        messageTitleBannerPtr = std::make_shared<RLXMLControl>(mbs);
        addControl(messageTitleBannerPtr, RLPlacement::PL_TOP);

        const std::string& mbs2 = strprintf(
            R"(<div align="center" padding="25px" bgcolor="235,250,225"><text font="comicbd.ttf" height="40" align="center">%s</text></div>)",
            S("MultiplyAround10Desc").c_str()
        );
        messageDescBannerPtr = std::make_shared<RLXMLControl>(mbs2);
        addControl(messageDescBannerPtr, RLPlacement::PL_TOP);

        const std::string& mbs3 = strprintf(
            R"(<div align="center" padding="25px" bgcolor="242,224,211"></div>)"
        );
        mathControlPtr = std::make_shared<RLMathBoard>(mbs3);
        addControl(mathControlPtr, RLPlacement::PL_MIDDLE);

        const std::string& mbs4 = strprintf(R"(<div align="center" padding="25px" bgcolor="190,190,190"></div>)");
        statusBarPtr = std::make_shared<RLMathBoard>(mbs4);
        addControl(statusBarPtr, RLPlacement::PL_BOTTOM);

        recalcPositions();

        RLEffectPtr ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(titleBannerPtr->drawRectPtr, 1180);
        effectsmanager.add("unfoldtitle2nd", ePtr, std::bind(&RLPageDo10::onEffectFinished, this, "unfoldtitle2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(messageTitleBannerPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmessagetitle2nd", ePtr, std::bind(&RLPageDo10::onEffectFinished, this, "unfoldmessage2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(messageDescBannerPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmessagedesc2nd", ePtr, std::bind(&RLPageDo10::onEffectFinished, this, "unfoldmessage2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(mathControlPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmath2nd", ePtr, std::bind(&RLPageDo10::onEffectFinished, this, "unfoldmessage2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(statusBarPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldstatus2nd", ePtr, std::bind(&RLPageDo10::onEffectFinished, this, "unfoldmessage2nd"));
    }

    void onEffectFinished(const std::string& ef)
    {
    }

    bool processCommands() override {
        return false;
    }

protected:
    RLXMLControlPtr titleBannerPtr;
    RLXMLControlPtr messageTitleBannerPtr;
    RLXMLControlPtr messageDescBannerPtr;
    RLMathBoardPtr mathControlPtr;
    RLXMLControlPtr statusBarPtr;
};

typedef std::shared_ptr<RLPageDo10> RLPageDo10Ptr;


