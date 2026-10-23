#pragma once

#include "GameSession.h"
#include "StringsManager.h"
#include "helpers.h"
#include "RLXMLControl.h"

// These controls are replaced as snapshots arrive; release their GPU textures.
class GameReportControl : public RLXMLControl {
public:
    using RLXMLControl::RLXMLControl;
    ~GameReportControl() override {
        if (r::IsWindowReady()) {
            if (targetTexture.id) r::UnloadRenderTexture(targetTexture);
            if (drawTexture.id) r::UnloadRenderTexture(drawTexture);
        }
    }
};

inline std::string game_xml(const std::string& value) {
    std::string result;
    for (const auto c : value) {
        switch (c) {
            case '&': result += "&amp;"; break;
            case '<': result += "&lt;"; break;
            case '>': result += "&gt;"; break;
            case '"': result += "&quot;"; break;
            case '\'': result += "&apos;"; break;
            default: result += c;
        }
    }
    return result;
}

inline std::string game_time(double seconds) {
    const auto whole = static_cast<long long>(std::max(0.0, seconds));
    return strprintf("%02lld:%02lld", whole / 60, whole % 60);
}

inline std::string game_cell_xml(const std::string& value, const char* icon = "", const char* name = "") {
    return strprintf(
        R"(<td align="center" padding="0.5sc">%s<text name="%s" height="2.5sc">%s</text></td>)",
        *icon ? strprintf(R"(<img name="%s" height="2.5sc" margin-right="0.3sc"/>)", icon).c_str() : "",
        name, game_xml(value).c_str());
}

inline std::string game_table_header_xml(const std::vector<std::string>& labels) {
    std::string xml = R"(<table width="100%" align="left" margin-bottom="1sc"><tr bgcolor="white">)";
    for (const auto& label : labels) {
        xml += game_cell_xml(S(label), label == "CorrectAnswers" ? "TickList.png" :
                            label == "IncorrectAnswers" ? "XList.png" : "");
    }
    return xml + "</tr>";
}

inline std::string game_stats_xml(const GameStats& stats, bool average = false) {
    return game_cell_xml(std::to_string(stats.correct)) +
        game_cell_xml(std::to_string(stats.total - stats.correct)) +
        game_cell_xml(std::to_string(stats.score)) +
        game_cell_xml(game_time(average && stats.total ? stats.totalSeconds / stats.total : stats.totalSeconds));
}

inline std::string game_summary_xml(const GameStats& stats, bool live = false) {
    return game_table_header_xml({"CorrectAnswers", "IncorrectAnswers", "Score", "Time"}) +
        "<tr>" + (live ?
            game_cell_xml(std::to_string(stats.correct), "", "correct") +
            game_cell_xml(std::to_string(stats.total - stats.correct), "", "incorrect") +
            game_cell_xml(std::to_string(stats.score), "", "score") +
            game_cell_xml(game_time(stats.totalSeconds), "", "totalTime") : game_stats_xml(stats)) +
        "</tr></table>";
}

inline std::string game_row_xml(const GamePlayerStats& entry, std::size_t position, bool self) {
    return strprintf(R"(<tr bgcolor="%s">)", self ? "205,255,205" : "239,239,255") +
        game_cell_xml(std::to_string(position) + ".") + game_cell_xml(entry.name) +
        game_stats_xml(entry.stats) + "</tr>";
}

inline std::string game_standings_xml(const GameSnapshot& state, const std::string& selfId, bool all) {
    const auto standings = game_standings(state);
    std::string xml = game_table_header_xml({"Place", state.teams ? "Team" : "Player",
                                            "CorrectAnswers", "IncorrectAnswers", "Score", "Time"});
    bool ownIncluded = false;
    for (std::size_t i = 0; i < standings.size(); ++i) {
        const bool own = standings[i].id == selfId;
        if (all || i < 3) {
            xml += game_row_xml(standings[i], i + 1, own);
            ownIncluded = ownIncluded || own;
        }
    }
    if (!all && !ownIncluded) for (std::size_t i = 0; i < standings.size(); ++i) {
        if (standings[i].id == selfId) xml += game_row_xml(standings[i], i + 1, true);
    }
    return xml + "</table>";
}

