//
// Created by kresi on 15.12.2025..
//
#pragma once

#ifndef MaestroRLTemplate_RLBASECONTROL_H
#define MaestroRLTemplate_RLBASECONTROL_H

#include <boost/algorithm/string/replace.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>
#include <boost/algorithm/string.hpp>
#include <boost/algorithm/string/case_conv.hpp>

namespace r {
#include "raylib.h"
}

#include "helpers.h"
#include "GestureManager.h"
#include "RLDrawItem.h"

class RLBaseControl {

public:

    virtual r::Vector2 setDimensions(r::Vector2 drawDimensions, bool bFitToWidth, bool bFitToHeight) = 0;
    virtual bool preDraw(r::Vector2 offset) = 0;
    virtual bool processGesture(gestureDataPtr g, r::Vector2 offset) = 0;
    virtual CMDPtr processCommands() = 0;

    void draw(float x, float y) {
        // musto call render only if there is changes, and then just draw texture

        HideIfAutohide();

        x += paramsPtr->margin_left;
        y += paramsPtr->margin_bottom;

        if (drawSize.y == 0) return;
        if (drawTexture.texture.height == 0) return;

        float fX = 1.0f * drawTexture.texture.width / drawSize.x;
        float fY = 1.0f * drawTexture.texture.height / drawSize.y;

        // *****************************************************************************************
        // draw texture
        r::DrawTextureRec(drawTexture.texture,
                       *drawRectPtr,
                       r::Vector2 { x, y },
                       *paramsPtr->texturecolor);

        // *****************************************************************************************
        // draw scrollbars
        float w = 25;
        if (fY > 1) {
            r::DrawRectangleRec({x + drawSize.x - w, y - scrollPos.y/fY, w, drawSize.y},  {255, 255, 255, 100});
            r::DrawRectangleRec({x + drawSize.x - w + 2, y +2 - scrollPos.y/fY, w -4 , drawSize.y/fY -4}, {155, 155, 155, 150});
        }
        if (fX > 1) {
            r::DrawRectangleRec({x + scrollPos.x/fX, y - drawSize.y - w, drawSize.x, w},  {255, 255, 255, 100});
            r::DrawRectangleRec({x + 2 + + scrollPos.x/fX, y - drawSize.y - w + 2 ,  drawSize.x/fX - 4,  w - 4}, {155, 155, 155, 150});
        }
    }

    void ShowIfAutohide(bool bRefreshStart = false, bool bToggle = false)
    {
        if (paramsPtr->auto_hide_time > 0) {
            if (paramsPtr->showTime == 0) {
                // show
                time(&paramsPtr->showTime);
                auto ePtr = std::make_shared<RLEffect>(ACCELERATED);
                ePtr->fadeIn(paramsPtr->texturecolor, 990);
                std::string eid = strprintf("fadeo%i", paramsPtr.get());
                effectsmanager.add(eid, ePtr, std::bind(&RLBaseControl::onControlFadeInOutFinished, this, eid));
            } else  {
                if (bRefreshStart) time(&paramsPtr->showTime);
                if (bToggle) HideIfAutohide(true);
            }
        }
    }

    void HideIfAutohide(bool bForceHide = false)
    {
        if (paramsPtr->auto_hide_time > 0) {
            if (paramsPtr->showTime) {
                // visible, test if it should be hided
                time_t t; time(&t);
                if ((bForceHide) || (t - paramsPtr->showTime >= paramsPtr->auto_hide_time)) {
                    // hide
                    paramsPtr->showTime = 0;
                    auto ePtr = std::make_shared<RLEffect>(ACCELERATED);
                    ePtr->fadeOut(paramsPtr->texturecolor, 990);
                    std::string eid = strprintf("fadeo%i", paramsPtr.get());
                    effectsmanager.add(eid, ePtr, std::bind(&RLBaseControl::onControlFadeInOutFinished, this, eid));
                }
            }
        }
    }

