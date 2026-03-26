//
// Created by kresi on 16.12.2025..
//

#include "ScreenRenderer.h"
#include "RLPageChooseCreateFile.h"
#include "RLSecondTestPage.h"
#include "RLGlobalParams.h"

#include <iostream>

#include "GestureManager.h"
#include "StringsManager.h"
#include "FileLoader.h"
#include "RLEffect.h"

#ifdef PLATFORM_ANDROID
#include "android/log.h"
#endif


RLPagePtr ScreenRenderer::getCurrentPage()
{
    RLPagePtr pPtr;
    if (currentPage < pages.size()) pPtr = pages[currentPage];
    return pPtr;
}

void ScreenRenderer::addPage(const std::string& name, RLPagePtr page)
{
    pages.emplace_back(page);
    RecalcPageBullets();
}

void ScreenRenderer::setPage(int pagenum)
{
    if (pagenum < pages.size()) {
        if (currentPage != pagenum) {
            auto lp = currentPage;
            lastPage = getCurrentPage();
            currentPage = pagenum;
            auto pPtr = pages[currentPage];
            if (lastPage != pPtr) {
                pPtr->recalcPositions();
                transitionPos = screenW;
                if (pagenum > lp) transitionStep = -20;
                else transitionStep = 20;
            }
        }
    }
}

void ScreenRenderer::nextPage()
{
    if (pages.size() > 1) {
        lastPage = getCurrentPage();
        currentPage = (currentPage + 1) % pages.size();
        auto pPtr = pages[currentPage];
        if (lastPage != pPtr) {
            pPtr->recalcPositions();
            transitionPos = screenW;
            transitionStep = -20;
        }
    }
}

void ScreenRenderer::prevPage()
{
    if (pages.size() > 1) {
        lastPage = getCurrentPage();
        currentPage = (currentPage + pages.size() - 1) % pages.size();
        auto pPtr = pages[currentPage];
        if (lastPage != pPtr) {
            pPtr->recalcPositions();
            transitionPos = screenW;
            transitionStep = 20;
        }
    }
}

void ScreenRenderer::removePage(int pagenum)
{
    if (pagenum < pages.size()) {
        lastPage = getCurrentPage();
        pages.erase(pages.begin() + currentPage);
        if (currentPage >= pages.size()) {
            currentPage = pages.size() - 1;
            auto pPtr = pages[currentPage];
            pPtr->recalcPositions();
            transitionPos = screenW;
            transitionStep = 20;
        }
        RecalcPageBullets();
    }
}

void ScreenRenderer::init(int screenW, int screenH)
{
    this->screenW = screenW;
    this->screenH = screenH;

    assetmanager.clearTextures();
    assetmanager.registerAnimatedGIF("audio-wave.gif");

    if (pages.empty()) {

        // initialize all controls

        auto title = S("ChooseNotebook");
        RLPageChooseFolderPtr pPtr = std::make_shared<RLPageChooseCreateFile>(title, r::Rectangle {0, 0, float(screenW), float(screenH)});
        addPage(title, pPtr);

        title = S("Second page");
        RLSecondTestPagePtr psPtr = std::make_shared<RLSecondTestPage>(
            title, r::Rectangle{0, 0, float(screenW), float(screenH)});
        addPage(title, psPtr);

    } else {
        for (auto &pPtr: pages) {
            pPtr->setPosition({0, 0, float(screenW), float(screenH)});
        }
    }
    r::SetGesturesEnabled(r::GESTURE_TAP|r::GESTURE_DOUBLETAP|r::GESTURE_SWIPE_RIGHT|r::GESTURE_SWIPE_LEFT|r::GESTURE_SWIPE_UP|r::GESTURE_SWIPE_DOWN);
}

