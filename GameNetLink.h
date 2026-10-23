#pragma once

#include "NetLink.h"
#include "GameHighScores.h"

#include <chrono>
#include <set>

struct GameHighScoresView {
    bool ready = false;
    GameConfigurationIdentity configuration;
    std::vector<GameHighScore> players;
    std::vector<GameHighScore> teams;
};

// Like the former NetLink singleton, independent instances are also supported
// for embedding and integration tests. The application uses instance().
class GameNetLink : public NetLink {
public:
    using NetLink::NetLink;
    using Clock = std::chrono::steady_clock;
    static GameNetLink& instance() { static GameNetLink link; return link; }
    ~GameNetLink() override;

    bool init(const std::string& name);
    bool start_game();
    bool restart_game();
    bool is_game_started() const { return state_.phase != GamePhase::Lobby; }
    const GameSnapshot& snapshot() const { return state_; }
    const std::string& game_error() const { return gameError_; }
    bool is_host() const { return is_server() && state_.host == user_id(); }
    bool can_answer() const;
    void set_game_configuration(GameConfigurationIdentity configuration) { configuration_ = std::move(configuration); }
    const GameConfigurationIdentity& game_configuration() const { return configuration_; }
    GameHighScoresView high_scores();
    bool request_high_scores();

    // Called on the main thread, including while the user is waiting/results.
    void update(Clock::time_point now = Clock::now());
    bool submit_answer(std::size_t task, bool correct, double seconds);
    bool finish_game();
    void leave_game();
    bool is_leaving() const { return leaving_; }
    bool leave_complete() const { return leaveComplete_; }
    // Bounded graceful shutdown; call before closing the application window.
    void shutdown();
    void stop();
    void disconnect();

private:
    struct Answer { std::size_t task; bool correct; double seconds; };
    struct PendingAnswer { Answer answer; Clock::time_point sent; };

    void reset();
    void clear_round_state();
    void handle(const NetLinkEvent& event, Clock::time_point now);
    bool accept_answer(const std::string& sender, const Answer& answer);
    void send_answer(const Answer& answer);
    void publish();
    void finish_if_ready();
    void finalize();
    void mark_departed(const std::string& user, GamePlayerStatus status);
    void acknowledge_stop();
    void send_high_scores(const std::string& user);

    GameSnapshot state_;
    GameConfigurationIdentity configuration_;
    GameHighScoresView remoteHighScores_;
    std::string gameError_;
    std::map<std::string, std::vector<Answer>> accepted_;
    std::map<std::size_t, PendingAnswer> pending_;
    std::set<std::string> stopPending_;
    std::set<std::string> finalPending_;
    std::set<std::string> seenSessions_;
    Clock::time_point nextPublish_{};
    Clock::time_point stopDeadline_{};
    Clock::time_point finalDeadline_{};
    Clock::time_point leaveDeadline_{};
    Clock::time_point lastLeaveSent_{};
    bool leaving_ = false;
    bool leaveComplete_ = false;
};

#define netlink GameNetLink::instance()
