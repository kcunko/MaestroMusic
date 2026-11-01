#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

struct MathTask {
    std::string formula;
    std::string formula_variant;
    int level = 0;
    int n1 = 0;
    int n2 = 0;
    int n1len = 0;
    int n2len = 0;
    int f1 = 0;
    int f2 = 0;
    int helper_factor_index = 0;
};

inline std::mt19937& math_task_random_engine()
{
    static std::mt19937 engine(std::random_device{}());
    return engine;
}

inline int math_task_base_for_index(int index)
{
    static constexpr int bases[] = {100, 50, 150, 200, 250, 300, 350, 400, 450, 500};
    return bases[std::clamp(index, 0, 9)];
}

inline std::string math_task_factor_for_index(int index)
{
    static const char* factors[] = {
        "100", "100/2", "300/2", "200", "500/2",
        "300", "700/2", "400", "900/2", "500"
    };
    return factors[std::clamp(index, 0, 9)];
}

inline int division_default_dividend_digits(const std::string& formula, int level)
{
    return std::clamp((formula == "D04" ? 4 : 2) + std::clamp(level, 0, 3), 2, 6);
}

inline bool generate_random_math_task(int level, const std::string& formula_variant, MathTask& task,
    int dividendDigits = 0)
{
    if (formula_variant.size() < 5 || (formula_variant[0] != 'M' && formula_variant[0] != 'D')) return false;

    auto& engine = math_task_random_engine();
    std::uniform_int_distribution<int> plusminus(0, 1);
    std::uniform_int_distribution<int> nonZeroDigit(1, 9);
    task = {};
    task.level = std::clamp(level, 0, 3);
    task.formula_variant = formula_variant;
    task.formula = formula_variant.substr(0, 3);

    if (task.formula == "D01" || task.formula == "D02" || task.formula == "D03" || task.formula == "D04") {
        const bool largeFraction = task.formula == "D03";
        const bool quotient = task.formula == "D04";
        const bool variants = task.formula == "D01" || largeFraction;
        const std::string base = task.formula + "0203";
        int digit = 1;
        if (variants) {
            if (formula_variant.size() != 9 || formula_variant.substr(0, 8) != base + "0" ||
                formula_variant[8] < '1' || formula_variant[8] > '9') return false;
            digit = formula_variant[8] - '0';
        } else if (formula_variant != base && !(quotient &&
            (formula_variant == "D040002" || formula_variant == "D040003" || formula_variant == "D040004"))) return false;
        const int digits = dividendDigits == 0 ? division_default_dividend_digits(task.formula, task.level)
            : std::clamp(dividendDigits, 2, 6);
        const int numeratorMin = static_cast<int>(std::pow(10, digits - 1));
        const int numeratorMax = numeratorMin * 10 - 1;
        const int divisorDigits = quotient && formula_variant != base ? formula_variant.back() - '0' : 3;
        const int denominatorMin = quotient ? static_cast<int>(std::pow(10, divisorDigits - 1)) : largeFraction ? 1000 : 100;
        const int denominatorMax = quotient ? denominatorMin * 10 - 1
            : largeFraction ? (task.level == 0 ? 1999 : task.level == 1 ? 5000 : 9999)
            : (task.level == 0 ? 199 : task.level == 1 ? 500 : 999);
        task.n1 = std::uniform_int_distribution<int>(numeratorMin, numeratorMax)(engine);
        if (quotient) task.n2 = std::uniform_int_distribution<int>(denominatorMin, denominatorMax)(engine);
        else {
            const int modulus = largeFraction ? 100 : 10;
            const int suffix = largeFraction ? 90 + digit : digit;
            const int first = denominatorMin + (suffix - denominatorMin % modulus + modulus) % modulus;
            task.n2 = first + modulus * std::uniform_int_distribution<int>(0, (denominatorMax - first) / modulus)(engine);
        }
        task.n1len = static_cast<int>(std::to_string(task.n1).size());
        task.n2len = static_cast<int>(std::to_string(task.n2).size());
    } else if (formula_variant == "M0102") {
        task.n1 = nonZeroDigit(engine);
        task.n2 = 10 - task.n1;
        const int prefix = nonZeroDigit(engine);
        task.n1 += 10 * prefix;
        task.n2 += 10 * prefix;
    } else if (formula_variant == "M0103") {
        const int maximum = task.level == 0 ? 14 : task.level == 1 ? 50 : 99;
        std::uniform_int_distribution<int> prefix(10, maximum);
        task.n1 = nonZeroDigit(engine);
        task.n2 = 10 - task.n1;
        const int value = prefix(engine);
        task.n1 += 10 * value;
        task.n2 += 10 * value;
    } else if (formula_variant.compare(0, 5, "M0202") == 0) {
        if (formula_variant.size() >= 7) {
            try {
                task.helper_factor_index = std::clamp(std::stoi(formula_variant.substr(5, 2)), 0, 9);
            } catch (...) {
                task.helper_factor_index = 0;
            }
        } else {
            std::uniform_int_distribution<int> factorIndex(0, 9);
            task.helper_factor_index = factorIndex(engine);
        }
        const int maximum = task.level == 0 ? 9 : task.level == 1 ? 15 : 25;
        std::uniform_int_distribution<int> offset(1, maximum);
        task.f1 = offset(engine) * (plusminus(engine) ? -1 : 1);
        task.f2 = offset(engine) * (plusminus(engine) ? -1 : 1);
        const int base = math_task_base_for_index(task.helper_factor_index);
        task.n1 = base - task.f1;
        task.n2 = base - task.f2;
    } else if (formula_variant.compare(0, 3, "M03") == 0) {
        const std::string dimensions = formula_variant.substr(3, 2);
        if (dimensions.size() != 2 || dimensions[0] < '1' || dimensions[0] > '9' ||
            dimensions[1] < '1' || dimensions[1] > '9') return false;
        task.n1len = dimensions[0] - '0';
        task.n2len = dimensions[1] - '0';
        int maximum1 = static_cast<int>(std::pow(10, task.n1len));
        int maximum2 = static_cast<int>(std::pow(10, task.n2len));
        if (task.level == 0) {
            maximum1 /= 4;
            maximum2 /= 4;
        } else if (task.level == 1) {
            maximum1 /= 2;
            maximum2 /= 2;
        }
        std::uniform_int_distribution<int> first(
            static_cast<int>(std::pow(10, task.n1len - 1)), maximum1);
        std::uniform_int_distribution<int> second(
            static_cast<int>(std::pow(10, task.n2len - 1)), maximum2);
        task.n1 = first(engine);
        task.n2 = second(engine);
    } else {
        return false;
    }
    return true;
}

