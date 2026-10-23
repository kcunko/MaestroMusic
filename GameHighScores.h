#pragma once

#include "GameSession.h"
#include "NetLink.h"
#include <atomic>
#include <chrono>
#include <set>
#include <sstream>
#include <stdexcept>
#include <boost/property_tree/json_parser.hpp>

inline std::string game_session_id() {
    static std::atomic<unsigned long long> sequence{0};
    return std::to_string(std::chrono::system_clock::now().time_since_epoch().count()) +
        ":" + std::to_string(++sequence);
}

inline void game_sort_high_scores(std::vector<GameHighScore>& rows) {
    std::sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) {
        if (a.stats.score != b.stats.score) return a.stats.score > b.stats.score;
        if (a.stats.totalSeconds != b.stats.totalSeconds) return a.stats.totalSeconds < b.stats.totalSeconds;
        return a.id < b.id;
    });
}

inline std::vector<GameHighScore> game_session_high_scores(const GameSnapshot& state) {
    std::vector<GameHighScore> rows;
    for (const auto& entry : game_standings(state)) {
        GameHighScore row;
        row.session = state.session;
        row.participant = entry.id;
        row.id = state.session + ":" + entry.id;
        row.name = entry.name;
        row.stats = entry.stats;
        if (state.teams) for (const auto& player : state.players)
            if (player.second.team == entry.id) row.members.push_back(player.second.name);
        rows.push_back(std::move(row));
    }
    return rows;
}

inline boost::property_tree::ptree game_high_scores_tree(const std::vector<GameHighScore>& rows) {
    boost::property_tree::ptree entries;
    for (const auto& row : rows) {
        boost::property_tree::ptree value, members;
        value.put("id", row.id);
        value.put("session", row.session);
        value.put("participant", row.participant);
        value.put("name", row.name);
        value.put("correct", row.stats.correct);
        value.put("total", row.stats.total);
        value.put("score", row.stats.score);
        value.put("seconds", row.stats.totalSeconds);
        for (const auto& member : row.members) {
            boost::property_tree::ptree item;
            item.put_value(member);
            members.push_back({"", item});
        }
        value.add_child("members", members);
        entries.push_back({"", value});
    }
    return entries;
}

inline std::vector<GameHighScore> game_read_high_scores(const boost::property_tree::ptree& entries,
                                                       std::size_t limit = 10020) {
    std::vector<GameHighScore> rows;
    std::set<std::string> ids;
    for (const auto& item : entries) {
        if (rows.size() >= limit) throw std::runtime_error("Too many high scores");
        const auto& value = item.second;
        GameHighScore row;
        row.id = value.get<std::string>("id");
        row.session = value.get<std::string>("session");
        row.participant = value.get<std::string>("participant");
        row.name = value.get<std::string>("name");
        row.stats.correct = value.get<int>("correct");
        row.stats.total = value.get<int>("total");
        row.stats.score = value.get<int>("score");
        row.stats.totalSeconds = value.get<double>("seconds");
        if (row.id.empty() || row.session.empty() || row.participant.empty() || !ids.insert(row.id).second ||
            row.stats.correct < 0 || row.stats.total < row.stats.correct || row.stats.score < 0 ||
            !std::isfinite(row.stats.totalSeconds) || row.stats.totalSeconds < 0)
            throw std::runtime_error("Invalid high score");
        for (const auto& member : value.get_child("members")) row.members.push_back(member.second.get_value<std::string>());
        rows.push_back(std::move(row));
    }
    game_sort_high_scores(rows);
    return rows;
}

inline std::string game_high_scores_json(const std::vector<GameHighScore>& rows) {
    boost::property_tree::ptree document;
    document.put("version", 1);
    document.add_child("rows", game_high_scores_tree(rows));
    std::ostringstream output;
    boost::property_tree::write_json(output, document, false);
    return output.str();
}

inline std::vector<GameHighScore> game_high_scores_from_json(const std::string& json, std::size_t limit = 10020) {
    boost::property_tree::ptree document;
    std::istringstream input(json);
    boost::property_tree::read_json(input, document);
    if (document.get<int>("version") != 1) throw std::runtime_error("Unsupported high scores version");
    return game_read_high_scores(document.get_child("rows"), limit);
}

// One record per configuration/category. Reuse the atomic local-options persistence.
class GameHighScoresStore {
public:
    explicit GameHighScoresStore(NetLink& link) : link_(link) {}

    std::vector<GameHighScore> load(const std::string& configuration, bool teams) const {
        const auto json = link_.get_local_string_option(key(configuration, teams));
        if (json.empty()) return {};
        try { return game_high_scores_from_json(json, 20); }
        catch (...) { return {}; }
    }

    void clear(const std::string& configuration) {
        for (const bool teams : {false, true})
            if (!link_.get_local_string_option(key(configuration, teams)).empty())
                link_.set_local_option(key(configuration, teams), std::string{});
    }

    std::vector<GameHighScore> record(const GameSnapshot& state) {
        if (state.phase != GamePhase::Finished || state.connectionLost) return {};
        auto rows = load(state.configuration.id, state.teams);
        std::set<std::string> ids;
        for (const auto& row : rows) ids.insert(row.id);
        for (auto& row : game_session_high_scores(state))
            if (ids.insert(row.id).second) rows.push_back(std::move(row));
        game_sort_high_scores(rows);
        auto persistent = rows;
        if (persistent.size() > 20) persistent.resize(20);
        link_.set_local_option(key(state.configuration.id, state.teams), game_high_scores_json(persistent));
        return rows;
    }

private:
    static std::string key(const std::string& configuration, bool teams) {
        return "play.highscores." + configuration + (teams ? ".teams" : ".players");
    }
    NetLink& link_;
};