void ScreenRenderer::processGestures()
{
    auto g = gesturemanager.getGesture();

    if (!g) {
        if (lastGesture) {
            g = lastGesture;
            lastGesture.reset();
        } else {
            return;
        }
    } else {
#ifdef PLATFORM_ANDROID
        __android_log_write(
                ANDROID_LOG_INFO,
                g->name.c_str(),
                strprintf(
                        "touches:%d, touchpos:(%i,%i), duration:%.03f, angle:%.03f, vector:(%i,%i)",
                        g->touches, g->touchpos.x, g->touchpos.y, g->duration, g->angle,
                        g->vector.x, g->vector.y).c_str()
        );
        if (g->g == r::GESTURE_TAP) {
            lastGesture = g;
            return;
        }
#elif defined PLATFORM_WINDOWS
        r::TraceLog(r::LOG_INFO, g->name.c_str(), " - ", strprintf(
                        "touches:%d, touchpos:(%i,%i), duration:%.03f, angle:%.03f, vector:(%i,%i)",
                        g->touches, g->touchpos.x, g->touchpos.y, g->duration, g->angle,
                        g->vector.x, g->vector.y).c_str());
#endif

        if ((lastGesture) && (g->g == r::GESTURE_HOLD)) {
        } else {
            lastGesture.reset();
        }
    }

    auto pPtr = getCurrentPage();
    if (pPtr) pPtr->processGesture(g);

    if (g->g == r::GESTURE_SWIPE_LEFT) {
        nextPage();
    }
    else if (g->g == r::GESTURE_SWIPE_RIGHT) {
        prevPage();
    }
    else if ((g->g == r::GESTURE_TAP) && (page_bullets.size())) {
        for (auto & pb : page_bullets) {
            if (r::CheckCollisionPointCircle(g->touchpos, { float(pb.x), float(pb.y)}, pb.radius)) {
                setPage(pb.pageid);
                return;
            }
        }
    }

}

bool ScreenRenderer::processCommands()
{
    fileloader.step();

    effectsmanager.step();

    auto pPtr = getCurrentPage();
    if (pPtr) return pPtr->processCommands();

    return false;
}

bool ScreenRenderer::preDraw()
{
    processCommands();

    processGestures();

    auto pPtr = getCurrentPage();
    if (pPtr) return pPtr->preDraw();

    return false;
}

void ScreenRenderer::draw()
{
    // set global params
    rl_global_params.mouse_pos = r::GetMousePosition();

    auto pPtr = getCurrentPage();

    if (pPtr) {

        if ((drawTexture.texture.width != screenW) || (drawTexture.texture.height!=screenH)) {
            if (drawTexture.texture.height) r::UnloadRenderTexture(drawTexture);
            drawTexture = r::LoadRenderTexture(int(screenW), int(screenH));
        }

        r::BeginTextureMode(drawTexture);

        if (lastPage && (transitionStep != 0)) {
            if (std::abs(transitionPos) < 10) {
                lastPage.reset();
                transitionPos = 0;
                transitionStep = 0;
            } else {
                if (transitionPos < 0) {
                    transitionStep /= 2;
                    transitionPos += std::abs(transitionStep);
                } else if (transitionPos < std::abs(transitionStep)) {
                    transitionStep /= 2;
                    transitionPos -= std::abs(transitionStep);
                } else {
                    transitionPos -= std::abs(transitionStep);
                    transitionStep *= 2;
                }
                if (transitionStep > 0) {
                    pPtr->draw({-transitionPos, 0});
                    lastPage->draw({ screenW - transitionPos, 0 });
                } else {
                    pPtr->draw({transitionPos, 0});
                    lastPage->draw({ -screenW + transitionPos, 0 });
                }
            }
        } else {
            pPtr->draw({ 0, 0 });
        }

        for (auto & pb : page_bullets) {
            r::DrawCircle(pb.x, pb.y, pb.radius, pb.pageid == currentPage ? r::Color({ 90, 150, 90, 255 }) : r::Color({ 90, 90, 90, 150 }));
            r::DrawCircleLines(pb.x, pb.y, pb.radius, r::WHITE);
        }

        r::EndTextureMode();

        r::Rectangle brec = { 0, 0, (float)drawTexture.texture.width, -(float)drawTexture.texture.height };
        r::DrawTextureRec(drawTexture.texture, brec, r::Vector2 { 0,0 }, r::WHITE);
    }
}

void ScreenRenderer::RecalcPageBullets()
{
    page_bullets.clear();
    if (pages.size()>1) {
        int m = 50;
        int rr = 15;
        int x = int(0.5f * screenW - (0.5f * (pages.size() * rr + (pages.size()-1)*m))) ;
        int y = screenH * 0.96;
        for (int i = 0; i < pages.size(); i++) {
            page_bullets.emplace_back(PageBulletPos { i, x, y, rr});
            x += m;
        }
    }
}
