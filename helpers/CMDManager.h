//
// Created by kresi on 13.12.2025..
//

#ifndef MaestroRLTemplate_CMDManager_H
#define MaestroRLTemplate_CMDManager_H

#include <string>
#include <map>
#include <memory>

#include "AssetManager.h"

typedef enum CmdID {
    CMD_CHOOSE_FILE = 1,
    CMD_REMOVE      = 2,
    GOOGLE_DRIVE = 2,
    DEVICE_MEMORY = 3
} CmdID;

class CMD;
typedef std::shared_ptr<CMD> CMDPtr;

class CMD {
public:
    CMD(CmdID id, const std::string& text="", const std::string& iconid="", int dataint = -1)
    {
        this->id = id;
        this->text = text;
        this->iconid = iconid;
        this->data_int = dataint;
    }

    r::Texture2D getIcon() {
        return assetmanager.getTexture(iconid);
    }

    void Click( bool bClick = true) { bClicked = bClick; }

    bool getClick() { return bClicked; }

    CMDPtr clone() {
        auto cmd = std::make_shared<CMD>(id);
        cmd->id = id;
        cmd->text = text;
        cmd->iconid = iconid;
        cmd->pos = pos;
        cmd->iconpos = iconpos;
        cmd->bClicked = bClicked;
        cmd->data_int = data_int;
        return cmd;
    }

    CmdID id;
    std::string text;
    std::string iconid;
    r::Rectangle pos;
    r::Rectangle iconpos;
    bool bClicked = false;
    int data_int = -1;
};


class CMDManager {

public:

    static CMDManager& instance()
    {
        static CMDManager instance;
        return instance;
    }

    void add(CMDPtr cmd)
    {
        if (std::find(cmds.begin(), cmds.end(), cmd) == cmds.end())
            cmds.emplace_back(cmd);
    }

    bool test(CMDPtr cmd)
    {
        CMDPtr res;
        auto it = std::find(cmds.begin(), cmds.end(), cmd);
        if (it != cmds.end()) {
            cmds.erase(it);
            return true;
        }
        return false;
    }

private:
    std::vector<CMDPtr> cmds;
};

#define cmdmanager CMDManager::instance()

#endif //MaestroRLTemplate_ASSETMANAGER_H
