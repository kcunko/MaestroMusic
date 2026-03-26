//
// Created by kresi on 17.12.2025..
//

#ifndef MaestroRLTemplate_GESTUREMANAGER_H
#define MaestroRLTemplate_GESTUREMANAGER_H

#include <memory>
#include <iostream>

namespace r {
#include "raylib.h"
}

typedef struct gestureData {
    r::Vector2 touchpos;
    int touches = 0;
    r::Vector2 vector = { 0, 0 };
    float angle = 0;
    float duration = 0;
    int g = r::GESTURE_NONE;
    std::string name;
    std::chrono::steady_clock::time_point time;
} gestureData;
typedef std::shared_ptr<gestureData> gestureDataPtr;

class GestureManager {
public:

    static GestureManager& instance()
    {
        static GestureManager instance;
        return instance;
    }

    gestureDataPtr getGesture() {

        gestureDataPtr g;

        auto gesture = r::GetGestureDetected();

        if (gesture == r::GESTURE_NONE) {
            return g;
        }

        g.reset(new gestureData);
        g->time = std::chrono::steady_clock::now();
        g->g = gesture;
        g->touches = r::GetTouchPointCount();
        if (g->touches > 0) {
            g->touchpos = r::GetTouchPosition(0);
        } else {
            g->touchpos = r::GetMousePosition();;
        }

        std::string gname;

        switch (gesture) {
            case r::GESTURE_TAP:
                gname = "TAP";
                g->duration = 0;
                g->duration = 0;
                break; // ignore tap
            case r::GESTURE_DOUBLETAP:
                gname = "DOUBLE TAP";
                g->g = r::GESTURE_TAP;
                break;
            case r::GESTURE_HOLD:
                gname = "HOLD";
                g->duration = r::GetGestureHoldDuration();
                break;
            case r::GESTURE_DRAG:
                gname = "DRAG";
                g->vector = r::GetGestureDragVector();
                g->angle = r::GetGestureDragAngle();
                break;
            case r::GESTURE_SWIPE_LEFT:
                gname = "SWIPE LEFT";
                g->vector = r::GetGestureDragVector();
                g->angle = r::GetGestureDragAngle();
                break;
            case r::GESTURE_SWIPE_RIGHT:
                gname = "SWIPE RIGHT";
                g->vector = r::GetGestureDragVector();
                g->angle = r::GetGestureDragAngle();
                break;
            case r::GESTURE_SWIPE_UP:
                gname = "SWIPE UP";
                g->vector = r::GetGestureDragVector();
                g->angle = r::GetGestureDragAngle();
                break;
            case r::GESTURE_SWIPE_DOWN:
                gname = "SWIPE DOWN";
                g->vector = r::GetGestureDragVector();
                g->angle = r::GetGestureDragAngle();
                break;
            case r::GESTURE_PINCH_IN:
                gname = "PINCH IN";
                g->vector = r::GetGesturePinchVector();
                g->angle = r::GetGesturePinchAngle();
                break;
            case r::GESTURE_PINCH_OUT:
                gname = "PINCH OUT";
                g->vector = r::GetGesturePinchVector();
                g->angle = r::GetGesturePinchAngle();
                break;
        }
        g->name = gname;
        std::cout << g->name << std::endl;
        return g;
    }
};

#define gesturemanager GestureManager::instance()

#endif //MaestroRLTemplate_GESTUREMANAGER_H
