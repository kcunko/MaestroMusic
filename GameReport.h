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
    const auto whole = static_cast<long long>(seconds);
    return strprintf("%02lld:%02lld:%05.2f", whole / 3600, (whole / 60) % 60,
                     seconds - static_cast<double>((whole / 60) * 60));
}

inline std::string game_stats_xml(const GameStats& stats, const char* height = "3sc") {
    return strprintf(
        R"(<img name="TickList.png" height="%s" margin-left="1sc"/><text height="%s" margin-right="1sc">%i</text><img name="XList.png" height="%s"/><text height="%s" margin-right="1sc">%i</text><text height="%s" margin-right="1sc">%s: %i</text><text height="%s">%s</text>)",
        height, height, stats.correct, height, height, stats.total - stats.correct,
        height, game_xml(S("Score")).c_str(), stats.score, height, game_time(stats.totalSeconds).c_str());
}

inline std::string game_row_xml(const GamePlayerStats& entry, std::size_t position, bool self) {
    // RLXMLControl is a flat markup format: nested div children are not parsed.
    return strprintf(R"(<text font="comicbd.ttf" height="2.5sc" padding="0.5sc" bgcolor="%s">%zu. %s</text>%s<br height="0.5sc"/>)",
        self ? "205,255,205" : "239,239,255", position, game_xml(entry.name).c_str(),
        game_stats_xml(entry.stats, "2.5sc").c_str());
}

inline std::string game_standings_xml(const GameSnapshot& state, const std::string& selfId, bool all) {
    const auto standings = game_standings(state);
    std::string xml;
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
    return xml;
}

inline std::string game_variant_xml(const GamePlayerStats& entry) {
    std::string xml = strprintf(R"(<text font="comicbd.ttf" height="3sc" margin-top="2sc">%s</text><br/>)",
                               game_xml(entry.name).c_str());
    for (const auto& variant : entry.variants) {
        const auto& stats = variant.second;
        xml += strprintf(
            R"(<text height="2.5sc" margin="0.5sc">%s — %s: %i, %s: %i/%i, %s: %.2f s</text><br/>)",
            game_xml(variant.first).c_str(), game_xml(S("Score")).c_str(), stats.score,
            game_xml(S("CorrectAnswers")).c_str(), stats.correct, stats.total,
            game_xml(S("AverageTime")).c_str(), stats.total ? stats.totalSeconds / stats.total : 0.0);
    }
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
    std::string xml, previousTeam;
    for (const auto& player : players) {
        if (state.teams && player.team != previousTeam) {
            previousTeam = player.team;
            xml += strprintf(R"(<text font="comicbd.ttf" height="3sc" margin-top="2sc">%s</text><br/>)", game_xml(player.team).c_str());
        }
        const auto status = player.id == self && selfFinished && player.status == GamePlayerStatus::Active
            ? GamePlayerStatus::Finished : player.status;
        xml += strprintf(R"(<text height="2.5sc" margin="0.5sc">%s — %s</text><br/>)",
                         game_xml(player.name).c_str(), game_xml(game_status_name(status)).c_str());
    }
    return xml;
}
