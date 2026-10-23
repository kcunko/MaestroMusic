#include "GameNetLink.h"

#include <atomic>
#include <charconv>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <thread>

namespace {
using Fields = std::vector<std::string>;
constexpr auto PublishInterval = std::chrono::seconds(3);
constexpr auto RetryInterval = std::chrono::seconds(1);
constexpr auto CloseTimeout = std::chrono::seconds(3);

std::string number(double value) {
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream << std::setprecision(17) << value;
    return stream.str();
}

struct Reader {
    const Fields& fields;
    std::size_t pos = 0;
    std::string text() {
        if (pos == fields.size()) throw std::runtime_error("Incomplete game message");
        return fields[pos++];
    }
    std::uint64_t integer(std::uint64_t maximum = std::numeric_limits<int>::max()) {
        const auto value = text();
        std::uint64_t result = 0;
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
        if (parsed.ec != std::errc() || parsed.ptr != value.data() + value.size() || result > maximum)
            throw std::runtime_error("Invalid game integer");
        return result;
    }
    double seconds() {
        std::istringstream stream(text());
        stream.imbue(std::locale::classic());
        double result;
        if (!(stream >> result) || stream.peek() != std::char_traits<char>::eof() ||
            !std::isfinite(result) || result < 0 || result > 31536000.0)
            throw std::runtime_error("Invalid game duration");
        return result;
    }
    void end() const {
        if (pos != fields.size()) throw std::runtime_error("Unexpected game fields");
    }
};

void write_stats(Fields& fields, const GameStats& stats) {
    fields.insert(fields.end(), {std::to_string(stats.correct), std::to_string(stats.total),
        std::to_string(stats.score), number(stats.totalSeconds)});
}

GameStats read_stats(Reader& reader) {
    GameStats stats;
    stats.correct = static_cast<int>(reader.integer());
    stats.total = static_cast<int>(reader.integer());
    stats.score = static_cast<int>(reader.integer());
    stats.totalSeconds = reader.seconds();
    if (stats.correct > stats.total) throw std::runtime_error("Invalid game counts");
    return stats;
}

Fields encode_state(const GameSnapshot& state, bool includeTasks) {
    Fields fields{state.session, "1", state.host, state.configuration.id, state.configuration.name, state.teams ? "1" : "0",
        std::to_string(state.revision), std::to_string(static_cast<int>(state.phase)),
        std::to_string(includeTasks ? state.tasks.size() : 0)};
    if (includeTasks) for (const auto& task : state.tasks) {
        fields.insert(fields.end(), {task.formula, task.formula_variant,
            std::to_string(task.level), std::to_string(task.n1), std::to_string(task.n2),
            std::to_string(task.n1len), std::to_string(task.n2len),
            std::to_string(task.helper_factor_index)});
        // Signed offsets are encoded as decimal text, independently of counters.
        fields.push_back(std::to_string(task.f1));
        fields.push_back(std::to_string(task.f2));
    }
    fields.push_back(std::to_string(state.players.size()));
    for (const auto& item : state.players) {
        const auto& player = item.second;
        fields.insert(fields.end(), {player.id, player.name, player.team,
            std::to_string(static_cast<int>(player.status))});
        write_stats(fields, player.stats);
        fields.push_back(std::to_string(player.variants.size()));
        for (const auto& variant : player.variants) {
            fields.push_back(variant.first);
            write_stats(fields, variant.second);
        }
    }
    fields.push_back(game_high_scores_json(state.highScores));
    return fields;
}

GameSnapshot decode_state(const Fields& fields, const std::vector<MathTask>& previousTasks) {
    Reader reader{fields};
    GameSnapshot state;
    state.session = reader.text();
    if (reader.text() != "1") throw std::runtime_error("Incompatible game version. Update all participants.");
    state.host = reader.text();
    state.configuration.id = reader.text();
    state.configuration.name = reader.text();
    state.teams = reader.integer(1) != 0;
    state.revision = reader.integer(std::numeric_limits<std::uint64_t>::max());
    state.phase = static_cast<GamePhase>(reader.integer(static_cast<int>(GamePhase::Finished)));
    const auto taskCount = reader.integer(100000);
    const auto signed_integer = [&reader] {
        const auto value = reader.text();
        int result;
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
        if (parsed.ec != std::errc() || parsed.ptr != value.data() + value.size())
            throw std::runtime_error("Invalid task offset");
        return result;
    };
    for (std::size_t i = 0; i < taskCount; ++i) {
        MathTask task;
        task.formula = reader.text();
        task.formula_variant = reader.text();
        task.level = static_cast<int>(reader.integer(3));
        task.n1 = static_cast<int>(reader.integer());
        task.n2 = static_cast<int>(reader.integer());
        task.n1len = static_cast<int>(reader.integer(9));
        task.n2len = static_cast<int>(reader.integer(9));
        task.helper_factor_index = static_cast<int>(reader.integer(9));
        task.f1 = signed_integer();
        task.f2 = signed_integer();
        state.tasks.push_back(std::move(task));
    }
    if (!taskCount) state.tasks = previousTasks;
    const auto playerCount = reader.integer(10000);
    for (std::size_t i = 0; i < playerCount; ++i) {
        GamePlayerStats player;
        player.id = reader.text();
        player.name = reader.text();
        player.team = reader.text();
        player.status = static_cast<GamePlayerStatus>(reader.integer(static_cast<int>(GamePlayerStatus::Stopped)));
        player.stats = read_stats(reader);
        const auto variantCount = reader.integer(1000);
        for (std::size_t v = 0; v < variantCount; ++v) {
            const auto variant = reader.text();
            player.variants.emplace(variant, read_stats(reader));
        }
        if (player.id.empty() || !state.players.emplace(player.id, player).second)
            throw std::runtime_error("Invalid game roster");
    }
    state.highScores = game_high_scores_from_json(reader.text());
    reader.end();
    if (state.session.empty() || state.tasks.empty() || !state.players.count(state.host))
        throw std::runtime_error("Invalid game session");
    return state;
}
}

