//
// Created by kresi on 17.1.2026..
//

#pragma once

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


class RLPage2zputa2zSuma10 : public RLPage{

public:
    RLPage2zputa2zSuma10(const std::string& name, r::Rectangle position) : RLPage(name, position) {

        const std::string& tbs = strprintf(
            R"(<div align="center" padding="10px" bgcolor="skyblue"><img name="%s" height="5sc"/><text font="comicbd.ttf" height="5sc" bgcolor="black" padding-left="15px">%s %s</text></div>)",
            APP_ICON, APP_NAME, APP_VERSION
            );
        titleBannerPtr = std::make_shared<RLXMLControl>(tbs);
        addControl(titleBannerPtr, RLPlacement::PL_TOP);

        const std::string& mbs = strprintf(
            R"(<div align="center" padding="15px" bgcolor="205,250,205"><text font="comicbd.ttf" height="4sc" align="center">%s</text></div>)",
            S("2zputa2zSuma10Title").c_str()
        );
        messageTitleBannerPtr = std::make_shared<RLXMLControl>(mbs);
        addControl(messageTitleBannerPtr, RLPlacement::PL_TOP);

        const std::string& mbs2 = strprintf(
            R"(<div align="center" margin="15px" padding="15px" bgcolor="235,250,225"><text font="comicbd.ttf" height="3sc" bullets="true" align="center">%s</text></div>)",
            S("2zputa2zSuma10Desc").c_str()
        );
        messageDescBannerPtr = std::make_shared<RLXMLControl>(mbs2);
        addControl(messageDescBannerPtr, RLPlacement::PL_TOP);

        const std::string& mbs3 = strprintf(
            R"(<div align="center" margin="15px" margin-top="0px" border="skyblue" padding="15px" bgcolor="255,225,225"><text font="comicbd.ttf" height="3sc" align="center">%s</text></div>)",
            S("2zputa2zSuma10Rule").c_str()
        );
        messageRuleBannerPtr = std::make_shared<RLXMLControl>(mbs3);
        addControl(messageRuleBannerPtr, RLPlacement::PL_TOP);

        gridControlPtr = std::make_shared<RLGridBoard>(GBL_MNOZENJE_DVA_BROJA);
        gridControlPtr->set_item_background_image("planck.png");
        addControl(gridControlPtr, RLPlacement::PL_HMIDDLE);

        speechBubblePtr = addMessageBox("Sada pomnozi znamenke po dijagonali i upisi rezultat.", 60.0f, 440.0f, 400.0f);

        const std::string& mbs4 = strprintf(R"(<div align="center" padding="15px" bgcolor="190,190,190"></div>)");
        statusBarPtr = std::make_shared<RLXMLControl>(mbs4);
        addControl(statusBarPtr, RLPlacement::PL_BOTTOM);

        recalcPositions();

        RLEffectPtr ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(titleBannerPtr->drawRectPtr, 1180);
        effectsmanager.add("unfoldtitle2nd", ePtr, std::bind(&RLPage2zputa2zSuma10::onEffectFinished, this, "unfoldtitle2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(messageTitleBannerPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmessagetitle2nd", ePtr, std::bind(&RLPage2zputa2zSuma10::onEffectFinished, this, "unfoldmessage2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(messageDescBannerPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmessagedesc2nd", ePtr, std::bind(&RLPage2zputa2zSuma10::onEffectFinished, this, "unfoldmessage2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(messageRuleBannerPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmessagerule2nd", ePtr, std::bind(&RLPage2zputa2zSuma10::onEffectFinished, this, "unfoldmessage2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(gridControlPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmath2nd", ePtr, std::bind(&RLPage2zputa2zSuma10::onEffectFinished, this, "unfoldmessage2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(statusBarPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldstatus2nd", ePtr, std::bind(&RLPage2zputa2zSuma10::onEffectFinished, this, "unfoldmessage2nd"));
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
    RLXMLControlPtr messageRuleBannerPtr;
    RLGridBoardPtr gridControlPtr;
    RLMessageBoxPtr speechBubblePtr;
    RLXMLControlPtr statusBarPtr;
};

typedef std::shared_ptr<RLPage2zputa2zSuma10> RLPageDo10Ptr;

