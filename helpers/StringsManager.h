//
// Created by kresi on 16.1.2026..
//
#pragma once

#ifndef MaestroRLTemplate_STRINGSMANAGER_H
#define MaestroRLTemplate_STRINGSMANAGER_H

#include <boost/algorithm/string.hpp>
#include "AssetManager.h"

class StringsManager {

public:
    static StringsManager &instance() {
        static StringsManager instance;
        return instance;
    }

    StringsManager()
    {
        std::string value;
        if (!assetmanager.get("strings.csv", value)) {
            return;
        }
        std::string res((char *) value.data(), value.size());

        boost::replace_all(res, "\r", "\n");
        boost::replace_all(res, "\n\n", "\n");

        std::vector<std::string> lines;
        boost::split(lines, res, boost::is_any_of("\n"));

        if (lines.size() < 2) return;

        int pos = 0;
        for (auto & l : lines) {
            pos++;
            if (pos == 1) {
                boost::split(langs, l, boost::is_any_of(";"));
                if (langs.size() < 2) throw std::runtime_error("Missing language at header of string.csv asset");
                currentLang = langs[1];
                continue;
            }
            std::vector<std::string> data;
            boost::split(data, l, boost::is_any_of(";"));

            /*
            if (data.size()!=langs.size()) {
                throw std::runtime_error(strprintf("Invalid strings.csv asset at position %i", pos).c_str());
            }
            */

            std::map<std::string, std::string> outval;
            for (int i = 1; i < langs.size(); i++) {
                if (i<data.size()) outval[langs[i]] = data[i];
                else outval[langs[i]] = data[0];
            }
            strings[data[0]] = outval;
        }
    }

    const std::string& get(const std::string& key, const std::string& lang = "") {
        auto it = strings.find(key);
        if (it == strings.end()) return key;
        if (lang.empty()) {
            if (currentLang.compare(langs[0])==0) return it->first;
        } else {
            if (lang.compare(langs[0]) == 0) return it->first;
        }
        auto it2 = it->second.find(lang.empty()?currentLang:lang);
        if (it2 == it->second.end()) return key;
        return it2->second;
    }

    bool setLang(const std::string& lang)
    {
        auto it = std::find(langs.begin(), langs.end(), lang);
        if (it == langs.end()) return false;
        currentLang = lang;
        return true;
    }

    const std::string& getLang() {
        return currentLang;
    }

protected:
    std::string currentLang;
    std::vector<std::string> langs;
    std::map<std::string, std::map<std::string, std::string>> strings;

};

#define stringmanager StringsManager::instance()

#define S(t) stringmanager.get(t)
#define SL(t,l) stringmanager.get(t,l)

#endif //MaestroRLTemplate_STRINGSMANAGER_H
