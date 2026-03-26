//
// Created by kresi on 17.1.2026..
//

#include "RLPage.h"

RLPage::RLPage(const std::string& name, r::Rectangle position, bool bLeftRightFirst, r::Color default_bg_color) : name(name), position(position), bLeftRightFirst(bLeftRightFirst), default_bg_color(default_bg_color)
{
    controls[RLPlacement::PL_LEFT] = {};
    controls[RLPlacement::PL_RIGHT] = {};
    controls[RLPlacement::PL_TOP] = {};
    controls[RLPlacement::PL_BOTTOM] = {};
    controls[RLPlacement::PL_MIDDLE] = {};
    controls[RLPlacement::PL_OVERLAPPED | RLPlacement::PL_LEFT] = {};
    controls[RLPlacement::PL_OVERLAPPED | RLPlacement::PL_RIGHT] = {};
    controls[RLPlacement::PL_OVERLAPPED | RLPlacement::PL_TOP] = {};
    controls[RLPlacement::PL_OVERLAPPED | RLPlacement::PL_BOTTOM] = {};
    controls[RLPlacement::PL_OVERLAPPED | RLPlacement::PL_MIDDLE] = {};
}

bool RLPage::addControl(RLBaseControlPtr control, int placement)
{
    if ((placement & RLPlacement::PL_MIDDLE) && (controls[placement].size()>0)) return false; // only one middle permitted
    controls[placement].emplace_back(control);
    bRecalcPositions = true;
    return true;
}

void RLPage::setPosition(r::Rectangle pos)
{
    position = pos;
    recalcPositions();
}

void RLPage::recalcPositions()
{
    control_positions.clear();

    int modes[2] = { 0, RLPlacement::PL_OVERLAPPED};

    for (int m = 0; m < 2; m++) {

        auto mode = modes[m];

        int top = 0;
        int bottom = 0;
        int left = 0;
        int right = 0;

        int leftrightcount = controls[RLPlacement::PL_LEFT | mode].size() | controls[RLPlacement::PL_RIGHT | mode].size();
        int middlecount = controls[RLPlacement::PL_MIDDLE | mode].size();
        int topbottomcount = controls[RLPlacement::PL_TOP | mode].size() |controls[RLPlacement::PL_BOTTOM | mode].size();

        if (bLeftRightFirst) {

            // **********************************************************************************************
            // left-right first

            {
                int placements[2] = { RLPlacement::PL_LEFT | mode, RLPlacement::PL_RIGHT | mode };
                for (int pl=0; pl<2; pl++) {
                    for (auto & c : controls[placements[pl]]) {
                        auto newdim = c->setDimensions({ position.width - left - right, position.height }, true, false);
                        auto p = position;
                        if (placements[pl] & RLPlacement::PL_LEFT) {
                            p.x += left;
                            p.width = newdim.x;
                            left += p.width;
                        } else { // right
                            p.x += position.width - left - newdim.x;
                            p.width = newdim.x;
                            right += p.width;
                        }
                        control_positions[c] = p;
                    }
                }
            }

            {
                int placements[2] = { RLPlacement::PL_TOP | mode, RLPlacement::PL_BOTTOM | mode };
                for (int pl=0; pl<2; pl++) {
                    for (auto & c : controls[placements[pl]]) {
                        auto newdim = c->setDimensions({ position.width - left - right, position.height - top - bottom }, false, true);
                        auto p = position;
                        if (placements[pl] & RLPlacement::PL_TOP) {
                            p.x += left;
                            p.width = position.width - left - right;
                            p.y += top;
                            p.height = newdim.y;
                            top += p.height;
                        } else { // right
                            p.x += left;
                            p.width = position.width - left - right;
                            p.y += position.height - bottom - newdim.y;
                            p.height = newdim.y;
                            bottom += p.height;
                        }
                        control_positions[c] = p;
                    }
                }
            }

            if (middlecount>0) {
                for (auto & c : controls[RLPlacement::PL_MIDDLE | mode]) {
                    auto p = position;
                    p.x += left;
                    p.width = position.width - left - right;
                    p.y += top;
                    p.height = position.height - top - bottom;
                    auto newdim = c->setDimensions({ p.width, p.height }, false, true);

                    if ((mode == RLPlacement::PL_OVERLAPPED) && (newdim.y < p.height)) {
                        auto d = (p.height - newdim.y)/2;
                        p.y += d;
                        p.height = newdim.y;
                    }

                    control_positions[c] = p;
                }
            }

        } else {

            // **********************************************************************************************
            // top-bottom first

            {
                int placements[2] = { RLPlacement::PL_TOP | mode, RLPlacement::PL_BOTTOM | mode};
                for (int pl=0; pl<2; pl++) {
                    for (auto & c : controls[placements[pl]]) {
                        auto newdim = c->setDimensions({ position.width, position.height - top - bottom }, false, true);
                        auto p = position;
                        if (placements[pl] & RLPlacement::PL_TOP) {
                            p.y += top;
                            p.height = newdim.y;
                            top += p.height;
                        } else { // right
                            p.y += position.height - bottom - newdim.y;
                            p.height = newdim.y;
                            bottom += p.height;
                        }
                        control_positions[c] = p;
                    }
                }
            }

            {
                int placements[2] = { RLPlacement::PL_LEFT | mode, RLPlacement::PL_RIGHT | mode };
                for (int pl=0; pl<2; pl++) {
                    for (auto & c : controls[placements[pl]]) {
                        auto newdim = c->setDimensions({ position.width - left - right, position.height - top - bottom }, true, false);
                        auto p = position;
                        if (placements[pl] & RLPlacement::PL_LEFT) {
                            p.x += left;
                            p.width = newdim.x;
                            p.y += top;
                            p.height = position.height - top - bottom;
                            left += p.width;
                        } else { // right
                            p.x += position.width - left - newdim.x;
                            p.width = newdim.x;
                            p.y += top;
                            p.height = position.height - top - bottom;
                            right += p.width;
                        }
                        control_positions[c] = p;
                    }
                }
            }

            if (middlecount>0) {
                for (auto & c : controls[RLPlacement::PL_MIDDLE | mode]) {
                    auto p = position;
                    p.x += left;
                    p.width = position.width - left - right;
                    p.y += top;
                    p.height = position.height - top - bottom;
                    auto newdim = c->setDimensions({ p.width, p.height }, false, true);

                    if ((mode == RLPlacement::PL_OVERLAPPED) && (newdim.y < p.height)) {
                        auto d = (p.height - newdim.y)/2;
                        p.y += d;
                        p.height = newdim.y;
                    }

                    control_positions[c] = p;
                }
            }
        }

    }

    bRecalcPositions = false;
}

