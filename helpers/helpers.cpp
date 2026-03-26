#include "helpers.h"

#include <time.h>
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <sstream>
#include <cstdarg>
#include <cstring>

#include "stb_image.h"

#ifdef PLATFORM_WINDOWS
//For Windows
//#include <winsock2.h>
//#include <ws2tcpip.h>
//#include <iphlpapi.h>
//#include <ws2def.h>
//#pragma comment(lib, "Ws2_32.lib")
#include <windows.h>
#include "../winsrc/DeviceEnumerator.h"
//#include <io.h>
#else
#include <netdb.h>
#include <arpa/inet.h>
#include <limits.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/videodev2.h>
#endif

#ifndef MINIAUDIO_IMPLEMENTATION
#define MINIAUDIO_IMPLEMENTATION
#endif
#include <miniaudio.h>

#include <sys/stat.h> // stat

#include <errno.h>    // errno, ENOENT, EEXIST
#include <filesystem>

namespace r {
#include "raylib.h"
}

//#include "Params.h"

r::Image LoadImageFromBuffer(void *buffer, unsigned long bufflen, int imgWidth, int imgHeight, int imgBpp)
{
    r::Image image = r::Image();

    if (buffer != NULL)
    {
        // NOTE: Using stb_image to load images (Supports: BMP, TGA, PNG, JPG, ...)
        image.data = stbi_load_from_memory((const unsigned char* )buffer, bufflen, &imgWidth, &imgHeight, &imgBpp, 0);

        image.width = imgWidth;
        image.height = imgHeight;
        image.mipmaps = 1;

        if (imgBpp == 1) image.format = r::PIXELFORMAT_UNCOMPRESSED_GRAYSCALE;
        else if (imgBpp == 2) image.format = r::PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA;
        else if (imgBpp == 3) image.format = r::PIXELFORMAT_UNCOMPRESSED_R8G8B8;
        else if (imgBpp == 4) image.format = r::PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    }

    return image;
};


std::string OSExec (const char *command)
{
    char tmpname [L_tmpnam];
    std::tmpnam ( tmpname );
    std::string scommand = command;
    std::string cmd = scommand + " >> " + tmpname;
    std::system(cmd.c_str());
    std::ifstream file(tmpname, std::ios::in );
    std::string result;
    if (file) {
        while (!file.eof()) result.push_back(file.get());
        file.close();
    }
    remove(tmpname);
    return result;
}

//Load image file raw data
void* LoadFile(const char *name, unsigned long *fileLen)
{
    FILE *file;
    char *buffer;

    *fileLen = 0;

    //Open file
    file = fopen(name, "rb");
    if (file == NULL)
    {
        fprintf(stderr, "Unable to open file %s", name);
        return NULL;
    }

    //Get file length
    fseek(file, 0, SEEK_END);
    *fileLen=ftell(file);
    fseek(file, 0, SEEK_SET);

    //Allocate memory
    buffer=(char *)malloc(*fileLen+1);
    if (!buffer)
    {
        fprintf(stderr, "Memory error!");
        fclose(file);
        return NULL;
    }

    //Read file contents into buffer
    fread(buffer, *fileLen, 1, file);
    fclose(file);

    //Do what ever with buffer

    //free(buffer);
    return buffer;
};

bool SaveFile(const std::string& fname, std::string& data)
{
    FILE *file;
    file = fopen(fname.c_str(), "wt");
    if (file == NULL)
    {
        fprintf(stderr, "Unable to open file %s", fname.c_str());
        return false;
    }
    bool res = true;
    if (fwrite(data.c_str(), 1, data.size(), file) != data.size()) {
        res = false;
    }
    fclose(file);
    return res;
}

bool LoadFile(const std::string& fname, std::string& data)
{
    unsigned long flen;
    void *pRes = LoadFile(fname.c_str(), &flen);
    if (flen>0) {
        data.clear();
        data.assign((char *)pRes, flen);
        free(pRes);
        return true;
    }
    return false;
}

