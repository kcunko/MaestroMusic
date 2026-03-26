//
// Created by kresi on 19.2.2026..
//
#pragma once

#ifndef MaestroRLTemplate_RLEFFECT_H
#define MaestroRLTemplate_RLEFFECT_H

#include <cstdlib>
#include <functional>

namespace r {
#include <raylib.h> // This header can replace 'raylib.h' and includes additional functions related to Android.
}
#include "Settings.h"

typedef enum {
    TRANSLATE_COLOR,
    TRANSLATE_VECTOR,
    TRANSLATE_RECTANGLE,
} RLTranslationType;

typedef enum {
    LINEAR,
    ACCELERATED,
} RLTranslationStepsMode;

typedef std::shared_ptr<r::Rectangle> RectanglePtr;
typedef std::shared_ptr<r::Vector2> Vector2Ptr;
typedef std::shared_ptr<r::Color> ColorPtr;

class RLTranslation {
public:

    RLTranslation(ColorPtr colorPtr, r::Color dest, int timems, RLTranslationStepsMode sm = LINEAR)
    {
        float steps = (timems / 1000.0f) * float(syssettings.getInt("FPS"));

        type = TRANSLATE_COLOR;

        stepsmode = sm;

        this->cPtr = colorPtr;

        target = { float(dest.r), float(dest.g), float(dest.b), float(dest.a) };

        stepvalue = {
            float(dest.r - colorPtr->r) / steps,
            float(dest.g - colorPtr->g) / steps,
            float(dest.b - colorPtr->b) / steps,
            float(dest.a - colorPtr->a) / steps
        };
    }

    RLTranslation(Vector2Ptr vecPtr, r::Vector2 dest, int timems, RLTranslationStepsMode sm) {
        float steps = (timems / 1000.0f) * float(syssettings.getInt("FPS"));

        type = TRANSLATE_VECTOR;

        stepsmode = sm;

        vPtr = vecPtr;

        target = { dest.x, dest.y, 0, 0 };

        if (stepsmode == LINEAR) {
            stepvalue = {
                (dest.x - vPtr->x) / steps,
                (dest.y - vPtr->y) / steps,
                0,
                0,
            };
        } else if (stepsmode == ACCELERATED) {
            float d = float(pow(acceleration, steps) - 1);
            stepvalue = {
                (dest.x - vPtr->x) / d,
                (dest.y - vPtr->y) / d,
                0,
                0,
            };
        }
    }

    RLTranslation(RectanglePtr recPtr, r::Rectangle dest, int timems, RLTranslationStepsMode sm)
    {
        float steps = (timems / 1000.0f) * float(syssettings.getInt("FPS"));

        type = TRANSLATE_RECTANGLE;

        stepsmode = sm;

        rPtr = recPtr;

        target = { dest.x, dest.y, dest.width, dest.height };

        if (stepsmode == LINEAR) {
            stepvalue = {
                (dest.x - rPtr->x) / steps,
                (dest.y - rPtr->y) / steps,
                (dest.width - rPtr->width) / steps,
                (dest.height - rPtr->height) / steps,
            };
        } else if (stepsmode == ACCELERATED) {
            float d = float(pow(acceleration, steps) - 1);
            stepvalue = {
                (dest.x - rPtr->x) / d,
                (dest.y - rPtr->y) / d,
                (dest.width - rPtr->width) / d,
                (dest.height - rPtr->height) / d,
            };
        }
    }

    ~RLTranslation() {
        if (bLeaveAsIs) return;
        if (type == TRANSLATE_COLOR) {
            cPtr->r = (unsigned char) target.x;
            cPtr->g = (unsigned char) target.y;
            cPtr->b = (unsigned char) target.z;
            cPtr->a = (unsigned char) target.w;
        } else if (type == TRANSLATE_VECTOR) {
            vPtr->x = target.x;
            vPtr->y = target.y;
        } else if (type == TRANSLATE_RECTANGLE) {
            rPtr->x = target.x;
            rPtr->y = target.y;
            rPtr->width = target.z;
            rPtr->height = target.w;
        }
    }

    bool do_step(unsigned char *pDest, unsigned char target, float step) {
        if (*pDest != target) {
            if (abs(*pDest - target)<=abs(step)) {
                *pDest = target;
                return true;
            }
            *pDest += std::max((unsigned char)(step + 0.5f), (unsigned char)1);
            return false;
        }
        return true;
    }

