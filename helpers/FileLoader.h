//
// Created by kresi on 9.12.2025..
//
#pragma once

#ifndef MaestroRLTemplate_FileLoader_H
#define MaestroRLTemplate_FileLoader_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <thread>

#ifdef PLATFORM_ANDROID
#include <android_native_app_glue.h>
#endif

typedef enum {
    IDLE       = -3,
    WAITING    = -2,
    IN_PROCESS = -1,
    FAILED     = 0,
    SUCCESS    = 1
} FLStatus;

typedef enum {
    CONNECT         = 1,
    LIST_FOLDER     = 2,
    CHOOSE_FOLDER   = 3,
    CHOOSE_FILE     = 4,
    CHOOSE_FILES    = 5
    //READ_FILE     = 6,
    //WRITE_FILE    = 7
} FLCommandID;

class FLFileInfo {
public:
    FLFileInfo(const std::string& name, const std::string& gdid, long size, const std::string& mime) : name(name), gdid(gdid), size(size), mime(mime)
    {
        if ((mime.compare("folder")==0) || (mime.compare("application/vnd.google-apps.folder")==0))
            bFolder = true;
    }

    bool bFolder = false;

    std::string name;
    std::string gdid;
    std::string mime;

    std::string parent_gdid;
    std::string parent_name;

    long size;

    time_t created;
    time_t modified;

};

class FLCommand {
public:

#ifdef PLATFORM_ANDROID
    FLCommand(ANativeActivity *pActivity, FLCommandID cmd, const std::string& param = "", const std::string& mode = "") : cmd(cmd), param(param), status(FLStatus::WAITING), mode(mode), pActivity(pActivity)
    {
    }
#else
    FLCommand(FLCommandID cmd,  std::map<std::string, std::string> strparams = {}, std::map<std::string, int> intparams = {}) : cmd(cmd), strparams(strparams), intparams(intparams), status(FLStatus::WAITING) {
    }

    ~FLCommand() {
        if (choose_file_thread.joinable()) choose_file_thread.join();
    }
#endif

    FLStatus isReady();

    FLStatus listFolder();
    FLStatus getFiles();

    FLStatus chooseFile();
    void chooseFileThread();

    FLStatus chooseFiles();
    FLStatus chooseFolder();

    std::string getStrParam(const std::string& name);

    int getIntParam(const std::string& name);

    FLCommandID     cmd;
    FLStatus        status;

    bool            bSequentialProcessing;

    std::string     error;
    std::string     strresult;

    std::map<std::string, std::string> strparams;
    std::map<std::string, int> intparams;

#ifdef PLATFORM_ANDROID
    ANativeActivity *pActivity;
#endif

    std::vector<std::shared_ptr<FLFileInfo>> files;

protected:
    FLStatus isGDConnected();
    FLStatus isLocalConnected();

    FLStatus isGDFolderReady();
    FLStatus isLocalFolderReady();

    FLStatus isChooseFolder();
    FLStatus isChooseFiles();

    FLStatus openGDFolder();
    FLStatus openLocalFolder();

    int getGDFiles();
    int getFileCount();
    bool getFileInfo(std::shared_ptr<FLFileInfo>& fileInfoPtr, int i);

    FLStatus isChooseFile();
    std::thread choose_file_thread;

};

typedef std::shared_ptr<FLCommand> FLCommandPtr;

class FileLoader {

public:

    static FileLoader& instance()
    {
        static FileLoader instance;
        return instance;
    }

#ifdef PLATFORM_ANDROID
    void init(ANativeActivity* activity) { pActivity = activity; }
#endif

    FLCommandPtr connect(const std::string& mode);

    FLCommandPtr listFolder(const std::string& path, const std::string& mode = "");

    void connectGD();
    void connectLocalFolders();

    FLCommandPtr chooseFile(std::string path, std::string defaultFileName = "", std::string Title = "Save As", std::string OKButtonCaption = "Save", std::string extensions = "");
    FLCommandPtr chooseFiles(std::string path, std::string defaultFileName = "", std::string Title = "Save As", std::string OKButtonCaption = "Save", std::string extensions = "");
    FLCommandPtr chooseFolder(std::string path, std::string defaultFileName = "", std::string Title = "Save As", std::string OKButtonCaption = "Save", std::string extensions = "");

    bool step(); // returns true if some command finished in this step

    FLStatus getStatus() { if (queue.size()) return FLStatus::IN_PROCESS; else return FLStatus::IDLE; }

private:

    // mode = "gdrive" or "local"
    // gdrive - connect to google drive
    // local  - choose root folder from local drive

    FLCommandPtr execute(FLCommandID cmdid, std::map<std::string, std::string> strparams = {}, std::map<std::string, int> intparams = {});

#ifdef PLATFORM_ANDROID
    ANativeActivity *pActivity = NULL;
#endif

    std::vector<FLCommandPtr> queue;

    std::map<std::string, FLCommandPtr> connections;

    FLCommandPtr connectionPtr;
};

#define fileloader FileLoader::instance()

#endif //MaestroRLTemplate_FileLoader_H
