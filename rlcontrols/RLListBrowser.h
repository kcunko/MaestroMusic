//
// Created by kresi on 15.12.2025..
//

#pragma once

#ifndef MaestroRLTemplate_RLListBrowser_H
#define MaestroRLTemplate_RLListBrowser_H

#include <vector>

namespace r {
#include "raylib.h"
}
#include "RLBaseControl.h"
#include "CMDManager.h"

typedef struct RLListItem {
    std::shared_ptr<void> data;
    r::Rectangle   pos;
    r::Vector2     floatpos;
    r::Vector2     floattarget;
} RLListItem;

class RLListBrowser : public RLBaseControl {

public:

    RLListBrowser(RLDrawItemParamsPtr paramsPtr, const std::string& item_bg_asset_id, const std::string& font_asset_id, int default_line_height = 90);

    r::Vector2 setDimensions(r::Vector2 drawDimensions, bool bFitToWidth = false, bool bFitToHeight = false);
    bool processGesture(gestureDataPtr g, r::Vector2);

    CMDPtr processCommands();

    void setList(std::vector<std::shared_ptr<void>>& l);
    void removeItem(int itempos);

    void addListItemButton(CMDPtr cmdPtr, const std::string& icon_resource_name, r::Color bgcolor, const std::string& text = "", const std::string& font_resource_name = "");

    int getLineHeight() { return default_line_height; }

protected:

    r::Vector2 recalcPositions();

    void render_target();

    virtual void on_click_item(RLListItem& i) = 0;

    virtual void render_item(RLListItem& i, r::Texture2D& bg_img) = 0;

    r::Camera2D camera;

    std::string item_bg_asset_id;

    std::vector<RLListItem> list;

    std::vector<RLDrawItemPtr> list_item_buttons;

    float default_line_height = 90;
};

typedef std::shared_ptr<RLListBrowser> RLListBrowserPtr;


#endif //MaestroRLTemplate_RLListBrowser_H
