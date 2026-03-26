//
// Created by kresi on 9.12.2025..
//

#include "FileLoader.h"
#include "StringsManager.h"

#ifdef PLATFORM_ANDROID
#include "native-lib.h"
#elif defined PLATFORM_WINDOWS
#include "../winsrc/WinDialogs.h"
#endif

FLCommandPtr FileLoader::connect(const std::string& mode)
{
    std::map<std::string, std::string> strparams;
    strparams.emplace("mode", mode);
    connections[mode] = execute(FLCommandID::CONNECT, strparams);
    connectionPtr = connections[mode];
    return connections[mode];
}

FLCommandPtr FileLoader::listFolder(const std::string& path, const std::string& mode)
{
    std::string m = mode;
    FLCommandPtr cmd;
    if (mode.empty()) {
        if (!connectionPtr) return cmd;
        m = connectionPtr->getStrParam("mode");
    } else {
        if (connections.find(mode) == connections.end()) {
            connect(mode);
        } else {
            connectionPtr = connections[mode];
        }
    }

    std::map<std::string, std::string> strparams;
    strparams.emplace("path", path);
    strparams.emplace("mode", m);
    return execute(FLCommandID::LIST_FOLDER, strparams);
}

FLCommandPtr FileLoader::chooseFile(std::string path, std::string defaultFileName, std::string Title, std::string OKButtonCaption, std::string extensions)
{
    std::map<std::string, std::string> strparams;
    strparams.emplace("path", path);
    strparams.emplace("defaultFileName", defaultFileName);
    strparams.emplace("Title", Title);
    strparams.emplace("OKButtonCaption", OKButtonCaption);
    strparams.emplace("extensions", extensions);
    return execute(FLCommandID::CHOOSE_FILE, strparams);
}

FLCommandPtr FileLoader::chooseFiles(std::string path, std::string defaultFileName, std::string Title, std::string OKButtonCaption, std::string extensions)
{
    std::map<std::string, std::string> strparams;
    strparams.emplace("path", path);
    strparams.emplace("defaultFileName", defaultFileName);
    strparams.emplace("Title", Title);
    strparams.emplace("OKButtonCaption", OKButtonCaption);
    strparams.emplace("extensions", extensions);
    return execute(FLCommandID::CHOOSE_FILES, strparams);
}

FLCommandPtr FileLoader::chooseFolder(std::string path, std::string defaultFileName, std::string Title, std::string OKButtonCaption, std::string extensions)
{
    std::map<std::string, std::string> strparams;
    strparams.emplace("path", path);
    strparams.emplace("defaultFileName", defaultFileName);
    strparams.emplace("Title", Title);
    strparams.emplace("OKButtonCaption", OKButtonCaption);
    strparams.emplace("extensions", extensions);
    return execute(FLCommandID::CHOOSE_FOLDER);
}

FLCommandPtr FileLoader::execute(FLCommandID cmdid, std::map<std::string, std::string> strparams, std::map<std::string, int> intparams)
{
    FLCommandPtr cmd;
    for (auto & q : queue) {
        if (q->cmd == cmdid) {
            return cmd;
        }
    }

#ifdef PLATFORM_ANDROID
    cmd = std::make_shared<FLCommand>(pActivity, cmdid, param, mode);
#else
    cmd = std::make_shared<FLCommand>(cmdid, strparams, intparams);
#endif

    queue.push_back(cmd);

    step();

    return cmd;
}

