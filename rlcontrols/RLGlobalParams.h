//
// Created by kresi on 23.2.2026..
//

#pragma once

#ifndef MaestroRLTemplate_RLGLOBALPARAMS_H
#define MaestroRLTemplate_RLGLOBALPARAMS_H

namespace r {
#include <raylib.h> // This header can replace 'raylib.h' and includes additional functions related to Android.
}

class RLGlobalParams {
public:
    RLGlobalParams() {};
    static RLGlobalParams &instance() {
        static RLGlobalParams instance;
        return instance;
    }

    r::Vector2 mouse_pos;
};
#define rl_global_params RLGlobalParams::instance()

#endif //MaestroRLTemplate_RLGLOBALPARAMS_H