    r::Texture& getTargetTexture() { return targetTexture.texture; }
    r::Vector2& getTargetSize() { return targetSize; }

    r::Texture& getDrawTexture() { return drawTexture.texture; }
    r::Vector2 getDrawSize() { return drawSize; }

protected:

    r::Color parse_color(std::string color) {
        if (color.compare("black") == 0) return r::BLACK;
        else if (color.find(",") != std::string::npos) {
            std::vector<std::string> data;
            boost::split(data, color, boost::is_any_of(","));
            if (data.size() == 4) return (r::Color { (unsigned char) std::atoi(data[0].c_str()),(unsigned char) std::atoi(data[1].c_str()),(unsigned char) std::atoi(data[2].c_str()),(unsigned char)  std::atoi(data[3].c_str()) });
            if (data.size() == 3) return (r::Color {(unsigned char) std::atoi(data[0].c_str()),(unsigned char) std::atoi(data[1].c_str()),(unsigned char) std::atoi(data[2].c_str()),255 });
        }
        else if (color.compare("white") == 0) return r::WHITE;
        else if (color.compare("skyblue") == 0) return r::SKYBLUE;
        else if (color.compare("magenta") == 0) return r::MAGENTA;
        else if (color.compare("raywhite") == 0) return r::RAYWHITE;
        return r::BLACK;
    }

    float parse_margin(const std::string& m, bool& bPercent)
    {
        auto pos = m.find("px");
        if (pos!=std::string::npos) {
            int margin = std::atoi(m.substr(0, pos).c_str());
            bPercent = false;
            return margin;
        }

        pos = m.find("%");
        if (pos!=std::string::npos) {
            int margin = std::atoi(m.substr(0, pos).c_str());
            bPercent = true;
            return margin;
        }

        return 0;
    }