std::string strprintf(const char *format, ...)
{
    std::string s;
    s.resize(128); // best guess
    char *buff = const_cast<char *>(s.data());

    va_list arglist;
            va_start(arglist, format);
    auto len = vsnprintf(buff, 128, format, arglist);
            va_end(arglist);

    if (len > 127)
    {
                va_start(arglist, format);
        s.resize(len + 1); // leave room for null terminator
        buff = const_cast<char *>(s.data());
        len = vsnprintf(buff, len+1, format, arglist);
                va_end(arglist);
    }
    s.resize(len);
    return s; // move semantics FTW
}

std::string toSizeStr(float size)
{
    std::string suffix = "B";
    if (size > 1024) {
        size = size/1024;
        suffix = "KB";
    }
    if (size > 1024) {
        size = size/1024;
        suffix = "MB";
    }
    if (size > 1024) {
        size = size/1024;
        suffix = "GB";
    }
    return strprintf("%.02f%s", size, suffix.c_str());
}


std::string stdstrftime(const char *format, time_t t)
{
    std::string s;
    s.resize(128); // best guess
    char *buff = const_cast<char *>(s.data());

    struct tm * timeinfo;
    timeinfo = localtime (&t);

    auto len = strftime(buff, 128, format, timeinfo);

    if (len > 127)
    {
        s.resize(len + 1); // leave room for null terminator
        buff = const_cast<char *>(s.data());
        len = strftime (buff, len+1, format, timeinfo);
    }

    s.resize(len);

    return s; // move semantics FTW
}

std::string urlEncode(std::string str, bool bOnlySpaces)
{
    std::string new_str = "";
    char c;
    int ic;
    const char* chars = str.c_str();
    char bufHex[10];
    int len = strlen(chars);

    for(int i=0;i<len;i++){
        c = chars[i];
        ic = c;
        // uncomment this if you want to encode spaces with +
        /*if (c==' ') new_str += '+';
        else */

        if (bOnlySpaces) {
            if (c == ' ') new_str += "%20";
            else new_str += c;
        }
        else {
            if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') new_str += c;
            else {
                sprintf(bufHex, "%X", c);
                if (ic < 16)
                    new_str += "%0";
                else
                    new_str += "%";
                new_str += bufHex;
            }
        }
    }
    return new_str;
}
std::string urlDecode(std::string str)
{
    std::string ret;
    char ch;
    int i, ii, len = str.length();

    for (i=0; i < len; i++){
        if(str[i] != '%'){
            if(str[i] == '+')
                ret += ' ';
            else
                ret += str[i];
        }else{
            sscanf(str.substr(i + 1, 2).c_str(), "%x", &ii);
            ch = static_cast<char>(ii);
            ret += ch;
            i = i + 2;
        }
    }
    return ret;
}


bool makedirs(const std::string & dirName)
{
    std::error_code err;
    if (!std::filesystem::create_directories(dirName, err))
    {
        if (std::filesystem::exists(dirName))
        {
            // The folder already exists:
            err.clear();
            return true;
        }
        return false;
    }
    return true;
}

#ifdef PLATFORM_WINDOWS
void usleep(__int64 usec)
{
    HANDLE timer;
    LARGE_INTEGER ft;

    ft.QuadPart = -(10*usec); // Convert to 100 nanosecond interval, negative value indicates relative time

    timer = CreateWaitableTimer(NULL, TRUE, NULL);
    SetWaitableTimer(timer, &ft, 0, NULL, NULL, 0);
    WaitForSingleObject(timer, INFINITE);
    CloseHandle(timer);
}
#endif