bool FileLoader::step()
{
    bool bResult = false;

    std::vector<FLCommandPtr> finished;

    for (auto &cmd: queue) {

        switch (cmd->cmd) {

            case FLCommandID::CONNECT:
                switch (cmd->status) {
                    case FLStatus::WAITING:
                        if (cmd->getStrParam("mode").compare("gdrive") == 0) {
                            connectGD();
                        } else {
                            connectLocalFolders();
                        }
                        cmd->status = FLStatus::IN_PROCESS;
                        break;
                    case FLStatus::IN_PROCESS:
                        auto s = cmd->isReady();
                        if (s != FLStatus::IN_PROCESS) {
                            finished.emplace_back(cmd);
                            bResult = true;
                            cmd->status = s;
                        }
                        break;
                }
                break;

            case FLCommandID::LIST_FOLDER:
                switch (cmd->status) {
                    case FLStatus::WAITING:
                        cmd->files.clear();
                        cmd->status = cmd->listFolder();
                        if (cmd->status == FLStatus::SUCCESS) {
                            cmd->getFiles();
                            finished.emplace_back(cmd);
                            bResult = true;
                        }
                        break;

                    case FLStatus::IN_PROCESS:
                        auto s = cmd->isReady();
                        if (s != FLStatus::IN_PROCESS) {
                            if (s == FLStatus::SUCCESS) {
                                cmd->getFiles();
                            }
                            finished.emplace_back(cmd);
                            cmd->status = s;
                            bResult = true;
                        }
                        break;
                }
                break;

            case FLCommandID::CHOOSE_FOLDER:
                switch (cmd->status) {
                    case FLStatus::WAITING:
                        cmd->files.clear();
                        cmd->status = cmd->chooseFolder();
                        break;
                    case FLStatus::IN_PROCESS:
                        auto s = cmd->isReady();
                        if (s != FLStatus::IN_PROCESS) {
                            cmd->status = s;
                            finished.emplace_back(cmd);
                            bResult = true;
                        }
                        break;
                }
                break;

            case FLCommandID::CHOOSE_FILE:
                switch (cmd->status) {
                    case FLStatus::WAITING:
                        cmd->files.clear();
                        cmd->status = cmd->chooseFile();
                        break;
                    case FLStatus::IN_PROCESS:
                        {
                            auto s = cmd->isReady();
                            if (s == FLStatus::IN_PROCESS)
                                break;
                            else
                                cmd->status = s;
                        }
                    case FLStatus::SUCCESS:
                    case FLStatus::FAILED:
                        finished.emplace_back(cmd);
                        bResult = true;
                        break;
                    }
                    break;

            case FLCommandID::CHOOSE_FILES:
                switch (cmd->status) {
                    case FLStatus::WAITING:
                        cmd->files.clear();
                        cmd->status = cmd->chooseFiles();
                        break;
                    case FLStatus::IN_PROCESS:
                        {
                            auto s = cmd->isReady();
                            if (s == FLStatus::IN_PROCESS)
                                break;
                            else
                                cmd->status = s;
                        }
                    case FLStatus::SUCCESS:
                    case FLStatus::FAILED:
                        finished.emplace_back(cmd);
                        bResult = true;
                        break;
                }
                break;

        }
        break; // step-by-step, FIFO
    }

    for (auto &cmd: finished) {
        auto it = std::find(queue.begin(), queue.end(), cmd);
        if (it != queue.end())
            queue.erase(it);
    }

    return bResult;
}

void FileLoader::connectGD() {
#ifdef PLATFORM_ANDROID
    callVoidNativeActivityMethod(pActivity, "connectGD");
#else
#endif
}

FLStatus FLCommand::isGDConnected() {
#ifdef PLATFORM_ANDROID
    return (FLStatus) callIntNativeActivityMethod(pActivity, "isGDConnected");
#else
    return FLStatus::FAILED;
#endif
}

void FileLoader::connectLocalFolders() {
#ifdef PLATFORM_ANDROID
    callVoidNativeActivityMethod(pActivity, "connectLocalFolders");
#else
#endif
}

std::string FLCommand::getStrParam(const std::string& name) {
    auto i = strparams.find(name);
    if (i != strparams.end()) return i->second;
    return "";
}

int FLCommand::getIntParam(const std::string& name) {
    auto i = intparams.find(name);
    if (i != intparams.end()) return i->second;
    return 0;
}

FLStatus FLCommand::isLocalConnected() {
#ifdef PLATFORM_ANDROID
    return (FLStatus) callIntNativeActivityMethod(pActivity, "isLocalConnected");
#else
    return FLStatus::FAILED;
#endif
}

FLStatus FLCommand::isGDFolderReady() {
#ifdef PLATFORM_ANDROID
    return (FLStatus) callIntNativeActivityMethod(pActivity, "isGDFolderReady");
#else
    return FLStatus::FAILED;
#endif
}

FLStatus FLCommand::isLocalFolderReady()
{
#ifdef PLATFORM_ANDROID
    return (FLStatus) callIntNativeActivityMethod(pActivity, "isLocalFolderReady");
#else
    return FLStatus::FAILED;
#endif
}

FLStatus FLCommand::isChooseFolder() {
#ifdef PLATFORM_ANDROID
    return (FLStatus) callIntNativeActivityMethod(pActivity, "isChooseFolder");
#else
    return FLStatus::FAILED;
#endif
}

FLStatus FLCommand::isChooseFile() {
#ifdef PLATFORM_ANDROID
    (FLStatus) callIntNativeActivityMethod(pActivity, "isChooseFile");
#else
    if (status != FLStatus::IN_PROCESS) {
        if (choose_file_thread.joinable()) choose_file_thread.join();
        return status;
    }
    return status;
#endif
}

FLStatus FLCommand::isChooseFiles() {
#ifdef PLATFORM_ANDROID
    return (FLStatus) callIntNativeActivityMethod(pActivity, "isChooseFiles");
#else
    return FLStatus::FAILED;
#endif
}