    RLDrawItemParamsPtr parse_format_params(int draw_item_type, const std::string& element, boost::property_tree::basic_ptree<std::string, std::string>& pt)
    {
        RLDrawItemParamsPtr fp = std::make_shared<RLDrawItemParams>();
        fp->type = draw_item_type;

        try {
            auto align = pt.get<std::string>("<xmlattr>.align");
            if (align.compare("center") == 0) fp->placement |= RLPlacement::PL_MIDDLE;
            else if (align.compare("right") == 0) fp->placement |= RLPlacement::PL_RIGHT;
            else if (align.compare("top") == 0) fp->placement |= RLPlacement::PL_TOP;
            else if (align.compare("bottom") == 0) fp->placement |= RLPlacement::PL_BOTTOM;
        }
        catch (...) {
            fp->placement = RLPlacement::PL_LEFT;
        }

        fp->bPaddingPercent = false;
        try {
            auto m = pt.get<std::string>("<xmlattr>.padding");
            float marginX = parse_margin(m, fp->bPaddingPercent);
            float marginY = parse_margin(m, fp->bPaddingPercent);
            fp->padding_left = marginX;
            fp->padding_right = marginX;
            fp->padding_top = marginY;
            fp->padding_bottom = marginY;
        }
        catch (...) {
            fp->padding_left = 0;
            fp->padding_right = 0;
            fp->padding_top = 0;
            fp->padding_bottom = 0;
        }

        try {
            auto m = pt.get<std::string>("<xmlattr>.padding-left");
            float margin = parse_margin(m, fp->bPaddingPercent);
            fp->padding_left = margin;
        }
        catch (...) {
        }

        try {
            auto m = pt.get<std::string>("<xmlattr>.padding-right");
            float margin = parse_margin(m, fp->bPaddingPercent);
            fp->padding_right = margin;
        }
        catch (...) {
        }

        try {
            auto m = pt.get<std::string>("<xmlattr>.padding-top");
            float margin = parse_margin(m, fp->bPaddingPercent);
            fp->padding_top = margin;
        }
        catch (...) {
        }

        try {
            auto m = pt.get<std::string>("<xmlattr>.padding-bottom");
            float margin = parse_margin(m, fp->bPaddingPercent);
            fp->padding_bottom = margin;
        }
        catch (...) {
        }

        fp->bMarginPercent = false;
        try {
            auto m = pt.get<std::string>("<xmlattr>.margin");
            float marginX = parse_margin(m, fp->bMarginPercent);
            float marginY = parse_margin(m, fp->bMarginPercent);
            fp->margin_left = marginX;
            fp->margin_right = marginX;
            fp->margin_top = marginY;
            fp->margin_bottom = marginY;
        }
        catch (...) {
            fp->margin_left = 0;
            fp->margin_right = 0;
            fp->margin_top = 0;
            fp->margin_bottom = 0;
        }

        try {
            auto m = pt.get<std::string>("<xmlattr>.margin-left");
            float margin = parse_margin(m, fp->bMarginPercent);
            fp->margin_left = margin;
        }
        catch (...) {
        }

        try {
            auto m = pt.get<std::string>("<xmlattr>.margin-right");
            float margin = parse_margin(m, fp->bMarginPercent);
            fp->margin_right = margin;
        }
        catch (...) {
        }

        try {
            auto m = pt.get<std::string>("<xmlattr>.margin-top");
            float margin = parse_margin(m, fp->bMarginPercent);
            fp->margin_top = margin;
        }
        catch (...) {
        }

        try {
            auto m = pt.get<std::string>("<xmlattr>.margin-bottom");
            float margin = parse_margin(m, fp->bMarginPercent);
            fp->margin_bottom = margin;
        }
        catch (...) {
        }

        fp->bRoundRect = false;
        try {
            auto m = boost::to_upper_copy(pt.get<std::string>("<xmlattr>.roundrec"));
            if ((m.compare("TRUE") == 0) || (m.compare("YES")==0)) {
                fp->bRoundRect = true;
            }
        }
        catch (...) {
        }

        try {
            auto m = pt.get<std::string>("<xmlattr>.autohide");
            fp->auto_hide_time = std::atoi(m.c_str());
            fp->texturecolor->a = 0;
        }
        catch (...) {
        }

        if ((draw_item_type & RLDrawItemType::DIT_IMAGE) || (draw_item_type & RLDrawItemType::DIT_AGIF)) {
            fp->image_resource_name = pt.get<std::string>("<xmlattr>.name");
        }

        if ((draw_item_type & RLDrawItemType::DIT_IMAGE) || (draw_item_type & RLDrawItemType::DIT_AGIF) || (draw_item_type & RLDrawItemType::DIT_BUTTON) || (draw_item_type & RLDrawItemType::DIT_NEWLINE) || (draw_item_type & RLDrawItemType::DIT_TEXT)) {
            fp->height = pt.get<int>("<xmlattr>.height");
            fp->fontSize = fp->height;
            //if (draw_item_type & RLDrawItemType::DIT_TEXT) {
            //    fp->fontSize = fp->height;
            //}
        }

        try {
            fp->font_resource_name = pt.get<std::string>("<xmlattr>.font");
        } catch (...) {}
        try {
            fp->text = pt.get_value<std::string>("<xmltext>");
        } catch (...) {}
        try {
            *fp->textcolor = parse_color(pt.get<std::string>("<xmlattr>.textcolor"));
        } catch (...) {}
        try {
            *fp->bgcolor = parse_color(pt.get<std::string>("<xmlattr>.bgcolor"));
        } catch (...) {}
        try {
            *fp->bgclickedcolor = parse_color(pt.get<std::string>("<xmlattr>.bgclickedcolor"));
        } catch (...) {}
        try {
            *fp->linecolor = parse_color(pt.get<std::string>("<xmlattr>.linecolor"));
        } catch (...) {}
        try {
            *fp->iconcolor = parse_color(pt.get<std::string>("<xmlattr>.iconcolor"));
        } catch (...) {}

        try {
            fp->image_resource_name = pt.get<std::string>("<xmlattr>.icon");
        } catch (...) {}

        try {
            auto cmd = pt.get<std::string>("<xmlattr>.cmd");
            if (cmd.compare("ChooseFile")==0) fp->cmdPtr = std::make_shared<CMD>(CmdID::CMD_CHOOSE_FILE, fp->text, "googledrive.png");
            else throw("error");
        } catch (...) {
            if (draw_item_type & RLDrawItemType::DIT_BUTTON) {
                throw("Button must have command!");
            }
        }

        return fp;
    }

