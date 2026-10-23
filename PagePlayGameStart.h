#pragma once
#pragma once

#include <algorithm>
#include <chrono>
#include <charconv>
#include <cctype>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "GameNetLink.h"
#include "GameConfig.h"
#include "GameReport.h"
#include "RLEffect.h"
#include "RLGridItem.h"
#include "RLPage.h"
#include "RLXMLControl.h"
#include "Settings.h"
#include "commands.h"
#include "project_info.h"

class PagePlayGameStart : public RLPage {
public:
    using GameCommandHandler = std::function<void(CmdID)>;

    PagePlayGameStart(
        r::Rectangle position,
        GameCommandHandler handleGameCommand,
        std::function<void()> onHome
    )
        : RLPage("PlayGameStart", position),
          handleGameCommand(std::move(handleGameCommand)),
          onHome(std::move(onHome))
    {
        if (!this->handleGameCommand || !this->onHome) {
            throw std::invalid_argument("Game command and home callbacks must be provided.");
        }


        const std::string titleBannerShort = strprintf(
            R"(<div align="center" bgcolor="skyblue"><img name="%s" height="9sc"/><text margin-bottom="1sc" font="comicbd.ttf" height="9sc" bgcolor="black" padding-left="15px">%s</text></div>)",
            "MaestroMathNarrow.png",
            APP_NAME
        );
        titleBannerShortPtr = std::make_shared<RLXMLControl>(titleBannerShort);

        const std::string titleBanner = strprintf(
            R"(<div align="center" bgcolor="skyblue"><img name="%s" height="30sc"/><br/><text margin-bottom="1sc" font="comicbd.ttf" height="10sc" bgcolor="black" padding-left="15px">%s</text></div>)",
            "MaestroMath.png",
            APP_NAME
        );
        titleBannerPtr = std::make_shared<RLXMLControl>(titleBanner);
        addControl(titleBannerPtr, RLPlacement::PL_TOP);

        addReplaceTitleBar();

        primaryControlPtr = createSelectionControl();
        addControl(primaryControlPtr, PrimaryPlacement);

        const std::string statusBar = strprintf(R"(<div align="right" padding="5px" bgcolor="190,190,190"><text margin-bottom="1sc" font="comicbd.ttf" height="1.5sc" bgcolor="black" padding-left="0.5px">%s</text></div>)", APP_VERSION);
        statusBarPtr = std::make_shared<RLXMLControl>(statusBar);
        addControl(statusBarPtr, RLPlacement::PL_BOTTOM);

        recalcPositions();
        startEntranceEffects();
    }

    ~PagePlayGameStart()
    {
        if (lobbyMode != LobbyMode::Selection && !gameHandedOff) {
            netlink.disconnect();
            netlink.stop();
        }
    }

    void setPosition(r::Rectangle pos) override
    {
        RLPage::setPosition(pos);
        if (lobbyMode == LobbyMode::Selection) {
            replacePrimaryControl(createSelectionControl(), false);
        }
    }

    CMDPtr processCommands() override
    {
        if (highScoresMessageBoxPtr) {
            processHighScoresMessageBox();
            return nullptr;
        }
        if (gameConfigMessageBoxPtr) {
            processGameConfigMessageBox();
            return nullptr;
        }
        if (teamCountMessageBoxPtr) {
            processTeamCountMessageBox();
            return nullptr;
        }
        if (playParamsDialogPtr) {
            processNicknameMessageBox();
            return nullptr;
        }

        if (!primaryControlPtr) {
            return nullptr;
        }

        const CMDPtr command = primaryControlPtr->processCommands();
        if (!command) {
            refreshLobbyIfDue();
            return nullptr;
        }

        if (lobbyMode == LobbyMode::Selection) {
            if (command->id == CMD_HOME) {
                onHome();
            } else if (command->id == CMD_START_SOLO) {
                showPlayParamsDialog(static_cast<CmdID>(command->id));
            } else if (command->id == CMD_START_SERVER ||
                command->id == CMD_START_CLIENT) {
                showPlayParamsDialog(static_cast<CmdID>(command->id));
            }
            return nullptr;
        }

        if (command->id == CMD_HIGH_SCORES) {
            showHighScoresMessageBox();
        } else if (command->id == CMD_CANCEL_GAME_START) {
            cancelLobby();
        } else if (lobbyMode == LobbyMode::Server && !gameHandedOff &&
                   (command->id == CMD_START_MULTIPLAYER || command->id == CMD_START_MULTIPLAYER_TEAMS)) {
            if (netlink.start_game()) {
                handOffGame();
            } else {
                showNetlinkError();
            }
        } else if (lobbyMode == LobbyMode::ClientSearching &&
                   command->id >= ConnectGameCommandBase &&
                   command->id < ConnectGameCommandBase + static_cast<int>(discoveredGames.size())) {
            const auto game = discoveredGames[command->id - ConnectGameCommandBase];
            connectToGame(game);
        } else if (lobbyMode == LobbyMode::ClientChoosing &&
                   command->id >= ConnectionOptionCommandBase &&
                   command->id < ConnectionOptionCommandBase + static_cast<int>(connectionOptions.size())) {
            if (netlink.select_connection_option(connectionOptions[command->id - ConnectionOptionCommandBase])) {
                netlink.request_high_scores();
                lobbyMode = LobbyMode::ClientWaiting;
                nextLobbyRefresh = std::chrono::steady_clock::now();
                refreshLobbyIfDue();
            } else {
                showNetlinkError();
            }
        }

        return nullptr;
    }

private:

    // RLPage routes overlay events from the last control first. Capture them here
    // so the parameters dialog remains visible but cannot receive modal input.
    class GameConfigMessageBox : public RLXMLMessageBox {
    public:
        using RLXMLMessageBox::RLXMLMessageBox;
        bool processOverlayGesture(gestureDataPtr gesture, r::Vector2 offset) override {
            if (!RLXMLMessageBox::processOverlayGesture(gesture, offset))
                RLXMLMessageBox::processContentGesture(gesture, offset);
            return true;
        }
        bool processOverlayInput(const RLInputData& input) override {
            if (input.cancel) {
                const auto button = getXMLControl()->getDrawItemByCommand(CMD_CANCEL_GAME_START);
                cmdmanager.add(button->paramsPtr->cmdPtr);
            } else {
                RLXMLMessageBox::processInput(input);
            }
            return true;
        }
        bool processOverlayMouseWheel(float delta, r::Vector2 mouse, r::Vector2 offset) override {
            getXMLControl()->processMouseWheel(delta, mouse, getContentScreenOffset(offset));
            return true;
        }
    };

    enum class LobbyMode {
        Selection,
        Server,
        ClientSearching,
        ClientChoosing,
        ClientWaiting
    };

    struct DiscoveredGame {
        std::string userName;
        std::string uri;
    };

    static constexpr int PrimaryPlacement = RLPlacement::PL_HMIDDLE | RLPlacement::PL_VMIDDLE;
    static constexpr int ConnectGameCommandBase = 1000;
    static constexpr int ConnectionOptionCommandBase = 2000;
    static constexpr std::chrono::seconds LobbyRefreshInterval{1};