    bool do_step(float *pDest, float target, float *pStep) {
        if (stepsmode == LINEAR) {
            if (*pDest != target) {
                if (abs(*pDest - target)<=abs(*pStep)) {
                    *pDest = target;
                    return true;
                }
                *pDest += *pStep;
                return false;
            }
        } else if (stepsmode == ACCELERATED) {
            if (abs(*pDest - target)<1) {
                *pDest = target;
                return true;
            }
            auto delta = *pDest - target;
            *pDest += *pStep;
            auto delta2 = *pDest - target;
            if (((delta <= 0) && (delta2<=0)) || ((delta >= 0) && (delta2>=0))) {
                if (bAccelerate) *pStep *= acceleration;
            } else {
                if (bAccelerate) bAccelerate = false;
                *pStep = -1*(*pStep)/acceleration;
            }
            return false;
        }
        return true;
    }

    bool step() {
        bool res = true;
        if (type == TRANSLATE_COLOR) {
            res &= do_step(&cPtr->r, target.x, stepvalue.x);
            res &= do_step(&cPtr->g, target.y, stepvalue.y);
            res &= do_step(&cPtr->b, target.z, stepvalue.z);
            res &= do_step(&cPtr->a, target.w, stepvalue.w);
        } else if (type == TRANSLATE_VECTOR) {
            res &= do_step(&vPtr->x, target.x, &stepvalue.x);
            res &= do_step(&vPtr->y, target.y, &stepvalue.y);
        } else if (type == TRANSLATE_RECTANGLE) {
            res &= do_step(&rPtr->x, target.x, &stepvalue.x);
            res &= do_step(&rPtr->y, target.y, &stepvalue.y);
            res &= do_step(&rPtr->width, target.z, &stepvalue.z);
            res &= do_step(&rPtr->height, target.w, &stepvalue.w);
        }
        return res;
    }

    void leaveAsIs(bool bLAI) {
        bLeaveAsIs = bLAI;
    }

    RLTranslationType type;

    ColorPtr        cPtr;
    RectanglePtr    rPtr;
    Vector2Ptr      vPtr;

    r::Vector4 target      = { 0, 0, 0, 0 };
    r::Vector4 stepvalue   = { 0, 0, 0, 0 };

    bool bLeaveAsIs = true;

    RLTranslationStepsMode stepsmode = ACCELERATED;
    bool bAccelerate = true;
    float acceleration = 2;
};
typedef std::shared_ptr<RLTranslation> RLTranslationPtr;


class RLEffect {
public:
    RLEffect(RLTranslationStepsMode sm = LINEAR) { stepsmode = sm; }

    void fadeIn(ColorPtr cPtr, int timems, int target = 255) {
        r::Color dest = *cPtr.get();
        dest.a = target;
        translation = std::make_shared<RLTranslation>(cPtr, dest, timems, stepsmode);
    }
    void fadeIn(int target = 255)
    {
        // use on fadeOut effect to change direction
        translation->cPtr->a = target;
        if (target < translation->cPtr->a) translation->stepvalue.w = -1 * std::abs(translation->stepvalue.w);
        else if (target > translation->cPtr->a) translation->stepvalue.w = std::abs(translation->stepvalue.w);
        else {
            translation->stepvalue.w = 0;
        }
    }

    void fadeOut(ColorPtr cPtr, int timems, int target = 0) {
        r::Color dest = *cPtr.get();
        dest.a = target;
        translation = std::make_shared<RLTranslation>(cPtr, dest, timems, stepsmode);
    }
    void fadeOut(int target = 0)
    {
        // use on fadeIn effect to change direction
        translation->cPtr->a = target;
        if (target < translation->cPtr->a) translation->stepvalue.w = -1 * std::abs(translation->stepvalue.w);
        else if (target > translation->cPtr->a) translation->stepvalue.w = std::abs(translation->stepvalue.w);
        else {
            translation->stepvalue.w = 0;
        }
    }


    void move(Vector2Ptr vPtr, r::Vector2 dest, int timems) {
        translation = std::make_shared<RLTranslation>(vPtr, dest, timems, stepsmode);
    }

