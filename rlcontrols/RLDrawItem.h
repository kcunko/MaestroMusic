#pragma once

namespace r {
#include "raylib.h"
}


#include "RLGlobalParams.h"
#include "AssetManager.h"
#include "CMDManager.h"
#include "RLEffect.h"

typedef enum {
    PL_NONE        = 0,
    PL_MIDDLE      = 1,
    PL_TOP         = 2,
    PL_BOTTOM      = 4,
    PL_LEFT        = 8,
    PL_RIGHT       = 16,
    PL_OVERLAPPED  = 32
} RLPlacement;

typedef enum {
    DIT_NONE    = 0,
    DIT_EFFECT   = 1,
    DIT_IMAGE    = 2,
    DIT_AGIF     = 4,
    DIT_TEXT     = 8,
    DIT_NEWLINE  = 16,
    DIT_BUTTON   = 32
} RLDrawItemType;

typedef struct RLDrawItemParams {

    int type;

    float padding_left = 0;
    float padding_right = 0;
    float padding_top = 0;
    float padding_bottom = 0;
    bool bPaddingPercent = false;

    float margin_left = 0;
    float margin_right = 0;
    float margin_top = 0;
    float margin_bottom = 0;
    bool bMarginPercent = false;

    int placement = RLPlacement::PL_NONE;

    std::string text;
    std::vector<std::pair<std::string, float>> parsed_text;

    std::string font_resource_name;
    float fontSize;

    std::string image_resource_name;

    int height = 0;

    ColorPtr textcolor = std::make_shared<r::Color>(r::BLACK);
    ColorPtr linecolor = std::make_shared<r::Color>(r::GRAY);
    ColorPtr iconcolor = std::make_shared<r::Color>(r::WHITE);
    ColorPtr bgcolor = std::make_shared<r::Color>(r::Color({ 200,200,200,255 }));;
    ColorPtr bgclickedcolor = std::make_shared<r::Color>(r::Color({ 0,255,0,255 }));
    ColorPtr texturecolor = std::make_shared<r::Color>(r::WHITE);

    bool bRoundRect = false;

    CMDPtr cmdPtr;

    bool bClicked = false;

    int initial_bg_alpha = 0;
    bool bMouseIn = false;

    int auto_hide_time = 0;
    time_t showTime = 0;

} RLDrawItemParams;
typedef std::shared_ptr<RLDrawItemParams> RLDrawItemParamsPtr;

class RLDrawItemPosition {
public:
    RLDrawItemPosition() {
        draw_rec = std::make_shared<r::Rectangle>();
        *draw_rec = { 0, 0, 0, 0 };

        icon_rec = std::make_shared<r::Rectangle>();
        *icon_rec = { 0, 0, 0, 0 };

        offset = std::make_shared<r::Vector2>();
        *offset = { 0, 0 };
    }
    RectanglePtr draw_rec;
    RectanglePtr icon_rec;
    // calculated outside in control
    Vector2Ptr offset;
};
typedef std::shared_ptr<RLDrawItemPosition> RLDrawItemPositionPtr;

class RLDrawItem  : public std::enable_shared_from_this<RLDrawItem> {
public:

    RLDrawItem(RLDrawItemParamsPtr params) {
        paramsPtr = params;
        if (paramsPtr->type == RLDrawItemType::DIT_BUTTON) {
            // this is to turn on calling draw function
            paramsPtr->initial_bg_alpha = paramsPtr->bgcolor->a;
        }
    };

    std::shared_ptr<RLDrawItem> getPtr()
    {
        return shared_from_this();
    }

    void setClicked(bool bClicked) { paramsPtr->bClicked = bClicked; }

