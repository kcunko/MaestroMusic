//
// Created by kresi on 17.1.2026..
//

#pragma once

#include <string>

#include "RLFileListBrowser.h"
#include "../project_info.h"

#include "RLXMLControl.h"
#include "RLPage.h"
#include "RLListBrowser.h"
#include "RLEffect.h"

#include "Settings.h"
#include "StringsManager.h"
#include "FileLoader.h"


class RLSecondTestPage : public RLPage{

public:
    RLSecondTestPage(const std::string& name, r::Rectangle position) : RLPage(name, position) {

        const std::string& tbs = strprintf(
            R"(<div align="center" padding="10px" bgcolor="skyblue"><img name="Maestro3DMusic.png" height="80"/><text font="comicbd.ttf" height="70" bgcolor="black" padding-left="15px">%s %s</text></div>)",
            APP_NAME, APP_VERSION
            );
        titleBannerPtr = std::make_shared<RLXMLControl>(tbs);
        addControl(titleBannerPtr, RLPlacement::PL_TOP);

        const std::string& mbs = R"(<div align="center" padding="60px" bgcolor="235,250,225"><text font="comicbd.ttf" height="50" align="center">Second page</text></div>)";
        messageBannerPtr = std::make_shared<RLXMLControl>(mbs);
        addControl(messageBannerPtr, RLPlacement::PL_TOP);

        recalcPositions();

        RLEffectPtr ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(titleBannerPtr->drawRectPtr, 1180);
        effectsmanager.add("unfoldtitle2nd", ePtr, std::bind(&RLSecondTestPage::onEffectFinished, this, "unfoldtitle2nd"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(messageBannerPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmessage2nd", ePtr, std::bind(&RLSecondTestPage::onEffectFinished, this, "unfoldmessage2nd"));
    }

    void onEffectFinished(const std::string& ef)
    {
    }

    bool processCommands() override {
        return false;
    }

protected:
    RLXMLControlPtr titleBannerPtr;
    RLXMLControlPtr messageBannerPtr;
};

typedef std::shared_ptr<RLSecondTestPage> RLSecondTestPagePtr;