    static std::string trim(std::string value)
    {
        const auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char character) {
            return std::isspace(character) != 0;
        });
        const auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char character) {
            return std::isspace(character) != 0;
        }).base();

        if (first >= last) {
            return {};
        }
        return {first, last};
    }

    static std::string escapeXml(const std::string& value)
    {
        std::string escaped;
        escaped.reserve(value.size());
        for (const char character : value) {
            switch (character) {
                case '&':
                    escaped += "&amp;";
                    break;
                case '<':
                    escaped += "&lt;";
                    break;
                case '>':
                    escaped += "&gt;";
                    break;
                case '"':
                    escaped += "&quot;";
                    break;
                case '\'':
                    escaped += "&apos;";
                    break;
                default:
                    escaped += character;
                    break;
            }
        }
        return escaped;
    }

    static int validatedTeamCount(const std::string& value)
    {
        const std::string count = trim(value);
        if (count.empty() || !std::all_of(count.begin(), count.end(), [](unsigned char c) {
            return c >= '0' && c <= '9';
        })) return 0;
        int result = 0;
        for (const char digit : count) {
            result = result * 10 + digit - '0';
            if (result > 20) return 0;
        }
        return result >= 1 ? result : 0;
    }

    std::string usersXml(const std::vector<std::string>& users) const
    {
        std::string xml = game_table_header_xml({"Team", "Players"});
        const auto nickname = [](const std::string& user) {
            return user.substr(0, user.rfind('_'));
        };
        if (connectionOptions.empty()) {
            for (const auto& user : users)
                xml += "<tr>" + game_cell_xml("\xE2\x80\x94") + game_cell_xml(nickname(user)) + "</tr>";
        } else {
            for (const auto& option : connectionOptions) {
                std::string names;
                const std::string prefix = option + "/";
                for (const auto& user : users) {
                    if (user.compare(0, prefix.size(), prefix) == 0) {
                        if (!names.empty()) names += ", ";
                        names += nickname(user.substr(prefix.size()));
                    }
                }
                xml += "<tr>" + game_cell_xml(option) + game_cell_xml(names) + "</tr>";
            }
        }
        return xml + "</table><br/>";
    }

    RLGridItemPtr createSelectionControl() const
    {
        int gx = 4; int gy = 1;
        if (rl_global_params.window_size.y > rl_global_params.window_size.x)
        {
            gx = 2;
            gy = 2;
        }
        auto selectionGrid = std::make_shared<RLGridItem>( gx, gy);
        selectionGrid->setCellBordersVisible(false);
        selectionGrid->setBackgroundColor({239, 239, 255, 255});
        selectionGrid->addIconTextButton(
            0,
            "SoloGame.png",
            S("Solo"),
            std::make_shared<CMD>(CMD_START_SOLO, S("Solo"), "SoloGame.png")
        );
        selectionGrid->addIconTextButton(
            1,
            "PlayServer.png",
            S("PlayServer"),
            std::make_shared<CMD>(CMD_START_SERVER, S("PlayServer"), "PlayServer.png")
        );
        selectionGrid->addIconTextButton(
            2,
            "PlayClient.png",
            S("PlayClient"),
            std::make_shared<CMD>(CMD_START_CLIENT, S("PlayClient"), "PlayClient.png")
        );
        selectionGrid->addIconTextButton(
            3,
            "home.png",
            S("Cancel"),
            std::make_shared<CMD>(CMD_HOME, S("Cancel"), "home.png")
        );
        return selectionGrid;
    }

    RLXMLControlPtr createServerLobbyControl() const
    {
        std::string xml = strprintf(
            R"(<div align="center" vscrollbar="true" padding="20px" bgcolor="239,239,255"><text font="comicbd.ttf" height="3sc">%s</text><br height="2sc"/>)",
            escapeXml(S("WaitingForPlayers")).c_str()
        );

        const std::vector<std::string> users = netlink.get_users();
        xml += usersXml(users);
        xml += highScoresButtonXml();

        if (users.size() > 1) {
            xml += strprintf(
                R"(<button padding="1.5sc" margin-top="3sc" margin-right="2sc" icon="PlayServer.png" cmd="%i" height="10sc">%s</button>)",
                connectionOptions.empty() ? CMD_START_MULTIPLAYER : CMD_START_MULTIPLAYER_TEAMS,
                escapeXml(S("Start")).c_str()
            );
        }

        xml += strprintf(
            R"(<button padding="2sc" margin-top="3sc" font="comicbd.ttf" cmd="%i" height="8sc">%s</button></div>)",
            CMD_CANCEL_GAME_START,
            escapeXml(S("Cancel")).c_str()
        );
        return std::make_shared<RLXMLControl>(xml);
    }

    RLXMLControlPtr createClientLobbyControl() const
    {
        std::string xml = strprintf(
            R"(<div align="center" vscrollbar="true" padding="20px" bgcolor="239,239,255"><text font="comicbd.ttf" height="4sc">%s</text><br height="2sc"/>)",
            escapeXml(S("SearchingForGame")).c_str()
        );

        for (std::size_t index = 0; index < discoveredGames.size(); ++index) {
            xml += strprintf(
                R"(<text padding="2sc" margin-right="2sc" margin-top="1sc" icon="planck.png" align="center" height="4sc" bgcolor="255,255,255">%s</text><button padding="0.5sc" align="center" icon="PlayClient.png" cmd="%i" height="8sc">%s</button><br height="2sc"/>)",
                escapeXml(discoveredGames[index].userName).c_str(),
                ConnectGameCommandBase + static_cast<int>(index),
                escapeXml(S("Start")).c_str()
            );
        }

        xml += strprintf(
            R"(<button padding="2sc" margin-top="3sc" font="comicbd.ttf" cmd="%i" height="8sc">%s</button></div>)",
            CMD_CANCEL_GAME_START,
            escapeXml(S("Cancel")).c_str()
        );
        return std::make_shared<RLXMLControl>(xml);
    }

    RLXMLControlPtr createConnectedLobbyControl(const std::vector<std::string>& users = {}) const
    {
        std::string xml = R"(<div align="center" padding="20px" bgcolor="239,239,255">)";
        if (lobbyMode == LobbyMode::ClientChoosing) {
            xml += strprintf(R"(<text font="comicbd.ttf" height="4sc">%s %s</text><br height="2sc"/><text font="comicbd.ttf" height="4sc">%s</text><br height="2sc"/>)",
                             escapeXml(S("ConnectingTo")).c_str(), escapeXml(connectedGameName).c_str(),
                             escapeXml(S("ChooseTeam")).c_str());
            for (std::size_t i = 0; i < connectionOptions.size(); ++i) {
                xml += strprintf(R"(<button bgimage="planck.png" font="comicbd.ttf" height="8sc" padding="2sc" margin="1sc" cmd="%i">%s</button>)",
                                 ConnectionOptionCommandBase + static_cast<int>(i), escapeXml(connectionOptions[i]).c_str());
            }
        } else {
            xml += strprintf(R"(<text font="comicbd.ttf" height="4sc">%s</text><br height="2sc"/>)",
                             escapeXml(S("WaitingForGameStart")).c_str());
            xml += usersXml(users);
        }
        if (lobbyMode != LobbyMode::ClientChoosing) xml += highScoresButtonXml();
        xml += strprintf(R"(<br/><button icon="x.png"  padding="2sc" margin-top="3sc" font="comicbd.ttf" cmd="%i" height="10sc">%s</button></div>)",
                         CMD_CANCEL_GAME_START, escapeXml(S("Cancel")).c_str());
        return std::make_shared<RLXMLControl>(xml);
    }

    struct PlayFormulaVariant {
        std::string id;
        std::string label;
    };

    struct PlayVariantRow {
        int id;
        std::string variant;
        std::string count;
    };

    struct PlayFormulaGroup {
        std::string id;
        std::string label;
        std::vector<PlayFormulaVariant> variants;
        bool checked = true;
        std::vector<PlayVariantRow> rows;
    };

    static constexpr int PlayAddCommandBase = 3000;
    static constexpr int PlayRemoveCommandBase = 4000;

    static bool isPlayRowCommand(int command)
    {
        return command >= PlayAddCommandBase;
    }

    static bool isGameConfigCommand(int command)
    {
        return command == CMD_ADD_GAME_CONFIG || command == CMD_SAVE_GAME_CONFIG ||
            command == CMD_DELETE_GAME_CONFIG;
    }

    GameConfigParams currentConfigParams() const
    {
        GameConfigParams params;
        params.level = playLevel;
        for (const auto& group : playFormulaGroups) {
            GameConfigGroup saved{group.id, group.checked, {}};
            for (const auto& row : group.rows)
                saved.rows.push_back({row.variant, playTaskCount(row.count)});
            params.groups.push_back(std::move(saved));
        }
        return params;
    }

    GameConfigurationIdentity activeGameConfiguration() const
    {
        if (const auto* config = gameConfigs.find(selectedGameConfig))
            if (config->params == currentConfigParams()) return {config->id, config->name};
        return {};
    }

    void clearDefaultHighScores()
    {
        GameHighScoresStore(netlink).clear("_default_");
    }

    static std::string highScoresButtonXml()
    {
        return strprintf(R"(<button icon="list.png" font="comicbd.ttf" cmd="%i" height="4sc" padding="1sc" margin="1sc">%s</button>)",
                         CMD_HIGH_SCORES, escapeXml(S("HighScores")).c_str());
    }

    std::string highScoresMessageXml()
    {
        GameHighScoresView view;
        if (lobbyMode == LobbyMode::ClientChoosing || lobbyMode == LobbyMode::ClientWaiting ||
            lobbyMode == LobbyMode::Server) view = netlink.high_scores();
        else {
            const auto configuration = activeGameConfiguration();
            GameHighScoresStore store(netlink);
            view = {true, configuration, store.load(configuration.id, false), store.load(configuration.id, true)};
        }
        std::string xml = R"(<div align="center" vscrollbar="true" padding="1sc" bgcolor="239,239,255">)";
        xml += strprintf(R"(<text font="comicbd.ttf" height="4sc">%s</text><br/>)", escapeXml(S("HighScores")).c_str());
        if (view.ready) xml += game_configuration_xml(view.configuration);
        xml += strprintf(R"(<button font="comicbd.ttf" cmd="%i" height="3sc" padding="1sc" bgcolor="%s">%s</button><button font="comicbd.ttf" cmd="%i" height="3sc" padding="1sc" bgcolor="%s">%s</button><br/>)",
            CMD_HIGH_SCORES_PLAYERS, highScoresTeams ? "white" : "223,223,223", escapeXml(S("Players")).c_str(),
            CMD_HIGH_SCORES_TEAMS, highScoresTeams ? "223,223,223" : "white", escapeXml(S("Teams")).c_str());
        if (view.ready) xml += game_high_scores_xml(highScoresTeams ? view.teams : view.players, highScoresTeams);
        else xml += strprintf(R"(<text height="3sc">%s</text><br/>)", escapeXml(S("LoadingHighScores")).c_str());
        xml += strprintf(R"(<button icon="x.png" font="comicbd.ttf" cmd="%i" height="4sc" padding="1sc" margin="1sc">%s</button></div>)",
                         CMD_CANCEL_GAME_START, escapeXml(S("OK")).c_str());
        return xml;
    }

    void showHighScoresMessageBox()
    {
        cancelScrollGesture();
        highScoresTeams = !connectionOptions.empty() && lobbyMode != LobbyMode::Selection;
        netlink.request_high_scores();
        highScoresXml = highScoresMessageXml();
        highScoresMessageBoxPtr = std::make_shared<GameConfigMessageBox>(highScoresXml,
            position.width * 0.05f, position.height * 0.05f, position.width * 0.9f);
        highScoresMessageBoxPtr->setCommandClosePredicate([](const CMDPtr& command) {
            return command->id == CMD_CANCEL_GAME_START;
        });
        addControl(highScoresMessageBoxPtr, PL_TOP | PL_OVERLAPPED);
        recalcPositions();
    }

    void processHighScoresMessageBox()
    {
        // A game may start while a connected client is viewing the table.
        if (lobbyMode == LobbyMode::ClientWaiting && netlink.is_game_started()) {
            removePageControl(highScoresMessageBoxPtr, PL_TOP | PL_OVERLAPPED);
            highScoresMessageBoxPtr.reset();
            handOffGame();
            return;
        }
        if (lobbyMode == LobbyMode::ClientWaiting && !netlink.is_connected()) {
            removePageControl(highScoresMessageBoxPtr, PL_TOP | PL_OVERLAPPED);
            highScoresMessageBoxPtr.reset();
            showNetlinkError();
            cancelLobby();
            return;
        }
        const auto command = highScoresMessageBoxPtr->processCommands();
        if (command && command->id == CMD_CANCEL_GAME_START) {
            removePageControl(highScoresMessageBoxPtr, PL_TOP | PL_OVERLAPPED);
            highScoresMessageBoxPtr.reset();
            recalcPositions();
            return;
        }
        if (command && command->id == CMD_HIGH_SCORES_PLAYERS) highScoresTeams = false;
        if (command && command->id == CMD_HIGH_SCORES_TEAMS) highScoresTeams = true;
        const auto xml = highScoresMessageXml();
        if (xml != highScoresXml) {
            highScoresXml = xml;
            highScoresMessageBoxPtr->setXML(xml);
            recalcPositions();
        }
    }

    void applyConfigParams(const GameConfigParams& params)
    {
        playLevel = params.level;
        for (auto& group : playFormulaGroups) {
            const auto saved = std::find_if(params.groups.begin(), params.groups.end(),
                [&](const auto& item) { return item.id == group.id; });
            group.checked = saved != params.groups.end() && saved->enabled;
            group.rows.clear();
            if (saved != params.groups.end()) for (const auto& row : saved->rows) {
                const bool known = (group.rows.empty() && row.variant == "AllVariants") ||
                    std::any_of(group.variants.begin(), group.variants.end(),
                        [&](const auto& variant) { return variant.id == row.variant; });
                if (known) group.rows.push_back({nextPlayRowId++, row.variant, std::to_string(row.count)});
            }
            if (group.rows.empty()) group.rows.push_back({nextPlayRowId++, "AllVariants", "1"});
            normalizePlayRows(group);
        }
    }

    void selectGameConfig(const std::string& id)
    {
        selectedGameConfig = gameConfigs.find(id) ? id : std::string{};
        netlink.set_local_option(playProfilePrefix + "config_id", selectedGameConfig);
    }

    std::string gameConfigButtonsXml() const
    {
        const auto params = currentConfigParams();
        const bool alreadySaved = std::any_of(gameConfigs.configs.begin(), gameConfigs.configs.end(),
            [&](const auto& config) { return config.params == params; });
        std::string xml;
        if (!alreadySaved) xml += strprintf(
            R"(<button name="configAdd" font="comicbd.ttf"  cmd="%i" height="3sc" padding="0.5sc" margin-left="0.5sc">+</button>)",
            CMD_ADD_GAME_CONFIG);
        if (const auto* config = gameConfigs.find(selectedGameConfig)) {
            const bool dirty = !(config->params == params);
            xml += strprintf(
                R"(<button name="configAction" font="comicbd.ttf"  icon="%s" cmd="%i" height="3sc" padding="0.5sc" margin-left="0.5sc"/>)",
                dirty ? "TickList.png" : "trash-bin.png", dirty ? CMD_SAVE_GAME_CONFIG : CMD_DELETE_GAME_CONFIG);
        }
        return xml;
    }

    void refreshPlayParamsDialog()
    {
        playParamsDialogPtr->setXML(playParamsXml());
        recalcPositions();
    }

    void showGameConfigMessageBox(bool deleting)
    {
        cancelScrollGesture();
        deletingGameConfig = deleting;
        std::string xml = strprintf(
            R"(<div align="center" padding="20px" bgcolor="239,239,255"><text margin-bottom="1.5sc" font="comicbd.ttf" height="4sc">%s</text><br height="3sc"/>)",
            escapeXml(S(deleting ? "AreYouSure" : "EnterGameConfigName")).c_str());
        if (!deleting) xml += R"(<input name="configName" value="" icon="planck.png" font="comicbd.ttf" height="4sc" width="90sc" padding="8px"/><br height="3sc"/>)";
        xml += strprintf(
            R"(<button default="true" font="comicbd.ttf" cmd="%i" height="4sc" padding="2sc" margin="2sc">%s</button><button font="comicbd.ttf" cmd="%i" height="4sc" padding="2sc" margin="2sc">%s</button></div>)",
            deleting ? CMD_CONFIRM_DELETE_GAME_CONFIG : CMD_CONFIRM_GAME_CONFIG,
            escapeXml(S("OK")).c_str(), CMD_CANCEL_GAME_START, escapeXml(S("Cancel")).c_str());
        gameConfigMessageBoxPtr = std::make_shared<GameConfigMessageBox>(xml,
            position.width * 0.1f, position.height * 0.2f, position.width * 0.8f);
        addControl(gameConfigMessageBoxPtr, RLPlacement::PL_TOP | RLPlacement::PL_OVERLAPPED);
        gameConfigMessageBoxPtr->setCommandValidator([this](const CMDPtr& command, const RLXMLMessageBox& box) {
            const auto name = trim(box.getInputValue("configName"));
            return command->id != CMD_CONFIRM_GAME_CONFIG || (!name.empty() && !gameConfigs.hasName(name));
        });
        if (!deleting) gameConfigMessageBoxPtr->getXMLControl()->setButtonEnabled(CMD_CONFIRM_GAME_CONFIG, false);
    }

    void processGameConfigMessageBox()
    {
        const auto name = trim(gameConfigMessageBoxPtr->getInputValue("configName"));
        if (!deletingGameConfig) gameConfigMessageBoxPtr->getXMLControl()->setButtonEnabled(
            CMD_CONFIRM_GAME_CONFIG, !name.empty() && !gameConfigs.hasName(name));
        const auto command = gameConfigMessageBoxPtr->processCommands();
        if (!command) return;
        removePageControl(gameConfigMessageBoxPtr, RLPlacement::PL_TOP | RLPlacement::PL_OVERLAPPED);
        gameConfigMessageBoxPtr.reset();
        if (command->id == CMD_CONFIRM_GAME_CONFIG) {
            clearDefaultHighScores();
            selectGameConfig(gameConfigs.add(name, currentConfigParams()));
            gameConfigs.save(netlink);
        } else if (command->id == CMD_CONFIRM_DELETE_GAME_CONFIG) {
            const auto removed = selectedGameConfig;
            GameHighScoresStore(netlink).clear(removed);
            clearDefaultHighScores();
            gameConfigs.configs.erase(std::remove_if(gameConfigs.configs.begin(), gameConfigs.configs.end(),
                [&](const auto& config) { return config.id == removed; }), gameConfigs.configs.end());
            for (const auto* prefix : {"play.solo.", "play.multiplayer."}) {
                const auto key = std::string(prefix) + "config_id";
                if (netlink.get_local_string_option(key) == removed) netlink.set_local_option(key, std::string{});
            }
            selectedGameConfig.clear();
            gameConfigs.save(netlink);
        }
        refreshPlayParamsDialog();
    }

    static int playTaskCount(const std::string& text)
    {
        const auto value = trim(text);
        int count = 0;
        const auto result = std::from_chars(value.data(), value.data() + value.size(), count);
        return result.ec == std::errc() && result.ptr == value.data() + value.size() && count > 0 ? count : 0;
    }

    static std::string playFieldName(const PlayFormulaGroup& group, const PlayVariantRow& row,
                                     const std::string& suffix)
    {
        return group.id + suffix + (row.id == group.rows.front().id ? "" : std::to_string(row.id));
    }

    static void normalizePlayRows(PlayFormulaGroup& group)
    {
        if (group.rows.front().variant == "AllVariants") {
            group.rows.resize(1);
            return;
        }
        std::set<std::string> used;
        auto row = group.rows.begin();
        while (row != group.rows.end()) {
            const bool known = std::any_of(group.variants.begin(), group.variants.end(),
                [&](const auto& variant) { return variant.id == row->variant; });
            if (!known || !used.insert(row->variant).second) row = group.rows.erase(row);
            else ++row;
        }
    }

    void loadPlayParams(CmdID command)
    {
        playParamsCommand = command;
        playNickname = syssettings.getStr("user_name");
        playLevel = 0;
        nextPlayRowId = 0;
        playProfilePrefix = command == CMD_START_SOLO ? "play.solo." : "play.multiplayer.";
        playFormulaGroups = command == CMD_START_CLIENT ? std::vector<PlayFormulaGroup>{} : collectPlayFormulaGroups();
        const bool saved = netlink.get_local_int_option(playProfilePrefix + "saved") != 0;
        if (saved) playLevel = std::clamp(netlink.get_local_int_option(playProfilePrefix + "level"), 0, 3);
        for (auto& group : playFormulaGroups) {
            const auto prefix = playProfilePrefix + group.id + ".";
            const int count = saved ? netlink.get_local_int_option(prefix + "rows") : 0;
            if (count > 0) {
                group.checked = netlink.get_local_int_option(prefix + "enabled") != 0;
                for (int i = 0; i < std::min(count, static_cast<int>(group.variants.size())); ++i) {
                    const auto key = prefix + std::to_string(i) + ".";
                    const auto selected = netlink.get_local_string_option(key + "variant");
                    const bool known = (i == 0 && selected == "AllVariants") ||
                        std::any_of(group.variants.begin(), group.variants.end(),
                            [&](const auto& variant) { return variant.id == selected; });
                    if (known) group.rows.push_back({nextPlayRowId++, selected,
                        std::to_string(std::max(0, netlink.get_local_int_option(key + "count")))});
                }
            }
            if (group.rows.empty()) group.rows.push_back({nextPlayRowId++, "AllVariants", "1"});
            normalizePlayRows(group);
        }
        gameConfigs.load(netlink);
        selectedGameConfig.clear();
        if (command != CMD_START_CLIENT) {
            const auto id = netlink.get_local_string_option(playProfilePrefix + "config_id");
            if (const auto* config = gameConfigs.find(id)) {
                selectedGameConfig = id;
                applyConfigParams(config->params);
            } else if (!id.empty()) {
                selectGameConfig({});
            }
        }
    }

    bool readPlayParams()
    {
        playNickname = playParamsDialogPtr->getInputValue("name");
        if (!playFormulaGroups.empty())
            playLevel = std::clamp(std::atoi(playParamsDialogPtr->getInputValue("level").c_str()), 0, 3);
        bool changed = false;
        for (auto& group : playFormulaGroups) {
            const bool checked = playParamsDialogPtr->getInputValue(group.id) == "true";
            changed |= checked != group.checked;
            group.checked = checked;
            for (auto& row : group.rows) {
                const auto selected = playParamsDialogPtr->getInputValue(playFieldName(group, row, "Variant"));
                changed |= selected != row.variant;
                row.variant = selected;
                row.count = playParamsDialogPtr->getInputValue(playFieldName(group, row, "Count"));
            }
            normalizePlayRows(group);
        }
        return changed;
    }

    void savePlayParams()
    {
        netlink.set_local_option(playProfilePrefix + "saved", 1);
        netlink.set_local_option(playProfilePrefix + "level", playLevel);
        netlink.set_local_option("level", playLevel);
        std::map<std::string, int> previousOptions;
        netlink.get_local_int_options(previousOptions);
        for (const auto& option : previousOptions)
            if (!option.first.empty() && option.first.front() == '#') netlink.set_local_option(option.first, 0);
        for (const auto& group : playFormulaGroups) {
            const auto prefix = playProfilePrefix + group.id + ".";
            const int oldRows = netlink.get_local_int_option(prefix + "rows");
            netlink.set_local_option(prefix + "enabled", group.checked ? 1 : 0);
            netlink.set_local_option(prefix + "rows", static_cast<int>(group.rows.size()));
            for (std::size_t i = 0; i < group.rows.size(); ++i) {
                const auto& row = group.rows[i];
                const int count = playTaskCount(row.count);
                const auto key = prefix + std::to_string(i) + ".";
                netlink.set_local_option(key + "variant", row.variant);
                netlink.set_local_option(key + "count", count);
                if (group.checked) for (const auto& variant : group.variants)
                    if (row.variant == "AllVariants" || row.variant == variant.id)
                        netlink.set_local_option("#" + variant.id, count);
            }
            // Keep stale rows inert; the persisted row count defines the profile.
            for (int i = static_cast<int>(group.rows.size()); i < std::min(oldRows, static_cast<int>(group.variants.size())); ++i) {
                const auto key = prefix + std::to_string(i) + ".";
                netlink.set_local_option(key + "variant", std::string{});
                netlink.set_local_option(key + "count", 0);
            }
        }
    }

    static std::vector<PlayFormulaGroup> collectPlayFormulaGroups()
    {
        std::vector<std::string> titles;
        stringmanager.getIdsContainingToken("Title", titles);
        std::map<std::string, PlayFormulaGroup> groups;
        for (const auto& token : titles) {
            const std::size_t suffix = token.rfind("Title");
            if (suffix == std::string::npos || suffix + 5 != token.size()) continue;
            const std::string variant = token.substr(0, suffix);
            if (variant.size() <= 3 || variant[0] != 'M') continue;

            std::string title = S(token);
            // Formula titles currently only have Croatian translations.
            if (title.empty()) title = SL(token, "HR");
            if (title.empty()) title = variant;
            const auto separator = title.find(" - ");
            auto& group = groups[variant.substr(0, 3)];
            group.id = variant.substr(0, 3);
            if (group.label.empty()) group.label = title.substr(0, separator);
            const std::string label = separator == std::string::npos ? title : title.substr(separator + 3);
            if (variant == "M0202") {
                for (int index = 0; index < 10; ++index) {
                    std::string baseLabel = label;
                    boost::replace_all(baseLabel, "{base}", std::to_string(math_task_base_for_index(index)));
                    group.variants.push_back({strprintf("M0202%02i", index), baseLabel});
                }
            } else {
                group.variants.push_back({variant, label});
            }
        }
        std::vector<PlayFormulaGroup> result;
        for (auto& entry : groups) result.push_back(std::move(entry.second));
        return result;
    }

    std::string playParamsXml() const {
        const auto command = playParamsCommand;
        std::string xml = R"(<div vscrollbar="true" align="center" padding="20px" bgcolor="239,239,255">)";

        if (command == CMD_START_SOLO) {
            xml += strprintf(
                R"(<text margin-bottom="1.5sc" font="comicbd.ttf" height="4sc">%s</text>)",
                escapeXml(S("Solo")).c_str()
            );
        } else {

            xml += strprintf(
                R"(<text margin-bottom="1.5sc" font="comicbd.ttf" height="4sc">%s</text>)",
                escapeXml(S("PlayServer")).c_str()
            );
        }

        xml += strprintf(
            R"(<br/><text margin-bottom="1.5sc" font="comicbd.ttf" height="2.5sc">%s:</text><br height="3sc"/><input name="name" value="%s" icon="planck.png" font="comicbd.ttf" height="4sc" width="90sc" padding="8px" margin-bottom="1sc"></input>)",
            escapeXml(S("EnterNickname")).c_str(),
            escapeXml(playNickname).c_str()
        );

        if ((command == CMD_START_SERVER) || (command == CMD_START_SOLO)) {
            xml += strprintf(
                R"(<br/><select name="gameConfig" value="%s" bgcolor="239,255,239" width="60%%" height="2.5sc" margin-top="1sc" margin-bottom="0.5sc" padding="0.5sc"><option value="">%s</option>)",
                escapeXml(selectedGameConfig).c_str(), escapeXml(S("ChooseGameConfig")).c_str());
            for (const auto& config : gameConfigs.configs)
                xml += strprintf(R"(<option value="%s">%s</option>)",
                    escapeXml(config.id).c_str(), escapeXml(config.name).c_str());
            xml += "</select>" + gameConfigButtonsXml() + highScoresButtonXml();

            xml += strprintf(R"(<br/><text font="comicbd.ttf" height="1.5sc" textcolor="120,120,120">(%s)</text>)", escapeXml(S("ScoreTableMsg")).c_str());

            std::vector<std::string> levelNames;
            boost::split(levelNames, S("Level"), boost::is_any_of("|"));
            xml += strprintf(R"(<br/><select name="level" value="%i" height="2.5sc" margin-top="1sc" margin-bottom="2sc" padding="0.5sc">)", playLevel);
            int pos = 0;
            for (auto & name : levelNames) {
                xml += strprintf(R"(<option value="%i">%s</option>)", pos, escapeXml(name).c_str());
                pos ++;
            }
            xml += "</select><br/>";

            xml += R"(<table width="100%" align="left"><tr bgcolor="white" align="left">)";
            for (const auto& heading : {"Formula", "Variant", "TaskCount"}) {
                xml += strprintf(R"(<td align="left" padding="0.5sc"><text height="2.5sc">%s</text></td>)",
                                 escapeXml(S(heading)).c_str());
            }
            xml += "</tr>";
            for (std::size_t groupIndex = 0; groupIndex < playFormulaGroups.size(); ++groupIndex) {
                const auto& group = playFormulaGroups[groupIndex];
                std::set<std::string> used;
                for (std::size_t i = 0; i < group.rows.size(); ++i) {
                    const auto& row = group.rows[i];
                    xml += R"(<tr><td align="left" padding="0.5sc">)";
                    if (i == 0) xml += strprintf(
                        R"(<checkbox font="comicbd.ttf" name="%s" height="2sc" padding="0.5sc" value="%s">%s</checkbox>)",
                        group.id.c_str(), group.checked ? "true" : "false", escapeXml(group.label).c_str());
                    xml += strprintf(R"(</td><td align="left" padding="0.5sc"><select name="%s" value="%s" height="2sc" padding="0.5sc">)",
                        playFieldName(group, row, "Variant").c_str(), escapeXml(row.variant).c_str());
                    if (i == 0) xml += R"(<option value="AllVariants">AllVariants</option>)";
                    for (const auto& variant : group.variants) {
                        if (used.count(variant.id)) continue;
                        xml += strprintf(R"(<option value="%s">%s</option>)",
                            escapeXml(variant.id).c_str(), escapeXml(variant.label).c_str());
                    }
                    xml += "</select>";
                    used.insert(row.variant);
                    if (group.checked && group.rows.front().variant != "AllVariants" &&
                        i + 1 == group.rows.size() && group.rows.size() < group.variants.size())
                        xml += strprintf(R"(<button name="%sAdd" cmd="%i" height="4sc" padding="0.5sc" margin-left="0.5sc">+</button>)",
                            group.id.c_str(), PlayAddCommandBase + static_cast<int>(groupIndex));
                    if (i > 0) xml += strprintf(
                        R"(<button name="%sRemove%i" icon="trash-bin.png" cmd="%i" height="3sc" padding="0.25sc" margin-left="0.5sc"/>)",
                        group.id.c_str(), row.id, PlayRemoveCommandBase + row.id);
                    xml += strprintf(
                        R"(</td><td align="left" padding="0.5sc"><input name="%s" value="%s" width="8sc" height="2sc" bgcolor="white" padding="0.5sc"/></td></tr>)",
                        playFieldName(group, row, "Count").c_str(), escapeXml(row.count).c_str());
                }
            }
            xml += "</table>";
        }

        xml += strprintf(
            R"(<br height="3sc"/><button default="true" icon="SoloGame.png" font="comicbd.ttf" cmd="%i" height="%isc" padding="1sc" margin="2sc">%s</button><button icon="x.png" font="comicbd.ttf" cmd="%i" height="%isc" padding="1sc" margin="2sc">%s</button></div>)",
            command,
            command == CMD_START_CLIENT ? 8 : 4,
            escapeXml(S("IndividualPlay")).c_str(),
            CMD_CANCEL_GAME_START,
            command == CMD_START_CLIENT ? 8 : 4,
            escapeXml(S("Cancel")).c_str()
        );

        if (command == CMD_START_SERVER) {

            const auto cancelPosition = xml.rfind("<button");
            xml.insert(cancelPosition, strprintf(
                R"(<button icon="PlayServer.png" font="comicbd.ttf" cmd="%i" height="4sc" padding="1sc" margin="2sc">%s</button>)",
                CMD_START_TEAM_SERVER, escapeXml(S("TeamPlay")).c_str()));
        }

        return xml;
    }

    void showPlayParamsDialog(CmdID command) {
        loadPlayParams(command);

        auto x = position.width * 0.01f;
        auto w = position.width * 0.99f;
        if (w > 1000)
        {
            x = position.width * 0.1f;
            w = position.width * 0.8f;
        }

        playParamsDialogPtr = addXMLMessageBox(
            playParamsXml(),
            x,
            position.height * 0.05f,
            w
        );
        playParamsDialogPtr->setCommandClosePredicate([](const CMDPtr& selectedCommand) {
            return !isPlayRowCommand(selectedCommand->id) && !isGameConfigCommand(selectedCommand->id) &&
                selectedCommand->id != CMD_HIGH_SCORES;
        });

        playParamsDialogPtr->setCommandValidator(
            [command](const CMDPtr& selectedCommand, const RLXMLMessageBox& messageBox) {
                return (selectedCommand->id != command && selectedCommand->id != CMD_START_TEAM_SERVER) ||
                       !trim(messageBox.getInputValue("name")).empty();
            }
        );
    }

    void processNicknameMessageBox()
    {
        const auto oldButtons = gameConfigButtonsXml();
        const auto previousParams = currentConfigParams();
        bool changed = readPlayParams();
        if (!(previousParams == currentConfigParams())) clearDefaultHighScores();
        const CMDPtr command = playParamsDialogPtr->processCommands();
        if (playParamsCommand != CMD_START_CLIENT) {
            const auto selected = playParamsDialogPtr->getInputValue("gameConfig");
            if (selected != selectedGameConfig) {
                clearDefaultHighScores();
                selectGameConfig(selected);
                if (const auto* config = gameConfigs.find(selectedGameConfig)) applyConfigParams(config->params);
                refreshPlayParamsDialog();
                return;
            }
        }
        if (command && command->id == CMD_HIGH_SCORES) {
            showHighScoresMessageBox();
            return;
        }
        if (command && isGameConfigCommand(command->id)) {
            if (command->id == CMD_SAVE_GAME_CONFIG) {
                if (auto* config = gameConfigs.find(selectedGameConfig)) {
                    GameHighScoresStore(netlink).clear(config->id);
                    clearDefaultHighScores();
                    config->params = currentConfigParams();
                    gameConfigs.save(netlink);
                }
                refreshPlayParamsDialog();
            } else {
                showGameConfigMessageBox(command->id == CMD_DELETE_GAME_CONFIG);
            }
            return;
        }
        if (!command || isPlayRowCommand(command->id)) {
            if (command) {
                if (command->id < PlayRemoveCommandBase) {
                    const auto groupIndex = static_cast<std::size_t>(command->id - PlayAddCommandBase);
                    if (groupIndex < playFormulaGroups.size()) {
                        auto& group = playFormulaGroups[groupIndex];
                        if (group.checked && group.rows.front().variant != "AllVariants") {
                            const auto available = std::find_if(group.variants.begin(), group.variants.end(),
                                [&](const auto& variant) {
                                    return std::none_of(group.rows.begin(), group.rows.end(),
                                        [&](const auto& row) { return row.variant == variant.id; });
                                });
                            if (available != group.variants.end()) {
                                group.rows.push_back({nextPlayRowId++, available->id, "1"});
                                changed = true;
                            }
                        }
                    }
                } else {
                    for (auto& group : playFormulaGroups) {
                        const auto row = std::find_if(group.rows.begin() + 1, group.rows.end(),
                            [&](const auto& row) { return row.id == command->id - PlayRemoveCommandBase; });
                        if (row != group.rows.end()) {
                            group.rows.erase(row);
                            changed = true;
                            break;
                        }
                    }
                }
            }
            if (!(previousParams == currentConfigParams())) clearDefaultHighScores();
            if (changed || oldButtons != gameConfigButtonsXml()) refreshPlayParamsDialog();
            return;
        }

        const std::string userName = trim(playNickname);

        if (command->id == CMD_START_SOLO || command->id == CMD_START_SERVER ||
            command->id == CMD_START_TEAM_SERVER) {
            savePlayParams();
            netlink.set_game_configuration(activeGameConfiguration());
        }

        removePageControl(playParamsDialogPtr, RLPlacement::PL_TOP | RLPlacement::PL_OVERLAPPED);
        playParamsDialogPtr.reset();
        recalcPositions();

        if (command->id == CMD_CANCEL_GAME_START) {
            return;
        }

        syssettings.set("user_name", userName);
        syssettings.save();
        switch (command->id) {
            case CMD_START_SOLO:
                handleGameCommand(CMD_START_SOLO);
                break;
            case CMD_START_SERVER:
                connectionOptions.clear();
                startServerLobby(userName);
                break;
            case CMD_START_TEAM_SERVER:
                pendingServerName = userName;
                showTeamCountMessageBox();
                break;
            case CMD_START_CLIENT:
                startClientLobby(userName);
                break;
            default:
                break;
        }
    }

    void showTeamCountMessageBox()
    {
        const std::string xml = strprintf(
            R"(<div align="center" padding="20px" bgcolor="239,239,255"><text margin-bottom="1.5sc" font="comicbd.ttf" height="4sc">%s:</text><br height="3sc"/><input name="teamcount" value="2" icon="planck.png" font="comicbd.ttf" height="4sc" width="90sc" padding="8px"></input><br height="3sc"/><button default="true" font="comicbd.ttf" cmd="%i" icon="PlayServer.png" height="8sc" padding="0.5sc" margin="2sc">%s</button><button font="comicbd.ttf" icon="x.png" cmd="%i" height="8sc" padding="0.5sc" margin="2sc">%s</button></div>)",
            escapeXml(S("EnterTeamCount")).c_str(), CMD_CONFIRM_TEAM_COUNT,
            escapeXml(S("TeamPlay")).c_str(), CMD_CANCEL_GAME_START, escapeXml(S("Cancel")).c_str());
        teamCountMessageBoxPtr = addXMLMessageBox(xml, position.width * 0.1f, position.height * 0.2f, position.width * 0.8f);
        teamCountMessageBoxPtr->setCommandValidator([](const CMDPtr& command, const RLXMLMessageBox& box) {
            return command->id != CMD_CONFIRM_TEAM_COUNT || validatedTeamCount(box.getInputValue("teamcount")) != 0;
        });
    }

    void processTeamCountMessageBox()
    {
        teamCountMessageBoxPtr->getXMLControl()->setButtonEnabled(
            CMD_CONFIRM_TEAM_COUNT, validatedTeamCount(teamCountMessageBoxPtr->getInputValue("teamcount")) != 0);
        const auto command = teamCountMessageBoxPtr->processCommands();
        if (!command) return;
        const int teamCount = validatedTeamCount(teamCountMessageBoxPtr->getInputValue("teamcount"));
        removePageControl(teamCountMessageBoxPtr, RLPlacement::PL_TOP | RLPlacement::PL_OVERLAPPED);
        teamCountMessageBoxPtr.reset();
        recalcPositions();
        if (command->id == CMD_CANCEL_GAME_START) {
            pendingServerName.clear();
            return;
        }
        connectionOptions.clear();
        for (int i = 0; i < teamCount; ++i) connectionOptions.push_back(S("Team") + std::string(1, char('A' + i)));
        startServerLobby(pendingServerName);
        pendingServerName.clear();
    }

    void startServerLobby(const std::string& userName)
    {
        if (!netlink.init(userName) ||
            !netlink.set_connection_options(connectionOptions, connectionOptions.empty() ? "" : connectionOptions.front()) ||
            !netlink.start(DEFAUL_SERVER_PORT)) {
            showNetlinkError();
            return;
        }
        netlink.set_game_configuration(activeGameConfiguration());

        if (controlExists(titleBannerPtr, PL_TOP)) {
            removeControl(titleBannerPtr, PL_TOP);
            addControl(titleBannerShortPtr, PL_TOP);
            recalcPositions();
        }

        lobbyMode = LobbyMode::Server;
        gameHandedOff = false;
        lastNetworkError.clear();
        nextLobbyRefresh = std::chrono::steady_clock::now() + LobbyRefreshInterval;

        const std::string hostUserId = netlink.user_id();

        addReplaceTitleBar(hostUserId);

        replacePrimaryControl(createServerLobbyControl(), true);
    }

    void startClientLobby(const std::string& userName)
    {
        if (!netlink.init(userName) || !netlink.search(DEFAUL_SERVER_PORT)) {
            showNetlinkError();
            return;
        }

        if (controlExists(titleBannerPtr, PL_TOP)) {
            removeControl(titleBannerPtr, PL_TOP);
            addControl(titleBannerShortPtr, PL_TOP);
            recalcPositions();
        }

        lobbyMode = LobbyMode::ClientSearching;
        gameHandedOff = false;
        connectionOptions.clear();
        discoveredGames.clear();
        lastNetworkError.clear();
        nextLobbyRefresh = std::chrono::steady_clock::now() + LobbyRefreshInterval;
        replacePrimaryControl(createClientLobbyControl(), true);
    }

    void refreshLobbyIfDue()
    {
        if (lobbyMode == LobbyMode::Selection || gameHandedOff) {
            return;
        }

        if (lobbyMode == LobbyMode::ClientChoosing || lobbyMode == LobbyMode::ClientWaiting) {
            // Start/final messages can arrive together just before the host closes.
            if (lobbyMode == LobbyMode::ClientWaiting && netlink.is_game_started()) {
                handOffGame();
                return;
            }
            if (!netlink.is_connected()) {
                showNetlinkError();
                cancelLobby();
                return;
            }
        }

        const auto now = std::chrono::steady_clock::now();
        if (now < nextLobbyRefresh) {
            return;
        }
        nextLobbyRefresh = now + LobbyRefreshInterval;

        if (lobbyMode == LobbyMode::Server) {
            replacePrimaryControl(createServerLobbyControl(), false);
            return;
        }

        if (lobbyMode == LobbyMode::ClientChoosing) return;
        if (lobbyMode == LobbyMode::ClientWaiting) {
            const auto users = netlink.get_users();
            if (!netlink.last_error().empty()) {
                showNetlinkError();
                cancelLobby();
                return;
            }
            replacePrimaryControl(createConnectedLobbyControl(users), false);
            return;
        }

        if (netlink.is_search_finished()) {
            if (!netlink.search(DEFAUL_SERVER_PORT)) {
                showNetlinkError();
            } else {
                lastNetworkError.clear();
            }
        }
        refreshDiscoveredGames();
        replacePrimaryControl(createClientLobbyControl(), false);
    }

    void refreshDiscoveredGames()
    {
        discoveredGames.clear();
        std::istringstream entries(netlink.get_search_results());
        std::string entry;
        while (std::getline(entries, entry)) {
            const std::size_t separator = entry.find("::");
            if (separator == std::string::npos || separator == 0 ||
                separator + 2 >= entry.size()) {
                continue;
            }
            discoveredGames.push_back({
                entry.substr(0, separator),
                entry.substr(separator + 2)
            });
        }
    }

    void connectToGame(const DiscoveredGame& game)
    {
        netlink.stop();
        if (!netlink.connect(game.uri)) {
            showNetlinkError();
            if (netlink.search(DEFAUL_SERVER_PORT)) {
                lastNetworkError.clear();
            } else {
                showNetlinkError();
            }
            return;
        }

        connectedGameName = game.userName;
        connectionOptions = netlink.get_connection_options();
        if (connectionOptions.empty()) netlink.request_high_scores();
        lobbyMode = connectionOptions.empty() ? LobbyMode::ClientWaiting : LobbyMode::ClientChoosing;
        addReplaceTitleBar(connectedGameName);
        replacePrimaryControl(createConnectedLobbyControl(), true);
        nextLobbyRefresh = std::chrono::steady_clock::now();
    }

    void handOffGame()
    {
        if (gameHandedOff) return;
        gameHandedOff = true;
        handleGameCommand(connectionOptions.empty() ? CMD_START_MULTIPLAYER : CMD_START_MULTIPLAYER_TEAMS);
    }

    void addReplaceTitleBar(const std::string& hostUserId = "") {

        std::string gameTitleBanner = strprintf(
            R"(<div align="center" padding="15px" bgcolor="205,255,205"><text font="comicbd.ttf" height="4sc" align="center">%s</text>)",
            escapeXml(S("Game")).c_str()
        );
        if (!hostUserId.empty()) {
            gameTitleBanner += strprintf(
                    R"(<text icon="planck_bw.png" bgcolor="255,255,255" margin-left="2sc" padding="1sc" height="4sc">%s</text></div>)",
                    escapeXml(hostUserId).c_str()
                );
        } else {
            gameTitleBanner += "</div>";
        }
        if (gameTitleBannerPtr) {
            removePageControl(gameTitleBannerPtr, PL_TOP);
        }
        gameTitleBannerPtr = std::make_shared<RLXMLControl>(gameTitleBanner);
        addControl(gameTitleBannerPtr, RLPlacement::PL_TOP);
    }

    void cancelLobby()
    {
        if (controlExists(titleBannerShortPtr, PL_TOP)) {
            removeControl(titleBannerShortPtr, PL_TOP);
            addControl(titleBannerPtr, PL_TOP);
            recalcPositions();
        }
        netlink.disconnect();
        netlink.stop();
        lobbyMode = LobbyMode::Selection;
        gameHandedOff = false;
        connectionOptions.clear();
        connectedGameName.clear();
        discoveredGames.clear();
        lastNetworkError.clear();
        addReplaceTitleBar();
        replacePrimaryControl(createSelectionControl(), true);
    }

    void showNetlinkError()
    {
        const std::string error = netlink.game_error().empty() ? netlink.last_error() : netlink.game_error();
        if (error.empty() || error == lastNetworkError) {
            return;
        }
        lastNetworkError = error;
        addMessageBox(
            error,
            position.width * 0.1f,
            position.height * 0.15f,
            position.width * 0.8f
        );
    }

    void replacePrimaryControl(const RLBaseControlPtr& control, bool animate, int placement = PrimaryPlacement )
    {
        auto scrollPos = primaryControlPtr->getScrollPos();
        if (primaryControlPtr) {
            removePageControl(primaryControlPtr, placement);
        }
        primaryControlPtr = control;
        control->setScrollPos(scrollPos);
        addControl(primaryControlPtr, placement);
        recalcPositions();

        if (animate) {
            startUnfoldEffect("PlayGameStart-unfold-primary", primaryControlPtr->drawRectPtr, 490);
        }
    }

    void removePageControl(const RLBaseControlPtr& control, int placement)
    {
        auto& controlGroup = controls[placement];
        controlGroup.erase(
            std::remove(controlGroup.begin(), controlGroup.end(), control),
            controlGroup.end()
        );
        control_positions.erase(control);
    }

    void startEntranceEffects()
    {
        startUnfoldEffect("PlayGameStart-unfold-header", titleBannerPtr->drawRectPtr, 1180);
        startUnfoldEffect("PlayGameStart-unfold-title", gameTitleBannerPtr->drawRectPtr, 990);
        startUnfoldEffect("PlayGameStart-unfold-primary", primaryControlPtr->drawRectPtr, 990);
    }

    void startUnfoldEffect(
        const std::string& effectId,
        const RectanglePtr& drawRectPtr,
        int durationMs
    )
    {
        if (!drawRectPtr) {
            return;
        }
        effectsmanager.effects.erase(effectId);

        RLEffectPtr effect = std::make_shared<RLEffect>(ACCELERATED);
        effect->unfoldTop(drawRectPtr, durationMs);
        effectsmanager.add(effectId, effect, [](const std::string&) {});
    }

    RLXMLControlPtr titleBannerPtr;
    RLXMLControlPtr titleBannerShortPtr;
        RLXMLControlPtr gameTitleBannerPtr;
    RLBaseControlPtr primaryControlPtr;
    RLXMLMessageBoxPtr playParamsDialogPtr;
    RLXMLMessageBoxPtr gameConfigMessageBoxPtr;
    RLXMLMessageBoxPtr highScoresMessageBoxPtr;
    std::string highScoresXml;
    bool highScoresTeams = false;
    GameConfigStore gameConfigs;
    std::string selectedGameConfig;
    bool deletingGameConfig = false;
    std::vector<PlayFormulaGroup> playFormulaGroups;
    CmdID playParamsCommand = CMD_START_SOLO;
    std::string playProfilePrefix;
    std::string playNickname;
    int playLevel = 0;
    int nextPlayRowId = 0;
    RLXMLMessageBoxPtr teamCountMessageBoxPtr;
    RLXMLControlPtr statusBarPtr;

    GameCommandHandler handleGameCommand;
    std::function<void()> onHome;
    LobbyMode lobbyMode = LobbyMode::Selection;
    std::vector<DiscoveredGame> discoveredGames;
    std::chrono::steady_clock::time_point nextLobbyRefresh{};
    std::string lastNetworkError;
    bool gameHandedOff = false;
    std::vector<std::string> connectionOptions;
    std::string connectedGameName;
    std::string pendingServerName;
};

typedef std::shared_ptr<PagePlayGameStart> PagePlayGameStartPtr;