    void move(RectanglePtr rPtr, r::Rectangle dest, int timems) {
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void foldCenter(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        dest.x = rPtr->x + rPtr->width/2;
        dest.y = rPtr->y + rPtr->height/2;
        dest.width = 0;
        dest.height = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void foldTop(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        dest.height = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void foldBottom(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        dest.y += rPtr->height;
        dest.height = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void foldLeft(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        dest.width = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void foldRight(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        dest.x += rPtr->width;
        dest.width = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void foldVertical(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        dest.x += rPtr->width/2;
        dest.width = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void foldHorizontal(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        dest.y += rPtr->height/2;
        dest.height = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void unfoldCenter(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        rPtr->x = rPtr->x + rPtr->width/2;
        rPtr->y = rPtr->y + rPtr->height/2;
        rPtr->width = 0;
        rPtr->height = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void unfoldTop(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        rPtr->height = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void unfoldBottom(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        rPtr->y += rPtr->height;
        rPtr->height = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void unfoldLeft(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        rPtr->width = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void unfoldRight(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        rPtr->x += rPtr->width;
        rPtr->width = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void unfoldVertical(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        rPtr->x += rPtr->width/2;
        rPtr->width = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    void unfoldHorizontal(RectanglePtr rPtr, int timems) {
        r::Rectangle dest = *rPtr.get();
        rPtr->y += rPtr->height/2;
        rPtr->height = 0;
        translation = std::make_shared<RLTranslation>(rPtr, dest, timems, stepsmode);
    }

    bool step() { return translation->step(); }

    RLTranslationPtr translation;
    RLTranslationStepsMode stepsmode = LINEAR;
};
typedef std::shared_ptr<RLEffect> RLEffectPtr;


class RLEffectChain {
public:
    RLEffectChain() {}

    void add(RLEffectPtr effect)
    {
        auto e = std::find(effects.begin(), effects.end(), effect);
        if (e != effects.end()) {
            effects.erase(e);
        }
        effects.emplace_back(effect);
    }

    RLEffectPtr get() {
        RLEffectPtr effect;
        if (!effects.empty()) { return effects.at(0); }
        return effect;
    }

    bool step()
    {
        auto i = effects.begin();
        while (i != effects.end()) {
            if ((*i)->step()) {
                i = effects.erase(i);
            } else {
                i++;
            }
        }
        if (effects.empty()) return true;
        return false;
    }

    void clear()
    {
        effects.clear();
    }

    std::vector<RLEffectPtr> effects;
};
typedef std::shared_ptr<RLEffectChain> RLEffectChainPtr;


typedef struct RLEffectsManagerData {
    std::string name;
    RLEffectChainPtr ecPtr;
    std::function<void(const std::string&)> callback;
} RLEffectsManagerData;

class RLEffectsManager {
public:
    static RLEffectsManager &instance() {
        static RLEffectsManager instance;
        return instance;
    }

    void add(const std::string name, RLEffectPtr ePtr, std::function<void(const std::string&)> callback) {
        RLEffectsManagerData data;
        data.ecPtr = std::make_shared<RLEffectChain>();
        data.ecPtr->add(ePtr);
        data.name = name;
        data.callback = std::move(callback);
        effects[name] = data;
    }

    void addChain(const std::string name, RLEffectChainPtr ecPtr, std::function<void(const std::string&)> callback) {
        RLEffectsManagerData data;
        data.ecPtr = ecPtr;
        data.name = name;
        data.callback = std::move(callback);
        effects[name] = data;
    }

    RLEffectPtr get(const std::string& name) {
        RLEffectPtr effect;
        auto ie = effects.find(name);
        if (ie != effects.end()) {
            effect = ie->second.ecPtr->get();
        }
        return effect;
    }

    RLEffectChainPtr getChain(const std::string& name) {
        RLEffectChainPtr effect;
        auto ie = effects.find(name);
        if (ie != effects.end()) {
            effect = ie->second.ecPtr;
        }
        return effect;
    }

    void step() {
        auto ie = effects.begin();
        while (ie != effects.end()) {
            if (ie->second.ecPtr->step()) {
                ie->second.callback(ie->second.name);
                ie = effects.erase(ie);
            } else {
                ie++;
            }
        }
    }

    std::map<std::string, RLEffectsManagerData> effects;
};
#define effectsmanager RLEffectsManager::instance()

#endif //MaestroRLTemplate_RLEFFECT_H