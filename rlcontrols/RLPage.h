//
// Created by kresi on 17.1.2026..
//

#ifndef MaestroRLTemplate_RLPAGE_H
#define MaestroRLTemplate_RLPAGE_H

#include <string>
#include <vector>
#include <memory>

#include "RLBaseControl.h"

class RLPage {
public:
    RLPage(const std::string& name, r::Rectangle position, bool bLeftRightFirst = true, r::Color default_bg_color = r::WHITE);

    bool addControl(RLBaseControlPtr control, int placement = RLPlacement::PL_MIDDLE);

    void setPosition(r::Rectangle pos);
    void recalcPositions();
    bool preDraw();
    bool processGesture(gestureDataPtr& g);
    virtual bool processCommands() = 0;
    void draw(r::Vector2 offset);

    bool bLeftRightFirst;

    bool bRecalcPositions = false;
    r::Rectangle position;

    std::string name;
    std::map<int, std::vector<RLBaseControlPtr>> controls;
    std::map<RLBaseControlPtr, r::Rectangle> control_positions;

    r::Color default_bg_color;
};
typedef std::shared_ptr<RLPage> RLPagePtr;


#endif //MaestroRLTemplate_RLPAGE_H
