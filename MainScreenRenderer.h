//
// Created by kresi on 16.12.2025..
//

#ifndef _MAINSCREENRENDERER_H
#define _MAINSCREENRENDERER_H

#include "ScreenRenderer.h"
#include "commands.h"
#include "InstrumentLibrary.h"

class MainScreenRenderer : public ScreenRenderer {
public:
    bool preDraw();
    void shutdown();

protected:
    void initializePages() override;

private:
    enum class PageRequest { None, MainMenu, Playground };
    void initializePlayground();
    void replacePages();

    PageRequest pendingPage = PageRequest::None;
    std::unique_ptr<audio::InstrumentLibrary> instrumentLibrary;
};


#endif //MaestroRLTemplate_SCREENRENDERER_H