GameNetLink::~GameNetLink() { shutdown(); }

void GameNetLink::reset() {
    state_ = {};
    remoteHighScores_ = {};
    seenSessions_.clear();
    clear_round_state();
    poll_events();
}

void GameNetLink::clear_round_state() {
    gameError_.clear();
    accepted_.clear();
    pending_.clear();
    stopPending_.clear();
    finalPending_.clear();
    nextPublish_ = stopDeadline_ = finalDeadline_ = leaveDeadline_ = lastLeaveSent_ = {};
    leaving_ = leaveComplete_ = false;
}

bool GameNetLink::init(const std::string& name) {
    if (!NetLink::init(name)) return false;
    reset();
    configuration_ = {};
    return true;
}

GameHighScoresView GameNetLink::high_scores() {
    if (!is_server() && (is_connected() || remoteHighScores_.ready)) return remoteHighScores_;
    GameHighScoresStore store(*this);
    return {true, configuration_, store.load(configuration_.id, false), store.load(configuration_.id, true)};
}

bool GameNetLink::request_high_scores() {
    if (!is_connected() || is_server()) return false;
    return send_to_server("game.highscores.request", {"1"});
}

void GameNetLink::send_high_scores(const std::string& user) {
    const auto view = high_scores();
    send_to(user, "game.highscores", {"1", view.configuration.id, view.configuration.name,
        game_high_scores_json(view.players), game_high_scores_json(view.teams)});
}

bool GameNetLink::start_game() {
    if (!is_server()) return false;
    if (is_game_started()) return true;
    std::map<std::string, int> options;
    get_local_int_options(options);
    auto tasks = generate_game_tasks(options, get_local_int_option("level"));
    if (tasks.empty()) {
        gameError_ = "Odaberite barem jedan zadatak za igru.";
        return false;
    }
    if (!set_accepting_clients(false)) return false;
    static std::atomic<std::uint64_t> sequence{0};
    state_.session = user_id() + ":" + std::to_string(Clock::now().time_since_epoch().count()) +
        ":" + std::to_string(++sequence);
    state_.host = user_id();
    state_.configuration = configuration_;
    state_.teams = !get_connection_options().empty();
    state_.tasks = std::move(tasks);
    state_.phase = GamePhase::Playing;
    state_.revision = 1;
    for (const auto& entry : get_users()) {
        const auto split = state_.teams ? entry.find('/') : std::string::npos;
        GamePlayerStats player;
        player.id = split == std::string::npos ? entry : entry.substr(split + 1);
        player.team = split == std::string::npos ? "" : entry.substr(0, split);
        player.name = player.id.substr(0, player.id.rfind('_'));
        state_.players.emplace(player.id, std::move(player));
    }
    if (!broadcast("game.start", encode_state(state_, true))) {
        gameError_ = "Nije moguće poslati početak igre.";
        state_ = {};
        set_accepting_clients(true);
        return false;
    }
    nextPublish_ = Clock::now();
    return true;
}

