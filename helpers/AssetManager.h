//
// Created by kresi on 13.12.2025..
//

#ifndef MaestroRLTemplate_ASSETMANAGER_H
#define MaestroRLTemplate_ASSETMANAGER_H

namespace r {
#include <raylib.h> // This header can replace 'raylib.h' and includes additional functions related to Android.
}

#ifdef PLATFORM_ANDROID
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h> // Required for AAssetManager_fromJava
#include <android_native_app_glue.h>
#endif

#include <string>
#include <map>

#include "helpers.h"


class AGIF {
public:
    AGIF(int nFrames, r::Image& img, int factor = 1) : nFrames(nFrames), img(img), factor(factor) {
        texture = LoadTextureFromImage(img);
    }
    ~AGIF() {
        if (nFrames>0) UnloadImage(img);
    }
    r::Texture2D getTexture() {
        std::chrono::system_clock::time_point tp = std::chrono::system_clock::now();
        auto tp_days = std::chrono::time_point_cast<std::chrono::duration<int, std::ratio<86400>>>(tp);
        auto tod = tp - tp_days;
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(tod);
        auto cf = (ms.count()/100/factor)%nFrames;

        if (currentFrame == cf) return texture;

        currentFrame = cf;
        auto frameDataOffset = texture.width*texture.height*4*currentFrame;
        // Update GPU texture data with next frame image data
        // WARNING: Data size (frame size) and pixel format must match already created texture
        UpdateTexture(texture, ((unsigned char *)img.data) + frameDataOffset);
        return texture;
    }
    int nFrames = 0;
    int currentFrame = 0;
    int factor = 1;
    r::Texture2D texture;
    r::Image img;
};

class AssetManager {

public:
    static AssetManager& instance()
    {
        static AssetManager instance;
        return instance;
    }

    ~AssetManager() {
        clearTextures();
    }

#ifdef PLATFORM_ANDROID
    void init(ANativeActivity* activity) {
        pActivity = activity;
        assetManager = activity->assetManager;
    }
#endif

    void clearTextures()
    {
        for (auto & t : imgassets) {
            UnloadImage(t.second);
        }
        imgassets.clear();

        for (auto & t : textureassets) {
            UnloadTexture(t.second);
        }
        textureassets.clear();

        aGIFassets.clear();

        for (auto & f : fontassets) {
            r::UnloadFont(f.second);
        }
        fontassets.clear();
    }

    bool get(const std::string& key, std::string& value)
    {
        auto it = dataassets.find(key);
        if (it != dataassets.end()) {
            value = it->second;
            return true;
        }

#ifdef PLATFORM_ANDROID

        if (!assetManager) {
            return false; // Asset manager not initialized
        }

        // 1. Open the asset
        AAsset* asset = AAssetManager_open(assetManager, key.c_str(), AASSET_MODE_BUFFER);
        if (!asset) {
            return false; // Failed to open asset
        }

        // 2. Get the length of the file
        off_t assetLength = AAsset_getLength(asset);

        // 3. Read the file into a buffer
        value.resize(assetLength);
        AAsset_read(asset, value.data(), assetLength);

        // 4. Close the asset
        AAsset_close(asset);

        dataassets[key] = value;

        return true;

#else
        std::string filename = "assets/" + key;
        if (LoadFile(filename, value)) {
            return true;
        }
        return false;
#endif

    }

    r::Image getImage(const std::string& key)
    {
        auto it = imgassets.find(key);
        if (it != imgassets.end()) {
            return it->second;
        }

        static r::Image empty;
        std::string resdata;
        if (!get(key, resdata)) {
            return empty;
        }

        auto img = LoadImageFromBuffer((void*) resdata.data(), resdata.size());
        if (img.height>0) {
            imgassets[key] = img;
            return imgassets[key];
        }

        return empty;
    }

    r::Texture2D& getTexture(const std::string& key)
    {
        auto it = textureassets.find(key);
        if (it != textureassets.end()) {
            return it->second;
        }

        std::string resdata;
        if (!get(key, resdata)) {
            static r::Texture2D empty;
            return empty;
        }

        auto img = LoadImageFromBuffer((void*) resdata.data(), resdata.size());
        textureassets[key] = LoadTextureFromImage(img);
        UnloadImage(img);

        return textureassets[key];
    }

    r::Font& getFont(const std::string& key, int size)
    {
        std::string keyid = strprintf("%s_%i", key.c_str(), size);
        auto it = fontassets.find(keyid);
        if (it != fontassets.end()) {
            return it->second;
        }
        std::string fontdata;
        get(key, fontdata);
        fontassets[keyid] = r::LoadFontFromMemory(".ttf", reinterpret_cast<const unsigned char *>(fontdata.data()), fontdata.size(), size, 0, 250);
        return fontassets[keyid];
    }

    bool registerAnimatedGIF(const std::string& key)
    {
        std::string resdata;
        if (!get(key, resdata)) {
            return false;
        }
        int nFrames = 0;
        r::Image img = r::LoadImageAnimFromMemory(".gif", (const unsigned char*) resdata.data(), resdata.size(), &nFrames);

        if (nFrames == 0) return false;

        std::shared_ptr<AGIF> agPtr = std::make_shared<AGIF>(nFrames, img);

        aGIFassets[key] = agPtr;

        return true;
    }

    bool getAnimatedGIF(const std::string& key, r::Texture2D& t)
    {
        auto ag = aGIFassets.find(key);
        if (ag == aGIFassets.end()) {
            if (!registerAnimatedGIF(key))
                return false;
            ag = aGIFassets.find(key);
            if (ag == aGIFassets.end())
                return false;
        }
        t = ag->second->getTexture();
        return true;
    }

private:
#ifdef PLATFORM_ANDROID
    ANativeActivity *pActivity = NULL;
    AAssetManager* assetManager = NULL; // Store the asset manager
#endif

    std::map<std::string, std::string> dataassets;
    std::map<std::string, r::Image> imgassets;
    std::map<std::string, r::Texture2D> textureassets;
    std::map<std::string, r::Font> fontassets;
    std::map<std::string, std::shared_ptr<AGIF>> aGIFassets;
};

#define assetmanager AssetManager::instance()

#endif //MaestroRLTemplate_ASSETMANAGER_H