bool RLPage::preDraw()
{
    if (bRecalcPositions) {
        recalcPositions();
    }
    bool bResult = false;
    for (auto & c : controls) {
        if (c.first & RLPlacement::PL_OVERLAPPED) continue;
        for (auto & cc : c.second) {
            auto p = control_positions[cc];
            if (cc->preDraw({p.x, p.y})) bResult = true;
        }
    }
    for (auto & c : controls) {
        if (!(c.first & RLPlacement::PL_OVERLAPPED)) continue;
        for (auto & cc : c.second) {
            auto p = control_positions[cc];
            if (cc->preDraw({p.x, p.y})) bResult = true;
        }
    }
    return bResult;
}

bool RLPage::processGesture(gestureDataPtr& g)
{
    for (auto & c : controls) {
        if (!(c.first & RLPlacement::PL_OVERLAPPED)) continue;
        for (auto & cc : c.second) {
            auto cp = control_positions[cc];
            if (cc->processGesture(g, { cp.x, cp.y } )) {
                return true;
            }
        }
    }
    for (auto & c : controls) {
        if (c.first & RLPlacement::PL_OVERLAPPED) continue;
        for (auto & cc : c.second) {
            auto cp = control_positions[cc];
            if (cc->processGesture(g, { cp.x, cp.y } )) {
                return true;
            }
        }
    }
    if (g->g == r::GESTURE_TAP) {
        for (auto & c : controls) {
            for (auto & cc : c.second) {
                cc->ShowIfAutohide(false, true);
            }
        }
    }
    return false;
}

void RLPage::draw(r::Vector2 offset)
{

    // clear page
    r::DrawRectangleRec({offset.x, offset.y, position.width, position.height},  default_bg_color);

    for (auto & c : controls) {
        if (!(c.first & RLPlacement::PL_OVERLAPPED))
            for (auto & cc : c.second) {
                auto p = control_positions[cc];
                cc->draw(p.x+offset.x, p.y+offset.y);
            }
    }
    for (auto & c : controls) {
        if (c.first & RLPlacement::PL_OVERLAPPED)
            for (auto & cc : c.second) {
                auto p = control_positions[cc];
                cc->draw(p.x+offset.x, p.y+offset.y);
            }
    }
}