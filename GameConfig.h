#pragma once

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#include <boost/property_tree/json_parser.hpp>
#include "NetLink.h"

struct GameConfigRow {
    std::string variant;
    int count = 0;
    bool operator==(const GameConfigRow& other) const {
        return std::tie(variant, count) == std::tie(other.variant, other.count);
    }
};

struct GameConfigGroup {
    std::string id;
    bool enabled = false;
    std::vector<GameConfigRow> rows;
    bool operator==(const GameConfigGroup& other) const {
        return std::tie(id, enabled, rows) == std::tie(other.id, other.enabled, other.rows);
    }
};

struct GameConfigParams {
    int level = 0;
    std::vector<GameConfigGroup> groups;
    bool operator==(const GameConfigParams& other) const {
        return level == other.level && groups == other.groups;
    }
};

struct GameConfig {
    std::string id;
    std::string name;
    GameConfigParams params;
};

// Kept in local string options so transport and the existing disk format stay unchanged.
class GameConfigStore {
public:
    std::vector<GameConfig> configs;

    GameConfig* find(const std::string& id) {
        const auto it = std::find_if(configs.begin(), configs.end(),
            [&](const auto& config) { return config.id == id; });
        return it == configs.end() ? nullptr : &*it;
    }
    const GameConfig* find(const std::string& id) const {
        return const_cast<GameConfigStore*>(this)->find(id);
    }
    bool hasName(const std::string& name) const {
        return std::any_of(configs.begin(), configs.end(),
            [&](const auto& config) { return config.name == name; });
    }
    std::string add(const std::string& name, const GameConfigParams& params) {
        std::string id;
        do { id = "config-" + std::to_string(nextId++); } while (find(id));
        configs.push_back({id, name, params});
        return id;
    }
    void load(const NetLink& link) {
        configs.clear();
        nextId = 1;
        const auto json = link.get_local_string_option("play.configs");
        if (json.empty()) return;
        try {
            boost::property_tree::ptree document;
            std::istringstream input(json);
            boost::property_tree::read_json(input, document);
            if (document.get<int>("version") != 1) return;
            nextId = std::max(1ULL, document.get<unsigned long long>("next_id"));
            for (const auto& item : document.get_child("configs")) {
                const auto& value = item.second;
                GameConfig config;
                config.id = value.get<std::string>("id");
                config.name = value.get<std::string>("name");
                config.params.level = std::clamp(value.get<int>("level"), 0, 3);
                for (const auto& entry : value.get_child("groups")) {
                    GameConfigGroup group;
                    group.id = entry.second.get<std::string>("id");
                    group.enabled = entry.second.get<bool>("enabled");
                    for (const auto& row : entry.second.get_child("rows"))
                        group.rows.push_back({row.second.get<std::string>("variant"),
                            std::max(0, row.second.get<int>("count"))});
                    config.params.groups.push_back(std::move(group));
                }
                if (config.id.empty() || config.name.empty() || find(config.id) || hasName(config.name))
                    throw std::runtime_error("Invalid game configuration");
                configs.push_back(std::move(config));
            }
        } catch (...) {
            configs.clear();
            nextId = 1;
        }
    }
    void save(NetLink& link) const {
        boost::property_tree::ptree document, entries;
        document.put("version", 1);
        document.put("next_id", nextId);
        for (const auto& config : configs) {
            boost::property_tree::ptree value, groups;
            value.put("id", config.id);
            value.put("name", config.name);
            value.put("level", config.params.level);
            for (const auto& group : config.params.groups) {
                boost::property_tree::ptree entry, rows;
                entry.put("id", group.id);
                entry.put("enabled", group.enabled);
                for (const auto& row : group.rows) {
                    boost::property_tree::ptree item;
                    item.put("variant", row.variant);
                    item.put("count", row.count);
                    rows.push_back({"", item});
                }
                entry.add_child("rows", rows);
                groups.push_back({"", entry});
            }
            value.add_child("groups", groups);
            entries.push_back({"", value});
        }
        document.add_child("configs", entries);
        std::ostringstream output;
        boost::property_tree::write_json(output, document, false);
        link.set_local_option("play.configs", output.str());
    }

private:
    unsigned long long nextId = 1;
};