FLStatus FLCommand::isReady()
{
    switch (cmd) {
        case FLCommandID::CONNECT:
            if (getStrParam("mode").compare("gdrive") == 0) {
                return isGDConnected();
            } else {
                return isLocalConnected();
            }
            break;

        case FLCommandID::LIST_FOLDER:
            if (getStrParam("mode").compare("gdrive") == 0) {
                return isGDFolderReady();
            } else {
                return isLocalFolderReady();
            }
            break;

        case FLCommandID::CHOOSE_FOLDER:
            return isChooseFolder();

        case FLCommandID::CHOOSE_FILE:
            return isChooseFile();

        case FLCommandID::CHOOSE_FILES:
            return isChooseFiles();

    }
    return FLStatus::FAILED;
}

FLStatus FLCommand::openGDFolder() {
#ifdef PLATFORM_ANDROID
    return (FLStatus) callIntNativeActivityMethod(pActivity, "openGDFolder", param.c_str());
#else
    return FLStatus::FAILED;
#endif
}
FLStatus FLCommand::openLocalFolder() {
#ifdef PLATFORM_ANDROID
    return (FLStatus) callIntNativeActivityMethod(pActivity, "openLocalFolder", param.c_str());
#endif
    return FLStatus::FAILED;
}

FLStatus FLCommand::listFolder()
{
    if (getStrParam("mode").compare("gdrive") == 0) {
        return openGDFolder();
    } else {
        return openLocalFolder();
    }
}

int FLCommand::getGDFiles() {
#ifdef PLATFORM_ANDROID
    return callIntNativeActivityMethod(pActivity, "getGDFiles");
#else
    return 0;
#endif
}

int FLCommand::getFileCount() {
#ifdef PLATFORM_ANDROID
    return callIntNativeActivityMethod(pActivity, "getFileCount");
#else
    return 0;
#endif
}

bool FLCommand::getFileInfo(std::shared_ptr<FLFileInfo>& fileInfoPtr, int i) {
#ifdef PLATFORM_ANDROID
    return callFileInfoNativeActivityMethod(pActivity, "getFileInfo", fileInfoPtr, i));
#else
    return false;
#endif
}

FLStatus FLCommand::getFiles()
{
    files.clear();
    int fileCount;
    if (getStrParam("mode").compare("gdrive") == 0) {
        fileCount = getGDFiles();
    } else {
        fileCount = getFileCount();
    }
    for (int i = 0; i<fileCount; i++) {
        std::shared_ptr<FLFileInfo> fileInfoPtr;
        if (!getFileInfo(fileInfoPtr, i)) {
            return FLStatus::FAILED;
        }
        files.push_back(fileInfoPtr);
    }
    return FLStatus::SUCCESS;
}

void FLCommand::chooseFileThread()
{
    std::string path = getStrParam("path");
    std::string filename = getStrParam("defaultFileName");
    std::string title = getStrParam("Title");
    std::string okbutton = getStrParam("OKButtonCaption");
    std::string extensions = getStrParam("extensions");
    std::vector<std::pair<std::string, std::string>> filters;
    std::vector<std::string> e;
    boost::split(e, extensions, boost::is_any_of("|"));
    for (auto & ee : e) {
        std::vector<std::string> e2;
        boost::split(e2, ee, boost::is_any_of("/"));
        filters.emplace_back(e2[0], e2[1]);
    }
    if (dialogs::SaveFileDialog(path, filename, title,  okbutton, filters)) {
        status = FLStatus::SUCCESS;
        strresult = path;
        if (path.length() == 0) status = FLStatus::FAILED;
    } else {
        status = FLStatus::FAILED;
        strresult = "";
    }
}

FLStatus FLCommand::chooseFile()
{
#ifdef PLATFORM_ANDROID
    return (FLStatus) callIntNativeActivityMethod(pActivity, "chooseFile", param.c_str());
#elif defined PLATFORM_WINDOWS
    if (status == FLStatus::IN_PROCESS) return FLStatus::IN_PROCESS;
    if (choose_file_thread.joinable()) choose_file_thread.join();
    choose_file_thread = std::thread(&FLCommand::chooseFileThread, this);
    return FLStatus::IN_PROCESS;
#endif
}

FLStatus FLCommand::chooseFiles()
{
#ifdef PLATFORM_ANDROID
    return (FLStatus) callIntNativeActivityMethod(pActivity, "chooseFiles", param.c_str());
#else
    return FLStatus::FAILED;
#endif
}

FLStatus FLCommand::chooseFolder()
{
#ifdef PLATFORM_ANDROID
    return (FLStatus) callIntNativeActivityMethod(pActivity, "chooseFolder", param.c_str());
#elif defined PLATFORM_WINDOWS
    std::vector<std::string> paths;
    std::vector<std::pair<std::string, std::string>> filters;
    filters.emplace_back("MaestroScore notebook (.msbook)", "*.msbook");
    if (dialogs::OpenFileDialog(paths, true, false, filters)) {
        return FLStatus::SUCCESS;
    }
#endif
    return FLStatus::FAILED;
}