    r::Vector2 ParseAndMeasureText(int maxw, r::Font font, const char *text, float fontSize, float spacing)
    {
        paramsPtr->parsed_text.clear();
        std::vector<std::string> words;
        boost::split(words, paramsPtr->text, boost::is_any_of(" "));

        std::string linetxt;

        auto spacedim = r::MeasureTextEx(font, " ", fontSize, spacing);
        r::Vector2 dim;

        float w = 0;
        float mw = 0;
        float h = 0;

        for (auto & word : words) {
            dim = r::MeasureTextEx(font, word.c_str(), fontSize, spacing);
            if ((w>0) && (w + dim.x + spacedim.x > maxw)) {
                paramsPtr->parsed_text.emplace_back(linetxt, w);
                h += 1.1f * dim.y;
                if (w > mw) mw = w;
                linetxt = "";
                w = 0;
            }
            if (!linetxt.empty()) {
                w += spacedim.x;
                linetxt += " ";
            }
            linetxt += word;
            w += dim.x;
        }

        paramsPtr->parsed_text.emplace_back(linetxt, w);
        h += 1.1f * dim.y;
        if (w > mw) mw = w;

        return { mw, h };
    }

    r::Vector2 recalcSize(int maxw) {

        positionPtr = std::make_shared<RLDrawItemPosition>();

        if (paramsPtr->type & RLDrawItemType::DIT_IMAGE) {
            auto img = assetmanager.getTexture(paramsPtr->image_resource_name);
            if (paramsPtr->height == 0) {
                size = { (float)img.width, (float)img.height };
            } else {
                float z = 1.0f * img.height / paramsPtr->height;
                size = { (float)img.width / z, (float) paramsPtr->height };
            }
        } else if (paramsPtr->type & RLDrawItemType::DIT_AGIF) {
            r::Texture2D img;
            assetmanager.getAnimatedGIF(paramsPtr->image_resource_name, img);
            if (paramsPtr->height == 0) {
                size = { (float)img.width, (float)img.height };
            } else {
                float z = 1.0f * img.height / paramsPtr->height;
                size = { (float)img.width / z, (float) paramsPtr->height };
            }
        } else if (paramsPtr->type & RLDrawItemType::DIT_TEXT) {
            auto font = assetmanager.getFont(paramsPtr->font_resource_name, paramsPtr->fontSize);
            size = ParseAndMeasureText(maxw, font, paramsPtr->text.c_str(), (float) paramsPtr->height, 0);
        } else if (paramsPtr->type & RLDrawItemType::DIT_NEWLINE) {
            size = { 0.0f, (float) paramsPtr->height };
        } else if (paramsPtr->type & RLDrawItemType::DIT_BUTTON) {

            // recalc buttons
            paramsPtr->fontSize = float(paramsPtr->height * 0.5);

            r::Rectangle button_rec = { 0, 0, 0, (float) paramsPtr->height };

            auto icon = assetmanager.getTexture(paramsPtr->image_resource_name);
            r::Rectangle iconsrc = { 0, 0, float(icon.width), float(icon.height) };

            auto m = paramsPtr->height/4;
            if (paramsPtr->text.length() == 0) m = paramsPtr->height/8 ;
            float icon_height = paramsPtr->height - 2*m;
            float z = icon_height / iconsrc.height;
            float icon_width = iconsrc.width * z;
            r::Vector2 mt = { 0, 0 };
            if (paramsPtr->text.length()) {
                mt = r::MeasureTextEx(assetmanager.getFont(paramsPtr->font_resource_name, paramsPtr->fontSize), paramsPtr->text.c_str(), paramsPtr->fontSize, 1);
                button_rec.width = m + icon_width + m + mt.x + m;
            } else {
                button_rec.width = m + icon_width + m;
            }
            *positionPtr->icon_rec = { button_rec.x + 10, button_rec.y + m, iconsrc.width*z, iconsrc.height*z };

            button_rec.x += button_rec.width + 2*m;
            size = { button_rec.width, button_rec.height };
        } else {
            size = {0.0, 0.0 };
        }

        *positionPtr->draw_rec = { 0, 0, size.x, size.y };

        if (paramsPtr->padding_left>0) {
            size.x += paramsPtr->padding_left;
            positionPtr->draw_rec->x += paramsPtr->padding_left;
        }
        if (paramsPtr->padding_right>0) {
            size.x += paramsPtr->padding_right;
        }
        if (paramsPtr->padding_top>0) {
            size.y += paramsPtr->padding_top;
            positionPtr->draw_rec->y += paramsPtr->padding_top;
        }
        if (paramsPtr->padding_bottom>0) {
            size.y += paramsPtr->padding_bottom;
        }
        return size;
    }

