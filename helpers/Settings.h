//
// Created by kresi on 10.1.2026..
//
#pragma once

#ifndef MaestroRLTemplate_SETTINGS_H
#define MaestroRLTemplate_SETTINGS_H

#include <string>
#include <map>

#include "helpers.h"
#include "DataFactory.h"

class Settings {
public:
    static Settings &instance() {
        static Settings instance;
        return instance;
    }

    void init() {
        load();
    }

    Settings() {
        filename = getexepath() + ".cfg";
    }

    ~Settings() {
        if (bSave) save();
    }

    void load()
    {
        settings_str.clear();
        settings_int.clear();

        std::string data;

        if (!LoadFile(filename.c_str(), data)) return;

        DataFactory df;
        df.set(data);
        df.unzip();
        df.get_version();
        df.get(settings_str);
        df.get(settings_int);

        bSave = false;
    }

    void save()
    {
        DataFactory df;
        df.add_version(1);
        df.add(settings_str);
        df.add(settings_int);
        df.zip();
        SaveFile(filename.c_str(), df.getBuffer());
        bSave = false;
    }

    void set(const std::string& key, const std::string& value) {
        settings_str[key] = value;
        bSave = true;
    }

    void set(const std::string& key, int value) {
        settings_int[key] = value;
        bSave = true;
    }

    void set(const std::string& key, std::map<std::string, std::string>& vals)
    {
        std::string ndx = key + "_";

        // delete previous
        auto i = settings_str.begin();
        while (i != settings_str.end()) {
            if (i->first.find(ndx) == 0) {
                i = settings_str.erase(i);
            } else {
                i++;
            }
        }

        for (auto & item : vals) {
            settings_str[strprintf("%s_%s", ndx.c_str(), item.first.c_str())] = item.second;
        }

        bSave = true;
    }

    std::string getStr(const std::string& key) {
        auto it = settings_str.find(key);
        if (it != settings_str.end()) {
            return it->second;
        }
        return "";
    }

    int getInt(const std::string& key) {
        auto it = settings_int.find(key);
        if (it != settings_int.end()) {
            return it->second;
        }
        return 0;
    }

    void getStrMap(const std::string& key, std::map<std::string, std::string>& vals) {
        std::string ndx = key + "_";
        // delete previous
        vals.clear();
        for (auto & item : settings_str) {
            if (item.first.find(ndx) == 0) {
                vals[item.first.substr(ndx.length()+1)] = item.second;
            }
        }
    }

protected:

    std::string filename;

    bool bSave = false;

    std::map<std::string, std::string> settings_str;
    std::map<std::string, int> settings_int;

};
#define syssettings Settings::instance()

#endif //MaestroRLTemplate_SETTINGS_H