bool GameNetLink::restart_game() {
    if (!is_host() || state_.phase != GamePhase::Finished) return false;
    GameSnapshot next;
    next.tasks = regenerate_game_tasks(state_.tasks);
    if (next.tasks.empty()) {
        gameError_ = "Nije moguće generirati zadatke za novu igru.";
        return false;
    }
    next.session = user_id() + ":" + game_session_id();
    next.host = state_.host;
    next.configuration = state_.configuration;
    next.teams = state_.teams;
    next.phase = GamePhase::Playing;
    next.revision = 1;
    for (const auto& entry : get_users()) {
        const auto split = next.teams ? entry.find('/') : std::string::npos;
        const auto id = split == std::string::npos ? entry : entry.substr(split + 1);
        const auto old = state_.players.find(id);
        if (old == state_.players.end() || old->second.status == GamePlayerStatus::Left ||
            old->second.status == GamePlayerStatus::Disconnected) continue;
        GamePlayerStats player;
        player.id = id;
        player.name = old->second.name;
        player.team = old->second.team;
        next.players.emplace(id, std::move(player));
    }
    if (!broadcast("game.start", encode_state(next, true))) {
        gameError_ = "Nije moguće poslati početak nove igre.";
        return false;
    }
    clear_round_state();
    state_ = std::move(next);
    nextPublish_ = Clock::now();
    return true;
}

bool GameNetLink::can_answer() const {
    const auto self = state_.players.find(user_id());
    return state_.phase == GamePhase::Playing && !leaving_ && self != state_.players.end() &&
        self->second.status == GamePlayerStatus::Active;
}

bool GameNetLink::accept_answer(const std::string& sender, const Answer& answer) {
    const auto found = state_.players.find(sender);
    if (found == state_.players.end() || answer.task >= state_.tasks.size() ||
        !std::isfinite(answer.seconds) || answer.seconds < 0 || answer.seconds > 31536000.0) return false;
    auto& answers = accepted_[sender];
    if (answer.task < answers.size()) {
        const auto& previous = answers[answer.task];
        return previous.correct == answer.correct && previous.seconds == answer.seconds;
    }
    auto& player = found->second;
    if (state_.phase == GamePhase::Finished || player.status != GamePlayerStatus::Active ||
        answer.task != answers.size()) return false;
    answers.push_back(answer);
    player.stats.add(answer.correct, answer.seconds);
    player.variants[state_.tasks[answer.task].formula_variant].add(answer.correct, answer.seconds);
    if (answers.size() == state_.tasks.size()) player.status = GamePlayerStatus::Finished;
    ++state_.revision;
    return true;
}

void GameNetLink::send_answer(const Answer& answer) {
    send_to_server("game.answer", {state_.session, std::to_string(answer.task),
        answer.correct ? "1" : "0", number(answer.seconds)});
}

bool GameNetLink::submit_answer(std::size_t task, bool correct, double seconds) {
    if (!can_answer() || task >= state_.tasks.size() || !std::isfinite(seconds) || seconds < 0 ||
        seconds > 31536000.0) return false;
    const Answer answer{task, correct, seconds};
    if (is_host()) {
        const auto accepted = accept_answer(user_id(), answer);
        finish_if_ready();
        return accepted;
    }
    if (pending_.count(task)) return false;
    pending_.emplace(task, PendingAnswer{answer, Clock::now()});
    send_answer(answer);
    return true;
}

void GameNetLink::publish() {
    broadcast(state_.phase == GamePhase::Finished ? "game.final" : "game.state", encode_state(state_, false));
}

void GameNetLink::mark_departed(const std::string& user, GamePlayerStatus status) {
    const auto found = state_.players.find(user);
    if (found == state_.players.end() || state_.phase == GamePhase::Finished) return;
    // Finished participants retain that status, even after closing their window.
    if (found->second.status == GamePlayerStatus::Active) {
        found->second.status = status;
        ++state_.revision;
    }
    stopPending_.erase(user);
    finalPending_.erase(user);
}

