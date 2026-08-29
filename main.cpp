#include <map>
#include <string>

namespace r {
#include <raylib.h> // This header can replace 'raylib.h' and includes additional functions related to Android.
}

#ifdef PLATFORM_ANDROID
#include "native-lib.h"
void openSettingsActivity(ANativeActivity* activity);
#endif

#include "project_info.h"
#include "helpers.h"
#include "AssetManager.h"
#include "Settings.h"
#include "MainScreenRenderer.h"

static MainScreenRenderer renderer;

int main(void) {
    // Initialization
    //--------------------------------------------------------------------------------------

    syssettings.init();
    syssettings.set("FPS", 30);

    std::string wintitle = strprintf("%s %s %s", APP_COMPANY_SHORT, APP_NAME, APP_VERSION);

#ifdef PLATFORM_WINDOWS
    r::SetConfigFlags(r::FLAG_WINDOW_RESIZABLE | r::FLAG_VSYNC_HINT);
#endif
    r::InitWindow(0, 0, wintitle.c_str());
    r::Image img = assetmanager.getImage(APP_ICON);
    r::SetWindowIcon(img);
    int monitorID = r::GetMonitorCount()-1;
    r::SetWindowMonitor(monitorID);

    auto mW = r::GetMonitorWidth(monitorID);
    auto mH = r::GetMonitorHeight(monitorID);
    rl_global_params.screen_size = { float(mW), float(mH) };

    int scrW = mW*5/6;
    int scrH = mH*5/6;

#ifdef PLATFORM_WINDOWS
    r::SetWindowSize(scrW, scrH);
    r::Vector2 pos = r::GetMonitorPosition(monitorID);
    r::SetWindowPosition(pos.x+10, pos.y + 45);
#endif

    r::SetTargetFPS(syssettings.getInt("FPS"));               // Set our game to run at 60 frames-per-second

    stringmanager.setLang("HR");

    //--------------------------------------------------------------------------------------
    //openSettingsActivity(GetAndroidApp()->activity);

#ifdef PLATFORM_ANDROID
    assetmanager.init(GetAndroidApp()->activity);
    fileloader.init(GetAndroidApp()->activity);
#endif

    renderer.init(scrW, scrH);

    // Main game loop
    while (!r::WindowShouldClose())    // Detect window close button or ESC key
    {
        if ((scrW != r::GetScreenWidth()) || (scrH != r::GetScreenHeight())) {
            scrW = r::GetScreenWidth();
            scrH = r::GetScreenHeight();
            renderer.init(scrW, scrH);
        }

        renderer.preDraw();

        r::BeginDrawing();

        r::ClearBackground(r::BLACK);

        renderer.draw();

        r::EndDrawing();
    }

    // De-Initialization
    //--------------------------------------------------------------------------------------
    r::CloseWindow();        // Close window and OpenGL context

    return 0;
}