    bool preDraw(r::Vector2 offset)
    {
        if (paramsPtr->type & RLDrawItemType::DIT_EFFECT) {
            bRedraw = true;
        }

        if (paramsPtr->type & RLDrawItemType::DIT_BUTTON) {

            r::Rectangle translatedDrawRec = *positionPtr->draw_rec;
            translatedDrawRec.x += positionPtr->offset->x + offset.x;
            translatedDrawRec.y += positionPtr->offset->y + offset.y;

            if (r::CheckCollisionPointRec(rl_global_params.mouse_pos, translatedDrawRec)) {
                if (!paramsPtr->bMouseIn) {
                    paramsPtr->bMouseIn = true;
                    auto effid = strprintf("mo%i", paramsPtr.get());
                    RLEffectPtr ePtr= effectsmanager.get(effid);
                    if (ePtr)
                    {
                        ePtr->fadeIn();
                    } else {
                        ePtr = std::make_shared<RLEffect>();
                        ePtr->fadeIn(paramsPtr->bgcolor, 250);
                        paramsPtr->type |= RLDrawItemType::DIT_EFFECT;
                        effectsmanager.add(effid, ePtr, std::bind(&RLDrawItem::onEffectFinished, this, effid));
                    }
                    return true;
                }
            } else {
                if (paramsPtr->bMouseIn) {
                    auto effid = strprintf("mo%i", paramsPtr.get());
                    paramsPtr->bMouseIn = false;
                    RLEffectPtr ePtr= effectsmanager.get(effid);
                    if (ePtr) {
                        ePtr->fadeOut(paramsPtr->initial_bg_alpha);
                    } else {
                        RLEffectPtr ePtr = std::make_shared<RLEffect>();
                        ePtr->fadeOut(paramsPtr->bgcolor, 250, paramsPtr->initial_bg_alpha);
                        paramsPtr->type |= RLDrawItemType::DIT_EFFECT;
                        effectsmanager.add(effid, ePtr, std::bind(&RLDrawItem::onEffectFinished, this, effid));
                    }
                    return true;
                }
            }
        }
        if (bRedraw) {
            bRedraw = false;
            return true;
        }
        return false;
    }

