//
// Created by kresi on 12.1.2026..
//
#pragma once

#ifndef MaestroRLTemplate_DATAFACTORY_H
#define MaestroRLTemplate_DATAFACTORY_H

#include <string>
#include <vector>
#include <map>
#include <memory>

#include "crypttxt.h"


class DataFactory
{
public:

    void reset() {
        buffer.resize(64*1024);
        wpos = rpos = 0;
    }

    bool set(const std::string& filedata)
    {
        rpos = 0;
        buffer = filedata;
        wpos = buffer.size();
        return true;
    }

    bool crypt(const std::string& cryptkey) {
        buffer.resize(wpos);
        wpos = rpos = 0;
        std::string result;
        try {
            crypt2_txt(cryptkey, buffer, result, 32);
        } catch (...) {
            return false;
        }
        buffer = result;
        if (buffer.size() == 0) return false;
        wpos = buffer.size();
        return true;
    }

    bool decrypt(const std::string& cryptkey) {
        wpos = rpos = 0;
        std::string result;
        try {
            decrypt2_txt(cryptkey, buffer, result, 32);
            if (!(
                    ((result[1] == char(0x8B)) && (result[0] == char(0x1F))) ||
                    ((result[0] == 'V') && (result[1] == 'E') && (result[2] == 'R'))
            ))  {
                result.clear();
                decrypt2_txt(cryptkey, buffer, result);
            }
        } catch (...) {
            return false;
        }
        buffer = result;
        if (buffer.size() == 0) {
            return false;
        }

        if (!(
                ((result[1] == char(0x8B)) && (result[0] == char(0x1F))) ||
                ((result[0] == 'V') && (result[1] == 'E') && (result[2] == 'R'))
        )) return false;

        wpos = buffer.size();

        return true;
    }

    bool zip() {
        buffer.resize(wpos);
        wpos = rpos = 0;
        std::string result;
        zip_txt(buffer, result);
        buffer = result;
        wpos = buffer.size();
        return (buffer.size()>0);
    }

    bool unzip() {
        wpos = rpos = 0;
        std::string result;
        unzip_txt(buffer, result);
        buffer = result;
        wpos = buffer.size();
        return (buffer.size()>0);
    }

    bool b64encode() {
        buffer.resize(wpos);
        wpos = rpos = 0;
        base64encode(buffer, buffer);
        if (buffer.length()) {
            wpos = buffer.size();
            return true;
        }
        return false;
    }

    bool b64decode() {
        wpos = rpos = 0;
        base64decode(buffer, buffer);
        if (buffer.length()) {
            wpos = buffer.size();
            return true;
        }
        return false;
    }

    bool add_version(unsigned char ver)
    {
        if (wpos + 4 >= int(buffer.size())) buffer.resize(wpos + 4);
        unsigned char *pV = (unsigned char *) (buffer.data() + wpos);
        pV[0] = 'V';
        pV[1] = 'E';
        pV[2] = 'R';
        pV[3] = ver;
        wpos += 4;
        return true;
    }

    bool add(const std::string& txt)
    {
        if (!add(int(txt.size()))) return false;
        if (wpos + txt.size() >= buffer.size()) buffer.resize(wpos + txt.size());
        unsigned char *pV = (unsigned char *) (buffer.data() + wpos);
        memcpy((unsigned char*) pV, (unsigned char*) txt.data(), txt.size());
        wpos += txt.size();
        return true;
    }

    unsigned char get_version()
    {
        if (rpos + 4 > int(buffer.size())) return false;
        unsigned char *pV = (unsigned char *) (buffer.data() + rpos);
        if (pV[0] != 'V') return 0;
        if (pV[1] != 'E') return 0;
        if (pV[2] != 'R') return 0;
        rpos += 4;
        return pV[3];
    }

    bool get(std::string& txt)
    {
        int ts;
        if (!get(ts)) return false;
        if (rpos + ts > int(buffer.size())) return false;
        unsigned char *pBuff = (unsigned char*) buffer.data() + rpos;
        txt.assign((char *) pBuff, ts);
        rpos += ts;
        return true;
    }

    bool add(std::vector<std::string>& val) {
        if (!add(int(val.size()))) return false;
        for (auto v = val.begin(); v!=val.end(); v++) {
            if (!add(*v)) return false;
        }
        return true;
    }

    bool get(std::vector<std::string>& val) {
        int vsize;
        if (!get(vsize)) return false;
        val.clear();
        for (int i=0; i<vsize; i++) {
            std::string v;
            if (!get(v)) return false;
            val.emplace_back(v);
        }
        return true;
    }

    template <typename T>
    bool add(T val) {
        if (wpos + sizeof(T) >= buffer.size()) buffer.resize(wpos + sizeof(T));
        T *pV = (T *) (buffer.data() + wpos);
        *pV = val;
        wpos += sizeof(T);;
        return true;
    }

    template <typename T>
    bool get(T& val) {
        if (rpos + sizeof(T) > buffer.size()) return false;
        T *pV = (T *) (buffer.data() + rpos);
        val = *pV;
        rpos += sizeof(T);
        return true;
    }

    template <typename T>
    bool add(std::vector<T>& val) {
        if (!add(int(val.size()))) return false;
        size_t bs = val.size() * sizeof(T);
        if (wpos + bs >= buffer.size()) buffer.resize(wpos + bs);
        unsigned char *pV = (unsigned char *) (buffer.data() + wpos);
        memcpy((unsigned char*) pV, (unsigned char*) val.data(), bs);
        wpos += bs;
        return true;
    }

    template <typename T>
    bool get(std::vector<T>& val) {
        int vsize;
        if (!get(vsize)) return false;
        if (rpos + vsize*sizeof(T) > buffer.size()) return false;
        val.resize(vsize);
        memcpy((T*) val.data(), (T*) (buffer.data()+rpos), vsize*sizeof(T));
        rpos += vsize*sizeof(T);
        return true;
    }

    template <typename T>
    bool add(std::vector<std::vector<T>>& val) {
        if (!add(int(val.size()))) return false;
        for (auto v = val.begin(); v!=val.end(); v++) {
            if (!add(*v)) return false;
        }
        return true;
    }

    template <typename T>
    bool get(std::vector<std::vector<T>>& val) {
        int vsize;
        if (!get(vsize)) return false;
        val.clear();
        for (int i=0; i<vsize; i++) {
            std::vector<T> v;
            if (!get(v)) return false;
            val.emplace_back(v);
        }
        return true;
    }

    template <typename T1, typename T2>
    bool add(std::map<T1, T2>& val) {
        if (!add(int(val.size()))) return false;
        for (auto v = val.begin(); v!=val.end(); v++) {
            if (!add(v->first)) return false;
            if (!add(v->second)) return false;
        }
        return true;
    }

    template <typename T1, typename T2>
    bool get(std::map<T1, T2>& val) {
        int vsize;
        if (!get(vsize)) return false;
        val.clear();
        for (int i=0; i<vsize; i++) {
            T1 d;
            T2 v;
            if (!get(d)) return false;
            if (!get(v)) return false;
            val[d] = v;
        }
        return true;
    }

    const char* data() {
        return buffer.data();
    }

    size_t size() {
        return wpos;
    }

    std::string& getBuffer() { return buffer; }

protected:
    std::string buffer;
    int wpos = 0;
    int rpos = 0;

};

#endif //MaestroRLTemplate_DATAFACTORY_H
