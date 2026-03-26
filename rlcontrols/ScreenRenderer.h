//
// Created by kresi on 16.12.2025..
//

#ifndef MaestroRLTemplate_SCREENRENDERER_H
#define MaestroRLTemplate_SCREENRENDERER_H

#include <vector>
#include <utility>

#include "RLBaseControl.h"
#include "RLPage.h"

typedef struct PageBulletPos {
    int pageid;
    int x;
    int y;
    int radius;
} PageBulletPos;

class ScreenRenderer {
public:
    void init(int screenW, int screenH);

    bool preDraw();
    void processGestures();
    bool processCommands();
    void draw();

    RLPagePtr getCurrentPage();
    void addPage(const std::string& name, RLPagePtr page);
    void setPage(int pagenum = 0);
    void nextPage();
    void prevPage();
    void removePage(int pagenum);

protected:

    void RecalcPageBullets();

    int screenW = 0;
    int screenH = 0;

    gestureDataPtr lastGesture;

    int bShowTabs = -1;
    std::chrono::time_point<std::chrono::steady_clock> ShowTabs;

    int bShowDots = -1;
    std::chrono::time_point<std::chrono::steady_clock> ShowDots;

    std::vector<RLPagePtr> pages;
    int currentPage = 0;

    RLPagePtr lastPage;
    float transitionPos  = 0;
    float transitionStep = 0;
    std::vector<PageBulletPos> page_bullets;

    r::RenderTexture2D drawTexture;

};


#endif //MaestroRLTemplate_SCREENRENDERER_H