inline std::vector<MathTask> generate_game_tasks(
    const std::map<std::string, int>& options,
    int level)
{
    std::vector<MathTask> tasks;
    for (const auto& option : options) {
        if (option.first.size() < 2 || option.first.front() != '#' || option.second <= 0) continue;
        const std::string formulaVariant = option.first.substr(1);
        for (int index = 0; index < option.second; ++index) {
            MathTask task;
            if (generate_random_math_task(level, formulaVariant, task)) tasks.push_back(task);
        }
    }
    return tasks;
}

// Keep the selected variants (including random-base M0202), counts and levels,
// while generating fresh operands independently of mutable local options.
inline std::vector<MathTask> regenerate_game_tasks(const std::vector<MathTask>& previous)
{
    std::vector<MathTask> tasks;
    tasks.reserve(previous.size());
    for (const auto& old : previous) {
        MathTask task;
        if (!generate_random_math_task(old.level, old.formula_variant, task)) return {};
        tasks.push_back(std::move(task));
    }
    return tasks;
}

inline int game_answer_score(bool correct, double seconds)
{
    return correct ? static_cast<int>(std::lround(1000.0 / (1.0 + seconds))) : 0;
}

struct GameStats {
    int correct = 0;
    int total = 0;
    int score = 0;
    double totalSeconds = 0.0;

    void add(bool isCorrect, double seconds) {
        ++total;
        if (isCorrect) ++correct;
        score += game_answer_score(isCorrect, seconds);
        totalSeconds += seconds;
    }
    void merge(const GameStats& other) {
        correct += other.correct;
        total += other.total;
        score += other.score;
        totalSeconds += other.totalSeconds;
    }
};

enum class GamePlayerStatus { Active, Finished, Left, Disconnected, Stopped };
enum class GamePhase { Lobby, Playing, Stopping, Finished };

struct GamePlayerStats {
    std::string id;
    std::string name;
    std::string team;
    GamePlayerStatus status = GamePlayerStatus::Active;
    GameStats stats;
    std::map<std::string, GameStats> variants;
};

struct GameConfigurationIdentity {
    std::string id = "_default_";
    std::string name = "_default_";
};

struct GameHighScore {
    std::string id;
    std::string session;
    std::string participant;
    std::string name;
    std::vector<std::string> members;
    GameStats stats;
};

struct GameSnapshot {
    std::string session;
    std::string host;
    bool teams = false;
    std::uint64_t revision = 0;
    GamePhase phase = GamePhase::Lobby;
    bool connectionLost = false;
    std::vector<MathTask> tasks;
    std::map<std::string, GamePlayerStats> players;
    GameConfigurationIdentity configuration;
    // Includes all current results, even those outside the persistent top twenty.
    std::vector<GameHighScore> highScores;
};

inline std::vector<GamePlayerStats> game_standings(const GameSnapshot& snapshot)
{
    std::map<std::string, GamePlayerStats> entries;
    for (const auto& item : snapshot.players) {
        const auto& player = item.second;
        const auto key = snapshot.teams ? player.team : player.id;
        if (!snapshot.teams) {
            entries[key] = player;
        } else {
            auto& team = entries[key];
            team.id = team.name = team.team = key;
            team.stats.merge(player.stats);
            for (const auto& variant : player.variants) team.variants[variant.first].merge(variant.second);
        }
    }
    std::vector<GamePlayerStats> result;
    for (const auto& entry : entries) result.push_back(entry.second);
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
        if (a.stats.score != b.stats.score) return a.stats.score > b.stats.score;
        if (a.stats.totalSeconds != b.stats.totalSeconds) return a.stats.totalSeconds < b.stats.totalSeconds;
        return a.id < b.id;
    });
    return result;
}