    bool parseDrawtItems(const std::string& drawdata)
    // <div align="center"><img name="" height=""/><text font="" size="">RLTemplate</text><br height=""/></div>
    {
        std::stringstream ss; ss << drawdata;
        boost::property_tree::ptree pt;
        boost::property_tree::xml_parser::read_xml(ss, pt);

        auto ch = pt.get_child("div");

        paramsPtr = parse_format_params(RLDrawItemType::DIT_NONE, "div", ch );

        for (auto r: ch) {
            if (r.first.compare("img") == 0) {
                RLDrawItemPtr diPtr(new RLDrawItem(parse_format_params(RLDrawItemType::DIT_IMAGE, "div."+r.first, r.second)));
                drawitems.emplace_back(diPtr);
            } else if (r.first.compare("agif") == 0) {
                RLDrawItemPtr diPtr(new RLDrawItem(parse_format_params(RLDrawItemType::DIT_AGIF | RLDrawItemType::DIT_EFFECT, "div."+r.first, r.second)));
                drawitems.emplace_back(diPtr);
            } else if (r.first.compare("button") == 0) {
                RLDrawItemPtr diPtr(new RLDrawItem(parse_format_params(RLDrawItemType::DIT_BUTTON, "div."+r.first, r.second)));
                drawitems.emplace_back(diPtr);
            } else if (r.first.compare("text") == 0) {
                RLDrawItemPtr diPtr(new RLDrawItem(parse_format_params(RLDrawItemType::DIT_TEXT, "div."+r.first, r.second)));
                drawitems.emplace_back(diPtr);
            } else if (r.first.compare("br") == 0) {
                RLDrawItemPtr diPtr(new RLDrawItem(parse_format_params(RLDrawItemType::DIT_NEWLINE, "div."+r.first, r.second)));
                drawitems.emplace_back(diPtr);
            }
        }
        return true;
    }

    r::Vector2 recalcDrawItemPositions()
    {
        typedef struct
        {
            int w;
            int h;
            std::vector<RLDrawItemPtr> items;
        } lineData;
        std::vector<lineData> items;

        float w = drawSize.x;
        float h = drawSize.y;

        drawOffset = { 0, 0 };

        if (paramsPtr->padding_left>0) {
            w -= paramsPtr->padding_left;
            drawOffset.x += paramsPtr->padding_left;
        }
        if (paramsPtr->padding_right>0) {
            w -= paramsPtr->padding_right;
        }
        if (paramsPtr->padding_top>0) {
            h -= paramsPtr->padding_top;
            drawOffset.y += paramsPtr->padding_top;
        }
        if (paramsPtr->padding_bottom>0) {
            h -= paramsPtr->padding_bottom;
        }

        lineData ld;
        ld.w = 0;
        ld.h = 0;

        for (auto & di : drawitems) {
            auto dim = di->recalcSize(w);
            if (ld.items.size() == 0) {
                // empty
                ld.w = dim.x;
                ld.h = dim.y;
                ld.items.emplace_back(di);
                if (di->getType() & RLDrawItemType::DIT_NEWLINE) {
                    items.emplace_back(ld);
                    ld.w = 0;
                    ld.h = 0;
                    ld.items.clear();
                }
            } else if (di->getType() & RLDrawItemType::DIT_NEWLINE) {
                // newline
                items.emplace_back(ld);
                ld.w = 0;
                ld.h = 0;
                ld.items.clear();
            } else if (ld.w + dim.x > w) {
                // newline because of width
                items.emplace_back(ld);
                ld.w = dim.x;
                ld.h = dim.y;
                ld.items.clear();
                ld.items.emplace_back(di);
            } else {
                // sequential in line
                ld.w += dim.x;
                if (ld.h < dim.y) ld.h = dim.y;
                ld.items.emplace_back(di);
            }
        }
        if (ld.items.size()) items.emplace_back(ld);

        float y = drawOffset.y;
        for (auto & l : items) {
            float x = drawOffset.x;
            if (paramsPtr->placement & RLPlacement::PL_RIGHT) {
                x += w - l.w;
            } else if (paramsPtr->placement & RLPlacement::PL_MIDDLE) {
                x += (w - l.w) / 2;
            }
            for (auto & i : l.items) {
                i->setOffset( { x, y + (l.h-i->size.y)/2 } );
                x += i->size.x;
            }
            y += ld.h;
        }

        return { drawSize.x, y + paramsPtr->padding_bottom };
    }

