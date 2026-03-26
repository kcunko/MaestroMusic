//
// Created by kresi on 16.12.2025..
//

#ifndef MaestroRLTemplate_RLFILELISTBROWSER_H
#define MaestroRLTemplate_RLFILELISTBROWSER_H

#include "RLListBrowser.h"
#include "FileLoader.h"

class RLFileListBrowser : public RLListBrowser {
public:
    RLFileListBrowser(RLDrawItemParamsPtr paramsPtr, const std::string& item_bg_asset_id, const std::string& font_asset_id, int default_line_height = 90) : RLListBrowser(paramsPtr, item_bg_asset_id, font_asset_id, default_line_height) {
        this->font_asset_id = font_asset_id;
    }

    void setFolderCmd(FLCommandPtr cmd)
    {
        listFolderCmdPtr = cmd;
    }

    CMDPtr processCommands()
    {
        CMDPtr result;
        if (listFolderCmdPtr) {
            if (listFolderCmdPtr->status == FLStatus::SUCCESS) {
                std::vector<std::shared_ptr<void>> flist;
                for (auto & f : listFolderCmdPtr->files) {
                    flist.emplace_back(f);
                }
                setList(flist);
                //result = listFolderCmdPtr;
                listFolderCmdPtr.reset();
            } else if (listFolderCmdPtr->status == FLStatus::FAILED) {
                //result = listFolderCmdPtr;
                listFolderCmdPtr.reset();
            }
        }

        return RLListBrowser::processCommands();
    }

    void on_click_item(RLListItem& i) override
    {
        std::shared_ptr<FLFileInfo> fiPtr = std::static_pointer_cast<FLFileInfo>(i.data);
        std::string name = fiPtr->name;
        listFolderCmdPtr = fileloader.listFolder(fiPtr->gdid);
    }

    bool preDraw(r::Vector2 offset) {

        for (auto d : drawitems) {
            if (d->preDraw( offset )) bRefreshTargetTexture = true;
        }

        if (fileloader.getStatus() == FLStatus::IN_PROCESS) {
            // render in process gif
            r::Texture2D t;
            if (assetmanager.getAnimatedGIF("audio-wave.gif", t)) {
                targetSize.y = t.height*2 + 20;
                if ((targetTexture.texture.width != targetSize.x) ||
                    (targetTexture.texture.height != targetSize.y)) {
                    if (targetTexture.texture.height) r::UnloadRenderTexture(targetTexture);
                    targetTexture = r::LoadRenderTexture(int(targetSize.x), int(targetSize.y));
                }
                r::BeginTextureMode(targetTexture);
                r::ClearBackground(r::WHITE);
                r::Rectangle r = {0, 0, float(t.width), float(t.height)};
                r::Rectangle r2 = {0, 0, float(t.width*2), float(t.height*2)};
                r::DrawTexturePro(t, r, r2,{-float(targetTexture.texture.width - r2.width) / 2, 10}, 0.0f, r::WHITE);
                r::EndTextureMode();
                render();
                bRefreshTargetTexture = false;
                bRefreshDrawTexture = false;
                return true;
            }
        }

        if (bRefreshTargetTexture) {
            render_target();
            render();
            bRefreshTargetTexture = false;
            bRefreshDrawTexture = false;
            return true;
        }
        if (bRefreshDrawTexture) {
            render();
            bRefreshDrawTexture = false;
            return true;
        }
        return false;
    }

protected:
    void render_item(RLListItem& i, r::Texture2D& item_bg_img) override {
        int lh = getLineHeight();
        std::shared_ptr<FLFileInfo> fiPtr = std::static_pointer_cast<FLFileInfo>(i.data);

        float dx = lh*0.5;

        r::Rectangle source = { 0, 0, float(item_bg_img.width), float(item_bg_img.height) };

        std::string txt = fiPtr->name;

        if (fiPtr->bFolder) {

            if (source.width) {
                r::DrawTexturePro(item_bg_img, source, i.pos, {0, 0}, 0.0f, r::WHITE);
            } else {
                r::DrawRectangleRounded(i.pos, 0.4, 8, r::WHITE);
                r::DrawRectangleRoundedLinesEx(i.pos, 0.4, 8, 2, r::GRAY);
            }

            auto folder_icon =  assetmanager.getTexture("folder.png");
            float tmph = lh * 0.75;
            float z = folder_icon.height / tmph;
            float w = folder_icon.width / z;
            r::DrawTexturePro(
                    folder_icon,
                    { 0, 0, float(folder_icon.width), float(folder_icon.height) },
                    { i.pos.x + dx, i.pos.y + float(lh*0.15), w, tmph },
                    { 0, 0 },
                    0,
                    r::WHITE
            );
            dx += w + dx;
        } else {
            r::DrawRectangleRounded(i.pos, 0.4, 8, {255,255,200,255});
            r::DrawRectangleRoundedLinesEx(i.pos, 0.4, 8, 2, {220,220,220,255 });

            if (fiPtr->size>0) {
                txt += " (" + toSizeStr(1.0f*fiPtr->size) + ")";
            }

        }

        r::DrawTextEx(assetmanager.getFont(font_asset_id, 32), txt.c_str(), { i.pos.x + dx, i.pos.y + float(lh*0.15) }, lh*2/3, 2, r::BLACK);
    }

    std::string font_asset_id;

    FLCommandPtr listFolderCmdPtr;

};
typedef std::shared_ptr<RLFileListBrowser> RLFileListBrowserPtr;

#endif //MaestroRLTemplate_RLFILELISTBROWSER_H