void GameNetLink::finalize() {
    if (state_.phase == GamePhase::Finished) return;
    for (auto& item : state_.players) {
        if (item.second.status == GamePlayerStatus::Active) item.second.status = GamePlayerStatus::Stopped;
    }
    state_.phase = GamePhase::Finished;
    state_.highScores = GameHighScoresStore(*this).record(state_);
    ++state_.revision;
    finalPending_.clear();
    for (const auto& item : state_.players) {
        if (item.first != user_id() && item.second.status != GamePlayerStatus::Left &&
            item.second.status != GamePlayerStatus::Disconnected) finalPending_.insert(item.first);
    }
    finalDeadline_ = Clock::now() + CloseTimeout;
    publish();
}

void GameNetLink::finish_if_ready() {
    if (state_.phase == GamePhase::Lobby || state_.phase == GamePhase::Finished) return;
    if (state_.phase == GamePhase::Stopping) {
        if (stopPending_.empty()) finalize();
        return;
    }
    for (const auto& item : state_.players) if (item.second.status == GamePlayerStatus::Active) return;
    finalize();
}

bool GameNetLink::finish_game() {
    if (!is_host() || state_.phase == GamePhase::Lobby) return false;
    if (state_.phase != GamePhase::Playing) return true;
    state_.phase = GamePhase::Stopping;
    ++state_.revision;
    stopPending_.clear();
    for (const auto& item : state_.players) {
        if (item.first != user_id() && item.second.status == GamePlayerStatus::Active)
            stopPending_.insert(item.first);
    }
    stopDeadline_ = Clock::now() + CloseTimeout;
    broadcast("game.stop", {state_.session});
    finish_if_ready();
    return true;
}

void GameNetLink::acknowledge_stop() {
    // WebSocket preserves order: every pending answer precedes this marker.
    for (const auto& item : pending_) send_answer(item.second.answer);
    send_to_server("game.stopped", {state_.session});
}

void GameNetLink::handle(const NetLinkEvent& event, Clock::time_point now) {
    if (event.type == NetLinkEvent::Type::Connected) {
        if (is_server()) send_high_scores(event.sender);
        else request_high_scores();
        return;
    }
    if (event.type == NetLinkEvent::Type::Disconnected) {
        if (is_host()) {
            // A user can reconnect in the lobby before queued events are read.
            // The frozen roster refers to the currently registered connection.
            for (const auto& user : get_users()) {
                const auto split = state_.teams ? user.find('/') : std::string::npos;
                if ((split == std::string::npos ? user : user.substr(split + 1)) == event.sender) return;
            }
            mark_departed(event.sender, GamePlayerStatus::Disconnected);
            finalPending_.erase(event.sender);
            finish_if_ready();
        } else if (event.sender.empty() && is_game_started() && state_.phase != GamePhase::Finished) {
            state_.phase = GamePhase::Finished;
            state_.connectionLost = true;
            ++state_.revision;
            pending_.clear();
        }
        if (leaving_) leaveComplete_ = true;
        return;
    }
    if (event.type != NetLinkEvent::Type::Message) return;
    // Lobby requests have no game session yet and must precede the session guard.
    if (is_server() && event.topic == "game.highscores.request") {
        if (event.fields != Fields{"1"}) throw std::runtime_error("Incompatible game version. Update all participants.");
        send_high_scores(event.sender);
        return;
    }
    if (!is_server() && event.topic == "game.highscores") {
        if (event.fields.size() != 5 || event.fields[0] != "1")
            throw std::runtime_error("Incompatible game version. Update all participants.");
        GameHighScoresView view;
        view.configuration = {event.fields[1], event.fields[2]};
        view.players = game_high_scores_from_json(event.fields[3], 20);
        view.teams = game_high_scores_from_json(event.fields[4], 20);
        view.ready = true;
        remoteHighScores_ = std::move(view);
        return;
    }
    if (!is_server() && event.topic == "game.start") {
        if (leaving_ || state_.connectionLost ||
            (state_.phase != GamePhase::Lobby && state_.phase != GamePhase::Finished)) return;
        auto state = decode_state(event.fields, {});
        if (state.phase != GamePhase::Playing || !state.players.count(user_id()) ||
            seenSessions_.count(state.session) ||
            (!state_.host.empty() && (state.host != state_.host || state.teams != state_.teams))) return;
        clear_round_state();
        seenSessions_.insert(state.session);
        state_ = std::move(state);
        return;
    }
    if (event.fields.empty() || event.fields.front() != state_.session || !is_game_started()) return;
    if (is_host()) {
        if (!state_.players.count(event.sender)) return;
        Reader reader{event.fields};
        reader.text();
        if (event.topic == "game.answer") {
            Answer answer;
            answer.task = static_cast<std::size_t>(reader.integer());
            answer.correct = reader.integer(1) != 0;
            answer.seconds = reader.seconds();
            reader.end();
            if (accept_answer(event.sender, answer)) {
                send_to(event.sender, "game.answer_ack", {state_.session, std::to_string(answer.task)});
                finish_if_ready();
            }
        } else if (event.topic == "game.leave") {
            reader.end();
            mark_departed(event.sender, GamePlayerStatus::Left);
            send_to(event.sender, "game.leave_ack", {state_.session});
            finish_if_ready();
        } else if (event.topic == "game.stopped") {
            reader.end();
            stopPending_.erase(event.sender);
            if (state_.phase == GamePhase::Stopping) {
                auto& player = state_.players.at(event.sender);
                if (player.status == GamePlayerStatus::Active) {
                    player.status = GamePlayerStatus::Stopped;
                    ++state_.revision;
                }
                finish_if_ready();
            }
        } else if (event.topic == "game.final_ack") {
            reader.end();
            finalPending_.erase(event.sender);
        }
        return;
    }
    if (event.topic == "game.state" || event.topic == "game.final") {
        auto state = decode_state(event.fields, state_.tasks);
        if (state.host != state_.host || state.teams != state_.teams || !state.players.count(user_id())) return;
        if (event.topic == "game.final" && state.phase != GamePhase::Finished) return;
        if (state.revision > state_.revision && state_.phase != GamePhase::Finished) state_ = std::move(state);
        if (event.topic == "game.final") {
            pending_.clear();
            send_to_server("game.final_ack", {state_.session});
        }
    } else if (event.topic == "game.answer_ack") {
        Reader reader{event.fields}; reader.text();
        const auto task = reader.integer(); reader.end();
        pending_.erase(static_cast<std::size_t>(task));
    } else if (event.topic == "game.stop" && event.fields.size() == 1 && state_.phase != GamePhase::Finished) {
        state_.phase = GamePhase::Stopping;
        ++state_.revision;
        acknowledge_stop();
    } else if (event.topic == "game.leave_ack" && event.fields.size() == 1 && leaving_) {
        leaveComplete_ = true;
        NetLink::disconnect();
    }
    (void)now;
}