inline std::string game_high_scores_xml(const std::vector<GameHighScore>& rows, bool teams,
                                        const std::string& session = {}, const std::string& self = {}) {
    auto xml = game_table_header_xml({"Place", teams ? "Team" : "Player", "Score",
                                      "CorrectAnswers", "IncorrectAnswers", "Time"});
    for (std::size_t index = 0; index < rows.size(); ++index) {
        const auto& row = rows[index];
        const bool current = !session.empty() && row.session == session;
        const bool own = current && row.participant == self;
        xml += "<tr";
        if (current) xml += R"( bgcolor="239,255,239")";
        if (own) xml += R"( border="223,223,223,255,2")";
        xml += ">" + game_cell_xml(std::to_string(index + 1) + ".");
        std::string name = row.name;
        if (teams && !row.members.empty()) {
            name += " (";
            for (std::size_t i = 0; i < row.members.size(); ++i) name += (i ? ", " : "") + row.members[i];
            name += ")";
        }
        xml += game_cell_xml(name) + game_cell_xml(std::to_string(row.stats.score)) +
            game_cell_xml(std::to_string(row.stats.correct)) +
            game_cell_xml(std::to_string(row.stats.total - row.stats.correct)) +
            game_cell_xml(game_time(row.stats.totalSeconds)) + "</tr>";
    }
    xml += "</table>";
    if (rows.empty()) xml += strprintf(R"(<text height="2.5sc">%s</text><br/>)", game_xml(S("NoHighScores")).c_str());
    return xml;
}

inline std::string game_configuration_xml(const GameConfigurationIdentity& configuration) {
    return strprintf(R"(<text name="gameConfiguration" font="comicbd.ttf" height="3sc" margin-bottom="1sc">%s</text><br/>)",
                     game_xml(configuration.name).c_str());
}

inline std::string game_variant_xml(const GamePlayerStats& entry) {
    std::string xml;
    if (!entry.name.empty()) xml = strprintf(R"(<text font="comicbd.ttf" height="3sc" margin-top="2sc">%s</text><br/>)",
                                           game_xml(entry.name).c_str());
    xml += game_table_header_xml({"Formula", "CorrectAnswers", "IncorrectAnswers", "Score", "AverageTime"});
    for (const auto& variant : entry.variants)
        xml += "<tr>" + game_cell_xml(variant.first) + game_stats_xml(variant.second, true) + "</tr>";
    xml += "</table>";
    if (entry.variants.empty()) xml += strprintf(R"(<text height="2.5sc">%s</text><br/>)", game_xml(S("NoAnswers")).c_str());
    return xml;
}

inline std::string game_status_name(GamePlayerStatus status) {
    switch (status) {
        case GamePlayerStatus::Active: return S("PlayerPlaying");
        case GamePlayerStatus::Finished: return S("PlayerFinished");
        case GamePlayerStatus::Left: return S("PlayerLeft");
        case GamePlayerStatus::Disconnected: return S("PlayerDisconnected");
        case GamePlayerStatus::Stopped: return S("PlayerStopped");
    }
    return {};
}

inline std::string game_roster_xml(const GameSnapshot& state, const std::string& self, bool selfFinished) {
    std::vector<GamePlayerStats> players;
    for (const auto& item : state.players) players.push_back(item.second);
    std::sort(players.begin(), players.end(), [](const auto& a, const auto& b) {
        if (a.team != b.team) return a.team < b.team;
        if (a.name != b.name) return a.name < b.name;
        return a.id < b.id;
    });
    std::string xml = state.teams ? game_table_header_xml({"Team", "Player", "Status"}) :
        game_table_header_xml({"Player", "Status"});
    for (const auto& player : players) {
        const auto status = player.id == self && selfFinished && player.status == GamePlayerStatus::Active
            ? GamePlayerStatus::Finished : player.status;
        xml += "<tr>";
        if (state.teams) xml += game_cell_xml(player.team);
        xml += game_cell_xml(player.name) + game_cell_xml(game_status_name(status)) + "</tr>";
    }
    return xml + "</table>";
}