    void draw(r::Vector2 offset = { 0, 0 }) {

        r::Rectangle translatedDrawRec = *positionPtr->draw_rec;
        translatedDrawRec.x += positionPtr->offset->x + offset.x;
        translatedDrawRec.y += positionPtr->offset->y + offset.y;

        if ((paramsPtr->type & RLDrawItemType::DIT_IMAGE) || (paramsPtr->type & RLDrawItemType::DIT_AGIF)) {
            r::Texture2D img;
            if (paramsPtr->type & RLDrawItemType::DIT_IMAGE) img = assetmanager.getTexture(paramsPtr->image_resource_name);
            else assetmanager.getAnimatedGIF(paramsPtr->image_resource_name, img);
            float f = 1.0;
            if (paramsPtr->height > 0) f = img.height / paramsPtr->height;
            DrawTexturePro(
                    img,
                    { 0, 0, float(img.width), float(img.height) },
                    translatedDrawRec,
                    { 0, 0 },
                    0,
                    *paramsPtr->bgcolor
            );
        } else if (paramsPtr->type & RLDrawItemType::DIT_TEXT) {
            auto font = assetmanager.getFont(paramsPtr->font_resource_name, paramsPtr->fontSize);
            float y = translatedDrawRec.y;
            float lh = translatedDrawRec.height / paramsPtr->parsed_text.size();
            for (auto & line : paramsPtr->parsed_text) {
                float x = translatedDrawRec.x;
                if (paramsPtr->placement & RLPlacement::PL_MIDDLE) x += (size.x - line.second)/2;
                if (paramsPtr->placement & RLPlacement::PL_RIGHT) x += size.x - line.second;
                DrawTextEx(font, line.first.c_str(), { x, y }, paramsPtr->fontSize, 0, *paramsPtr->textcolor);
                y += lh;
            }
        } else if (paramsPtr->type & RLDrawItemType::DIT_NEWLINE) {
        } else if (paramsPtr->type & RLDrawItemType::DIT_BUTTON) {

            auto icon = assetmanager.getTexture(paramsPtr->image_resource_name);
            r::Rectangle iconsrc = { 0, 0, float(icon.width), float(icon.height) };

            r::Rectangle translatedIconRec = *positionPtr->icon_rec;
            translatedIconRec.x += positionPtr->offset->x + offset.x;
            translatedIconRec.y += positionPtr->offset->y + offset.y;

            r::Color c = *paramsPtr->bgcolor;
            if (paramsPtr->bClicked) c = *paramsPtr->bgclickedcolor;

            r::DrawRectangleRounded(translatedDrawRec, 0.4, 8, c);
            r::DrawRectangleRoundedLinesEx(translatedDrawRec, 0.4, 8, 2, *paramsPtr->linecolor);

            r::DrawTexturePro(icon, iconsrc, translatedIconRec, {0, 0}, 0.0f, *paramsPtr->iconcolor);

            r::Vector2 rt = { translatedIconRec.x + translatedIconRec.width + translatedIconRec.height*1/4, translatedDrawRec.y + translatedDrawRec.height*1/4 };
            r::DrawTextEx(assetmanager.getFont(paramsPtr->font_resource_name, paramsPtr->fontSize), paramsPtr->text.c_str(), { rt.x, rt.y }, paramsPtr->fontSize, 2, *paramsPtr->textcolor);
        }
    }

    r::Vector2& getSize() { return size; }

    void setOffset(r::Vector2 offset) { *positionPtr->offset = offset; }

    r::Rectangle getPosition() { return { positionPtr->offset->x, positionPtr->offset->y, size.x, size.y }; }
    r::Rectangle getPosition(r::Vector2& drawOffset) { return { positionPtr->offset->x+drawOffset.x, positionPtr->offset->y+drawOffset.y, size.x, size.y }; }

    int getType() { return paramsPtr?paramsPtr->type:RLDrawItemType::DIT_NONE; }

    void onEffectFinished(const std::string& ef)
    {
        if (ef.compare("dibmouseover")==0) {
            paramsPtr->type = paramsPtr->type ^ RLDrawItemType::DIT_EFFECT;
        }
    }

    bool processGesture(gestureDataPtr &g, r::Vector2& drawOffset)
    {
        r::Vector2 oo = drawOffset;
        oo.x += positionPtr->offset->x;
        oo.y += positionPtr->offset->y;
        if (paramsPtr->cmdPtr) {
            if (g->g == r::GESTURE_TAP) {
                if (CheckCollisionPointRec(g->touchpos, { oo.x, oo.y, positionPtr->draw_rec->width, positionPtr->draw_rec->height })) {
                    cmdmanager.add(paramsPtr->cmdPtr);
                    return true;
                }
            }
        }
        return false;
    }

    CMDPtr testCommand() {
        CMDPtr cmd;
        if (paramsPtr->cmdPtr)
            if (cmdmanager.test(paramsPtr->cmdPtr)) cmd = paramsPtr->cmdPtr;
        return cmd;
    }

    // draw item params
    RLDrawItemParamsPtr paramsPtr;
    RLDrawItemPositionPtr positionPtr;

    bool bRedraw = false;

    // draw item size
    r::Vector2 size = { 0, 0};
};
typedef std::shared_ptr<RLDrawItem> RLDrawItemPtr;
