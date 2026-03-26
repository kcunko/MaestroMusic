//
// Created by kresi on 17.1.2026..
//

#ifndef MaestroRLTemplate_RLBANNER_H
#define MaestroRLTemplate_RLBANNER_H

#include <sstream>
#include <string>
#include <memory>

#include "RLBaseControl.h"

class RLXMLControl : public RLBaseControl {
public:
    RLXMLControl(const std::string& xmldata)  {
        parseDrawtItems(xmldata);
    }

    r::Vector2 setDimensions(r::Vector2 drawDimensions, bool bFitToWidth = false, bool bFitToHeight = false)
    {
        drawSize = drawDimensions;
        drawSize.x -= paramsPtr->margin_left + paramsPtr->margin_right;
        drawSize.y -= paramsPtr->margin_top + paramsPtr->margin_bottom;

        targetSize = recalcDrawItemPositions();
        if (bFitToWidth) drawSize.x = targetSize.x < drawSize.x ? targetSize.x : drawSize.x;
        if (bFitToHeight) drawSize.y = targetSize.y < drawSize.y ? targetSize.y : drawSize.y;
        bRefreshTargetTexture = true;

        if ((drawTexture.texture.width != drawSize.x) || (drawTexture.texture.height!=drawSize.y)) {
            if (drawTexture.texture.height) r::UnloadRenderTexture(drawTexture);
            drawTexture = r::LoadRenderTexture(int(drawSize.x), int(drawSize.y));
        }
        drawRectPtr = std::make_shared<r::Rectangle>();
        *drawRectPtr = {0, 0, (float) drawTexture.texture.width, -(float) drawTexture.texture.height};
        return { drawSize.x + paramsPtr->margin_left + paramsPtr->margin_right, drawSize.y + paramsPtr->margin_top + paramsPtr->margin_bottom };
    }

    bool preDraw(r::Vector2 offset) {
        bool res = false;

        r::Vector2 o = offset;
        o.x += paramsPtr->margin_left;
        o.y += paramsPtr->margin_top;

        for (auto d : drawitems) {
            if (d->preDraw(o)) bRefreshTargetTexture = true;
        }

        if (bRefreshTargetTexture) {
            render_target();
            bRefreshTargetTexture = false;
            res = true;
        }
        if (bRefreshDrawTexture) {
            render();
            bRefreshDrawTexture = false;
            res = true;
        }
        return res;
    }

    bool processGesture(gestureDataPtr g, r::Vector2 offset) {
        r::Vector2 o = offset;
        o.x += paramsPtr->margin_left;
        o.y += paramsPtr->margin_top;

        for (auto & item : drawitems) {
            if (item->processGesture(g, o)) {
                return true;
            }
        }
        return false;
    }

    CMDPtr processCommands() {
        CMDPtr cmd;
        for (auto & item : drawitems) {
            cmd = item->testCommand();
            if (cmd)
                return cmd;
        }
        return cmd;
    }

protected:

    void render_target() {
        if ((targetTexture.texture.width != targetSize.x) || (targetTexture.texture.height!=targetSize.y)) {
            if (targetTexture.texture.height) r::UnloadRenderTexture(targetTexture);
            targetTexture = r::LoadRenderTexture(int(targetSize.x), int(targetSize.y));
        }

        r::BeginTextureMode(targetTexture);
        if (paramsPtr->bRoundRect) {
            r::ClearBackground(r::Color({255,255,255,0}));
            r::DrawRectangleRounded({ 0, 0, float(targetTexture.texture.width), float(targetTexture.texture.height) }, 0.4, 8, *paramsPtr->bgcolor);
        } else {
            r::ClearBackground(*paramsPtr->bgcolor);
        }
        for (auto & item : drawitems) {
            item->draw();
        }

        r::EndTextureMode();

        bRefreshTargetTexture = false;
        bRefreshDrawTexture = true;
    };

    bool bRefreshPositions = false;
};

typedef std::shared_ptr<RLXMLControl> RLXMLControlPtr;

#endif //MaestroRLTemplate_RLBANNER_H
