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
    stringmanager.setLang("HR");

    //--------------------------------------------------------------------------------------
    //openSettingsActivity(GetAndroidApp()->activity);

#ifdef PLATFORM_ANDROID
    assetmanager.init(GetAndroidApp()->activity);
    fileloader.init(GetAndroidApp()->activity);
#endif

    int scrW, scrH;
    renderer.init(&scrW, &scrH);
    const r::Image icon = assetmanager.getImage(APP_ICON);
    if (icon.data != nullptr) {
        r::SetWindowIcon(icon);
    }

    // Main game loop
    while (!r::WindowShouldClose())    // Detect window close button or ESC key
    {
        if ((scrW != r::GetScreenWidth()) || (scrH != r::GetScreenHeight())) {
            scrW = r::GetScreenWidth();
            scrH = r::GetScreenHeight();
            renderer.resize(scrW, scrH);
        }

        renderer.preDraw();

        r::BeginDrawing();

        r::ClearBackground(r::BLACK);

        renderer.draw();

        r::EndDrawing();
    }

    // De-Initialization
    //--------------------------------------------------------------------------------------
    renderer.shutdown();
    r::CloseWindow();        // Close window and OpenGL context

    return 0;
}