void GameNetLink::update(Clock::time_point now) {
    for (const auto& event : poll_events()) {
        try { handle(event, now); }
        catch (const std::exception& error) { gameError_ = error.what(); }
    }
    if (is_host()) {
        if (state_.phase == GamePhase::Stopping && now >= stopDeadline_) finalize();
        if (state_.phase != GamePhase::Lobby && now >= nextPublish_) {
            publish();
            nextPublish_ = now + PublishInterval;
        }
    } else {
        if (state_.phase != GamePhase::Finished) {
            for (auto& item : pending_) if (now - item.second.sent >= RetryInterval) {
                send_answer(item.second.answer);
                item.second.sent = now;
            }
        }
        if (leaving_ && !leaveComplete_) {
            if (!is_connected() || now >= leaveDeadline_) {
                leaveComplete_ = true;
                NetLink::disconnect();
            } else if (now - lastLeaveSent_ >= RetryInterval) {
                for (const auto& item : pending_) send_answer(item.second.answer);
                send_to_server("game.leave", {state_.session});
                lastLeaveSent_ = now;
            }
        }
    }
}

void GameNetLink::leave_game() {
    if (is_host() || leaving_) return;
    leaving_ = true;
    leaveDeadline_ = Clock::now() + CloseTimeout;
    lastLeaveSent_ = Clock::now() - RetryInterval;
    update();
}

void GameNetLink::shutdown() {
    if (is_host() && state_.phase != GamePhase::Lobby) {
        finish_game();
        const auto deadline = Clock::now() + CloseTimeout * 2;
        while (Clock::now() < deadline && (state_.phase != GamePhase::Finished ||
               (!finalPending_.empty() && Clock::now() < finalDeadline_))) {
            update();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    } else if (is_connected() && is_game_started() && state_.phase != GamePhase::Finished) {
        leave_game();
        while (!leaveComplete_) {
            update();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    NetLink::disconnect();
    NetLink::stop();
    reset();
}

void GameNetLink::stop() { shutdown(); }
void GameNetLink::disconnect() {
    NetLink::disconnect();
    if (!is_server()) reset();
}