    virtual void render_target() = 0;

    void render()
    // just render texture from target and scroll offset
    {
        r::Rectangle brec = { 0, 0, (float)targetTexture.texture.width, -(float)targetTexture.texture.height };
        r::BeginTextureMode(drawTexture);
        //r::ClearBackground(*paramsPtr->bgcolor);
        r::DrawTextureRec(targetTexture.texture, brec, r::Vector2 { scrollPos.x + scrollPosGesture.x, scrollPos.y + scrollPosGesture.y }, r::WHITE);
        r::EndTextureMode();
        bRefreshDrawTexture = false;
    }

    bool processScrollGestures(gestureDataPtr g)
    {
        if ((g) && ((g->g == r::GESTURE_DRAG) || (g->g == r::GESTURE_HOLD)))  {
            if (!lastGesture)  {
                lastGesture = g;
                return true;
            }
            scrollPosGesture.y = g->touchpos.y - lastGesture->touchpos.y;
            if (scrollPos.y + scrollPosGesture.y < -targetSize.y + drawSize.y) scrollPosGesture.y = -targetSize.y + drawSize.y - scrollPos.y ;
            if (scrollPos.y + scrollPosGesture.y > 0) scrollPos.y = - scrollPosGesture.y;
            //scrollPosGesture.x = g->touchpos.x - lastGesture->touchpos.x;
            //if (scrollPos.x + scrollPosGesture.x + position.width) scrollPosGesture.x = position.width - scrollPos.x;
            //if (scrollPos.x + scrollPosGesture.x < 0) scrollPosGesture.x = scrollPos.x;
            bRefreshDrawTexture = true;
            return true;
        } else {
            if (lastGesture)  {
                scrollPos.x += scrollPosGesture.x;
                scrollPos.y += scrollPosGesture.y;
                scrollPosGesture = {0, 0};
                bRefreshDrawTexture = true;
                lastGesture.reset();
                return true;
            }
        }

        return false;
    }

    void onControlFadeInOutFinished(const std::string& ef) {
    }

    bool bRefreshTargetTexture = false;
    r::RenderTexture2D targetTexture; // whole control rendered
    r::Vector2 targetSize = { 0, 0 };

    bool bRefreshDrawTexture = false;
    r::RenderTexture2D drawTexture;        // final control texture
    r::Vector2 drawSize = { 0, 0 };
    r::Vector2 drawOffset = { 0, 0 };

    r::Camera2D camera;
    r::Vector2 scrollPos = { 0, 0 };
    r::Vector2 scrollPosGesture = { 0, 0 };

    gestureDataPtr lastGesture;

    RLDrawItemParamsPtr paramsPtr;
    std::vector<RLDrawItemPtr> drawitems;

public:
    RectanglePtr drawRectPtr;

};

typedef std::shared_ptr<RLBaseControl> RLBaseControlPtr;

#endif //MaestroRLTemplate_RLBASECONTROL_H
