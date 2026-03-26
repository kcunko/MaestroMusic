//
// Created by kresi on 15.12.2025..
//

#include "RLListBrowser.h"
#include "AssetManager.h"
#include "FileLoader.h"

RLListBrowser::RLListBrowser(RLDrawItemParamsPtr pPtr, const std::string& item_bg_asset_id, const std::string& font_asset_id, int default_line_height) : default_line_height(default_line_height), item_bg_asset_id(item_bg_asset_id)
{
    paramsPtr = pPtr;
    drawOffset.x = paramsPtr->padding_left;
    drawOffset.y = paramsPtr->padding_top;
}

r::Vector2 RLListBrowser::setDimensions(r::Vector2 drawDimensions, bool bFitToWidth, bool bFitToHeight)
{
    drawSize = drawDimensions;
    targetSize = recalcPositions();
    //if (bFitToWidth) drawSize.x = targetSize.x < drawSize.x ? targetSize.x : drawSize.x;
    if (bFitToHeight) drawSize.y = targetSize.y < drawSize.y ? targetSize.y : drawSize.y;
    if (drawTexture.texture.height>0) r::UnloadRenderTexture(drawTexture);
    drawTexture = r::LoadRenderTexture(int(drawSize.x), int(drawSize.y));
    drawRectPtr = std::make_shared<r::Rectangle>();
    *drawRectPtr = {0, 0, (float) drawTexture.texture.width, -(float) drawTexture.texture.height};
    bRefreshTargetTexture = true;
    return drawSize;
}

bool RLListBrowser::processGesture(gestureDataPtr g, r::Vector2 offset)
{
    if (g->g == r::GESTURE_TAP) {

        r::Vector2 p = g->touchpos;
        p.x -= scrollPos.x + scrollPosGesture.x;
        p.y -= scrollPos.y + scrollPosGesture.y;

        for (auto & ti : list ) {
            if (r::CheckCollisionPointRec(p, ti.pos)) {
                on_click_item(ti);
                return true;
            }
        }

        r::Vector2 o = offset;
        //o.x += drawOffset.x;
        //o.y += drawOffset.y;
        for (auto & item : drawitems) {
            if (item->processGesture(g, o)) {
                return true;
            }
        }

    }
    return false;
}

CMDPtr RLListBrowser::processCommands()
{
    CMDPtr res;
    for (auto & item : drawitems) {
        auto cmd = item->testCommand();
        if (cmd) {
            if (cmd->id == CmdID::CMD_REMOVE)
                removeItem(cmd->data_int);
            return cmd;
        }
    }
    return res;
}

void RLListBrowser::setList(std::vector<std::shared_ptr<void>>& l)
{
    list.clear();
    for (auto & d : l) {
        RLListItem  item;
        item.data = d;
        list.emplace_back(item);
    }
    targetSize = recalcPositions();
}

void RLListBrowser::removeItem(int itempos)
{
    list.erase(list.begin() + itempos);
    targetSize = recalcPositions();
}


r::Vector2 RLListBrowser::recalcPositions()
{
    r::Rectangle source = {
        drawOffset.x, drawOffset.y,
        drawSize.x - paramsPtr->padding_left - paramsPtr->padding_right,
        default_line_height
    };

    drawitems.clear();

    auto w = drawSize.x;

    auto m = default_line_height/4;

    int pos = 0;
    for (auto & ti : list ) {

        int x = 0;

        ti.pos = source;
        source.y += default_line_height * 1.25f;

        for (auto & item : list_item_buttons) {
            auto paramsPtr = std::make_shared<RLDrawItemParams>();
            *(paramsPtr.get())=*(item->paramsPtr.get());
            paramsPtr->cmdPtr = paramsPtr->cmdPtr->clone();
            paramsPtr->cmdPtr->data_int = pos;
            paramsPtr->height = int(0.75f * default_line_height );
            paramsPtr->fontSize = paramsPtr->height * 0.75f;
            auto di = std::make_shared<RLDrawItem>(paramsPtr);
            di->positionPtr = std::make_shared<RLDrawItemPosition>();
            auto size = di->recalcSize( drawSize.x );
            x += size.x * 1.25f;

            di->positionPtr->offset->x = w - x - m;
            di->positionPtr->offset->y = ti.pos.y + m/2;

            drawitems.emplace_back(di);
        }
        pos ++;
    }

    bRefreshTargetTexture = true;
    bRefreshDrawTexture= true;

    return { drawSize.x, source.y + paramsPtr->padding_bottom - default_line_height * 0.25f };
}

void RLListBrowser::addListItemButton(CMDPtr cmdPtr, const std::string& image_resource_name, r::Color bgcolor, const std::string& text, const std::string& font_resource_name)
{
    RLDrawItemParamsPtr fp = std::make_shared<RLDrawItemParams>();
    fp->type = DIT_BUTTON;
    fp->cmdPtr = cmdPtr;
    *fp->bgcolor = bgcolor;
    fp->image_resource_name = image_resource_name;
    fp->text = text;
    fp->font_resource_name = font_resource_name;
    RLDrawItemPtr diPtr(new RLDrawItem(fp));
    list_item_buttons.emplace_back(diPtr);
}

void RLListBrowser::render_target()
{
    if ((targetTexture.texture.width != targetSize.x) || (targetTexture.texture.height!=targetSize.y)) {
        if (targetTexture.texture.height) r::UnloadRenderTexture(targetTexture);
        targetTexture = r::LoadRenderTexture(int(targetSize.x), int(targetSize.y));
    }

    r::BeginTextureMode(targetTexture);
    r::ClearBackground(r::WHITE);//SKYBLUE);

    auto item_bg_img = assetmanager.getTexture(item_bg_asset_id);

    for (auto & ti : list ) {
        render_item(ti, item_bg_img);
    }

    for (auto & item : drawitems) {
        item->draw({0, 0});
    }

    r::EndTextureMode();

    bRefreshDrawTexture = true;
}

