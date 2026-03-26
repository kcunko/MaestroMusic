//
// Created by kresi on 17.1.2026..
//

#ifndef MaestroRLTemplate_RLPAGECHOOSEFOLDER_H
#define MaestroRLTemplate_RLPAGECHOOSEFOLDER_H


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


class RLPageChooseCreateFile : public RLPage{

public:
    RLPageChooseCreateFile(const std::string& name, r::Rectangle position) : RLPage(name, position) {

        const std::string& tbs = strprintf(
            R"(<div align="center" padding="10px" bgcolor="skyblue"><img name="MaestroMusic.png" height="80"/><text font="comicbd.ttf" height="70" bgcolor="black" padding-left="15px">%s %s</text></div>)",
            APP_NAME, APP_VERSION
            );
        titleBannerPtr = std::make_shared<RLXMLControl>(tbs);
        addControl(titleBannerPtr, RLPlacement::PL_TOP);

        const std::string& mbs = strprintf(
            R"(<div align="center" padding="60px" bgcolor="235,250,225"><text font="comicbd.ttf" height="50" align="center">%s.</text></div>)",
            S("SELECTFOLDER").c_str()
        );
        messageBannerPtr = std::make_shared<RLXMLControl>(mbs);
        addControl(messageBannerPtr, RLPlacement::PL_TOP);

        const std::string& gbs = R"(<div align="center" padding="60px" color="235,225,250"><agif name="audio-wave.gif" height="100" /></div>)";
        agifBannerPtr = std::make_shared<RLXMLControl>(gbs);
        addControl(agifBannerPtr, RLPlacement::PL_TOP);

        const std::string& bbs = strprintf(
        R"(<div align="center" padding="30px" bgcolor="230,230,255"><button icon="tablet.png" font="comicbd.ttf" cmd="ChooseFile" height="80">%s</button></div>)",
            S("AddNotebook").c_str()
        );
        buttonBannerPtr = std::make_shared<RLXMLControl>(bbs);
        addControl(buttonBannerPtr, RLPlacement::PL_TOP);

        const std::string& fbmb = R"(<div align="center" padding="30px" bgcolor="0,0,0,200" padding="50px" margin="50px" roundrec="true" autohide="10"><button icon="tablet.png" cmd="ChooseFile" height="80" bgcolor="0,0,0,200"></button><button icon="folder.png" cmd="ChooseFile" height="80" bgcolor="0,0,0,200"></button><button icon="trash-bin.png" cmd="ChooseFile" height="80" bgcolor="0,0,0,200"></button></div>)";
        floatingButtonMenuBannerPtr = std::make_shared<RLXMLControl>(fbmb);
        addControl(floatingButtonMenuBannerPtr, RLPlacement::PL_BOTTOM | RLPlacement::PL_OVERLAPPED);

        RLDrawItemParamsPtr paramsPtr = std::make_shared<RLDrawItemParams>();
        *paramsPtr->bgcolor = r::WHITE;

        float m = 30;
        paramsPtr->padding_bottom = m;
        paramsPtr->padding_top = m;
        paramsPtr->padding_left = m;
        paramsPtr->padding_right = m;

        notebooksListPtr = std::make_shared<RLFileListBrowser>(paramsPtr, "planck.png", "comic.ttf", 80);
        setFileList();

        auto cmd = std::make_shared<CMD>(CmdID::CMD_REMOVE);
        notebooksListPtr->addListItemButton(cmd, "trash-bin.png", { 255, 150, 150, 150 });

        addControl(notebooksListPtr, RLPlacement::PL_MIDDLE);
        recalcPositions();

        RLEffectPtr ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(titleBannerPtr->drawRectPtr, 1180);
        effectsmanager.add("unfoldtitle", ePtr, std::bind(&RLPageChooseCreateFile::onEffectFinished, this, "unfoldtitle"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(messageBannerPtr->drawRectPtr, 990);
        effectsmanager.add("unfoldmessage", ePtr, std::bind(&RLPageChooseCreateFile::onEffectFinished, this, "unfoldmessage"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(agifBannerPtr->drawRectPtr, 1990);
        effectsmanager.add("unfoldagif", ePtr, std::bind(&RLPageChooseCreateFile::onEffectFinished, this, "unfoldagif"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(buttonBannerPtr->drawRectPtr, 750);
        effectsmanager.add("unfoldbutton", ePtr, std::bind(&RLPageChooseCreateFile::onEffectFinished, this, "unfoldbutton"));

        ePtr = std::make_shared<RLEffect>(ACCELERATED);
        ePtr->unfoldTop(notebooksListPtr->drawRectPtr, 1320);
        effectsmanager.add("unfoldnotebook", ePtr, std::bind(&RLPageChooseCreateFile::onEffectFinished, this, "unfoldnotebook"));
    }

    void onEffectFinished(const std::string& ef)
    {
    }

    void setFileList() {
        std::map<std::string, std::string> vals;
        syssettings.getStrMap("notebooks", vals);

        std::vector<std::shared_ptr<void>> flist;
        for (auto & item : vals) {
            auto fi = std::make_shared<FLFileInfo>(item.first, item.second,30, "folder");
            flist.emplace_back(fi);
        }
        notebooksListPtr->setList(flist);
    }

    bool processCommands() override {
        auto cmdPtr = buttonBannerPtr->processCommands();
        if (cmdPtr) {
            switch (cmdPtr->id) {
                case CMD_CHOOSE_FILE:
                    cmdChooseFile = fileloader.chooseFile(
                        "",
                        "MaestroRLTemplate.msbook",
                        S("ChooseNotebook"),
                        S("SelectCreate"),
                        S("ExtensionRegistrationName")+"/*.msbook"
                    );
                    break;
            }
            return true;
        }

        if (cmdChooseFile) {
            if (cmdChooseFile->status == FLStatus::SUCCESS) {
                syssettings.set("current_notebook", cmdChooseFile->strresult);
                std::map<std::string, std::string> vals;
                syssettings.getStrMap("notebooks", vals);
                std::string fname = cmdChooseFile->strresult;
                auto pos  = fname.rfind('/');
                if (pos == std::string::npos)
                    pos = fname.rfind('\\');
                if (pos != std::string::npos) {
                    fname = fname.substr(pos+1 );
                }
                pos = fname.rfind('.');
                if (pos != std::string::npos) {
                    fname = fname.substr(0, pos);
                }
                vals[fname] = cmdChooseFile->strresult;
                syssettings.set("notebooks", vals);
                setFileList();
                recalcPositions();
                cmdChooseFile.reset();
            } else if (cmdChooseFile->status == FLStatus::FAILED) {
                cmdChooseFile.reset();
            }
        }

        cmdPtr = notebooksListPtr->processCommands();
        if (cmdPtr) {
            if (cmdPtr->id == CmdID::CMD_REMOVE) {
                std::map<std::string, std::string> vals;
                syssettings.getStrMap("notebooks", vals);

                int pos = 0;
                for (auto i = vals.begin(); i!=vals.end(); i++) {
                    if (pos == cmdPtr->data_int) {
                        vals.erase(i);
                        break;
                    }
                    pos++;
                }

                syssettings.set("notebooks", vals);
                setFileList();
                recalcPositions();
            }
        }
        return false;
    }

protected:
    RLXMLControlPtr titleBannerPtr;
    RLXMLControlPtr messageBannerPtr;
    RLXMLControlPtr agifBannerPtr;
    RLXMLControlPtr buttonBannerPtr;
    RLXMLControlPtr floatingButtonMenuBannerPtr;
    RLFileListBrowserPtr notebooksListPtr;

    FLCommandPtr cmdChooseFile;
};
typedef std::shared_ptr<RLPageChooseCreateFile> RLPageChooseFolderPtr;


#endif //MaestroRLTemplate_RLPAGECHOOSEFOLDER_H