bool getVideoDevices(std::vector<std::pair<int, std::string>>& dlist)
{
#ifdef PLATFORM_WINDOWS
    DeviceEnumerator de;
    auto devices = de.getVideoDevicesMap();
    for (auto const &device : devices) {
        dlist.emplace_back(std::pair<int, std::string>(device.first, device.second.deviceName));
        //std::cout << "== VIDEO DEVICE (id:" << device.first << ") ==" << std::endl;
        //std::cout << "Name: " << device.second.deviceName << std::endl;
        //std::cout << "Path: " << device.second.devicePath << std::endl;
    }
#endif
#ifdef PLATFORM_LINUX

    std::string path_prefix = "/dev/video";
    struct v4l2_capability vcap;
    int vfd;

    for (unsigned int idx = 2; ; idx++) {

        std::string path = path_prefix + std::to_string(idx);
        path = "/dev/video0";

        /*
        if (access(path.c_str(), F_OK) != 0)
            break;

        vfd = open(path.c_str(), O_RDWR);
        //vfd = open(path.c_str(), O_RDWR | O_CLOEXEC | O_NONBLOCK);
        if (vfd < 0)
            continue;

        if (ioctl(vfd, VIDIOC_QUERYCAP, &vcap) < 0) {
            close(vfd);
            continue;
        }

        if (!(vcap.capabilities & V4L2_CAP_VIDEO_CAPTURE)) {
            close(vfd);
            continue;
        }

        close(vfd);
        */

        dlist.emplace_back(std::pair<int, std::string>(idx, path));

        break;
    }
#endif
    return true;
}

bool getAudioDevices(std::vector<std::pair<int, std::string>>& alist)
{
    ma_context context;
    ma_device_info* pPlaybackDeviceInfos;
    ma_uint32 playbackDeviceCount;
    ma_device_info* pCaptureDeviceInfos;
    ma_uint32 captureDeviceCount;
    ma_uint32 iDevice;

    ma_backend backends[] = {
            ma_backend_wasapi,
            ma_backend_dsound,
            ma_backend_winmm
    };

    ma_context_config cconfig= ma_context_config_init();

    auto cresult = ma_context_init(backends, sizeof(backends)/sizeof(backends[0]), &cconfig, &context);
    if (cresult != MA_SUCCESS) {
        // Error.
        if (cresult == MA_NO_BACKEND) {
            return false;
            // Couldn't find an appropriate backend.
        }
        return false;
    }


    auto result = ma_context_get_devices(&context, &pPlaybackDeviceInfos, &playbackDeviceCount, &pCaptureDeviceInfos, &captureDeviceCount);
    if (result != MA_SUCCESS) {
        return false;
    }

    /*
    printf("Playback Devices\n");
    for (iDevice = 0; iDevice < playbackDeviceCount; ++iDevice) {
        ssout << " - [" << iDevice << "] " << pPlaybackDeviceInfos[iDevice].name << "\n";
    }
    */

    for (iDevice = 0; iDevice < captureDeviceCount; ++iDevice) {
        alist.emplace_back(std::pair<int, std::string>(int(iDevice), pCaptureDeviceInfos[iDevice].name));
    }

    ma_context_uninit(&context);

    return true;
}

r::Rectangle GetFitRec(float texture_w, float texture_h, float x, float y, float w, float h)
{
    r::Rectangle res = { 0,0,0,0 };
    float r = texture_w / w;
    float w2 = w;
    float h2 = texture_h / r;
    if (h2>h) {
        r = texture_h / h;
        h2 = h;
        w2 = texture_w / r;
    }
    res = { 0, 0, w2, h2 };
    if (h2<h) res.y += (h - h2)/2;
    if (w2<w) res.x += (w - w2)/2;
    res.x += x;
    res.y += y;
    return res;
}


std::string getexepath()
{
#ifdef PLATFORM_WINDOWS
    char result[ MAX_PATH ];
    return std::string( result, GetModuleFileName( NULL, result, MAX_PATH ) );
#else
    char result[ PATH_MAX ];
    ssize_t count = readlink( "/proc/self/exe", result, PATH_MAX );
    return std::string( result, (count > 0) ? count : 0 );
#endif
}