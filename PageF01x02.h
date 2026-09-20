//
// Created by kresi on 17.1.2026..
//

#pragma once

// ****************************************************************
// množenje dvoznamenkastih brojeva sa dvoznamenkastim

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

#include "PageMathTemplate.h"


class PageF01x02 : public PageMathTemplate{

public:
    PageF01x02(const std::string& formula, r::Rectangle position) : PageMathTemplate(formula, position)
    {
        init();
    }

};

typedef std::shared_ptr<PageF01x02> RLPageDo10Ptr;
