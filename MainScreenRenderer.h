//
// Created by kresi on 16.12.2025..
//

#ifndef _MAINSCREENRENDERER_H
#define _MAINSCREENRENDERER_H

#include "ScreenRenderer.h"
#include "commands.h"

class MainScreenRenderer : public ScreenRenderer {
public:
    bool preDraw();
    void shutdown();

protected:
    void initializePages() override;

    void initializePracticePages();

    void initializeGamePage();

private:
    void handleGameCommand(CmdID command);
    void startSoloGame();
    void startMultiplayerGame(bool bTeams = false);
    void requestMainMenu();
    void replacePages();

    bool mainMenuRequested = false;
};


#endif //MaestroRLTemplate_SCREENRENDERER_H
