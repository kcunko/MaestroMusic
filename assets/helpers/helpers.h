#pragma once

#include <memory>
#include <string>
#include <vector>

#include <mutex>

namespace r {
#include "raylib.h"
}

class AutoCriticalSection
{
public:
    void Enter() { mux.lock(); }
    void Leave() { mux.unlock(); }

private:
    std::mutex mux;
};
typedef std::shared_ptr<AutoCriticalSection> AutoCriticalSectionPtr;

class ScopedCriticalSection
{
public:
    ScopedCriticalSection(AutoCriticalSectionPtr& cs) { criticalSection  = cs; criticalSection->Enter(); }
    ~ScopedCriticalSection() { criticalSection->Leave(); }
private:
    AutoCriticalSectionPtr criticalSection;
};

r::Image LoadImageFromBuffer(void *buffer, unsigned long bufflen, int imgWidth = 0, int imgHeight = 0, int imgBpp = 0);

//Load image file raw data
void* LoadFile(const char *name, unsigned long *fileLen);

bool LoadFile(const std::string& fname, std::string& data);
bool SaveFile(const std::string& fname, std::string& data);

std::string getexepath();

// execute OS command
std::string OSExec(const char* command);

// format std::string
std::string strprintf(const char *format, ...);

std::string toSizeStr(float size);

std::string stdstrftime(const char *format, time_t t);

// buffer autopointer
typedef std::vector<unsigned char> ByteList;

bool makedirs(const std::string& path);

std::string urlEncode(std::string str, bool OnlySpaces = false);
std::string urlDecode(std::string str);

bool getVideoDevices(std::vector<std::pair<int, std::string>>& dlist);
bool getAudioDevices(std::vector<std::pair<int, std::string>>& alist);

r::Rectangle GetFitRec(float texture_w, float texture_h, float x, float y, float w, float h);

#ifdef PLATFORM_WINDOWS
void usleep(__int64 usec);
#endif