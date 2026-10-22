#pragma once

#include <algorithm>
#include <chrono>
#include <cctype>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "NetLink.h"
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

        if (command->id == CMD_CANCEL_GAME_START) {
            cancelLobby();
        } else if (lobbyMode == LobbyMode::Server && !gameHandedOff &&
                   (command->id == CMD_START_MULTIPLAYER || command->id == CMD_START_MULTIPLAYER_TEAMS)) {
            if (publishGameOptions() && netlink.start_game()) {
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
            if (result > 5) return 0;
        }
        return result >= 1 ? result : 0;
    }

    static bool publishGameOptions()
    {
        std::map<std::string, int> options;
        netlink.get_local_int_options(options);
        std::string payload;
        for (const auto& option : options) {
            if (!payload.empty()) payload += '\n';
            payload += option.first + "=" + std::to_string(option.second);
        }
        return netlink.post_data("game_options", payload);
    }

    std::string usersXml(const std::vector<std::string>& users) const
    {
        std::string xml;
        const auto addUser = [&xml](const std::string& user) {
            std::string uname = user.substr(0, user.rfind('_'));
            xml += strprintf(
                R"(<text icon="planck.png" bgcolor="255,255,255" margin-top="0.5sc" margin-right="1sc" padding="1sc" height="4sc">%s</text>)",
                escapeXml(uname).c_str());
        };
        if (connectionOptions.empty()) {
            for (const auto& user : users) addUser(user);
        } else {
            for (const auto& option : connectionOptions) {
                xml += strprintf(R"(<br/><text icon="planck_bw.png" margin-top="0.5sc" margin-right="1sc" height="4sc" padding="1sc">%s:</text>)",
                                 escapeXml(option).c_str());
                const std::string prefix = option + "/";
                for (const auto& user : users) {
                    if (user.compare(0, prefix.size(), prefix) == 0) addUser(user.substr(prefix.size()));
                }
            }
        }
        xml += "<br/><br/>";
        return xml;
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
                R"(<text padding="2sc" margin-right="2sc" margin-top="1sc" icon="planck.png" align="center" height="4sc" bgcolor="255,255,255">%s</text><button padding="0.5sc" align="center" icon="PlayClient.png" cmd="%i" height="6sc">%s</button><br height="2sc"/>)",
                escapeXml(discoveredGames[index].userName).c_str(),
                ConnectGameCommandBase + static_cast<int>(index),
                escapeXml(S("Start")).c_str()
            );
        }

        xml += strprintf(
            R"(<button padding="2sc" margin-top="3sc"font="comicbd.ttf" cmd="%i" height="10sc">%s</button></div>)",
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
        xml += strprintf(R"(<br/><button padding="2sc" margin-top="3sc" font="comicbd.ttf" cmd="%i" height="10sc">%s</button></div>)",
                         CMD_CANCEL_GAME_START, escapeXml(S("Cancel")).c_str());
        return std::make_shared<RLXMLControl>(xml);
    }

    void showPlayParamsDialog(CmdID command)
    {
        std::string xml = strprintf(
            R"(<div vscrollbar="true" align="center" padding="20px" bgcolor="239,239,255"><text margin-bottom="1.5sc" font="comicbd.ttf" height="4sc">%s:</text><br height="3sc"/><input name="name" value="%s" icon="planck.png" font="comicbd.ttf" height="4sc" width="90sc" padding="8px"></input>)",
            escapeXml(S("EnterNickname")).c_str(),
            escapeXml(syssettings.getStr("user_name")).c_str()
        );

        if ((command == CMD_START_SERVER) || (command == CMD_START_SOLO)) {
            std::vector<std::string> levelNames;
            boost::split(levelNames, S("Level"), boost::is_any_of("|"));
            xml += R"(<br height="3sc"/><select name="level" value="0" height="2.5sc" margin-top="2sc" margin-bottom="1sc" padding="0.5sc">)";
            int pos = 0;
            for (auto & name : levelNames) {
                xml += strprintf(R"(<option value="%i">%s</option>)", pos, escapeXml(name).c_str());
                pos ++;
            }
            xml += "</select><br/>";

            std::vector<std::string> tlist;
            stringmanager.getIdsContainingToken("Title", tlist);
            for (auto & token : tlist) {
                std::string name = token.substr(0, 5);
                xml += strprintf(R"(<br/><checkbox font="comicbd.ttf" name="%s" height="2sc" padding="0.5sc" value="true">%s,</checkbox><input name="%sCount" value="1" height="2sc" bgcolor="255,255,255" padding="0.5sc"></input><text value="1" height="2sc" padding="0.5sc">%s</text>)", token.c_str(), S(token).c_str(), name.c_str(), S("Tasks").c_str());
            }
        }

        xml += strprintf(
            R"(<br height="3sc"/><button default="true" font="comicbd.ttf" cmd="%i" height="8sc" padding="1sc" margin="2sc">%s</button><button font="comicbd.ttf" cmd="%i" height="8sc" padding="1sc" margin="2sc">%s</button></div>)",
            command,
            escapeXml(S(command == CMD_START_SERVER ? "IndividualPlay" : "OK")).c_str(),
            CMD_CANCEL_GAME_START,
            escapeXml(S("Cancel")).c_str()
        );

        if (command == CMD_START_SERVER) {
            const auto cancelPosition = xml.rfind("<button");
            xml.insert(cancelPosition, strprintf(
                R"(<button font="comicbd.ttf" cmd="%i" height="8sc" padding="1sc" margin="2sc">%s</button>)",
                CMD_START_TEAM_SERVER, escapeXml(S("TeamPlay")).c_str()));
        }

        playParamsDialogPtr = addXMLMessageBox(
            xml,
            position.width * 0.1f,
            position.height * 0.05f,
            position.width * 0.8f
        );
        playParamsDialogPtr->setCommandValidator(
            [command](const CMDPtr& selectedCommand, const RLXMLMessageBox& messageBox) {
                return (selectedCommand->id != command && selectedCommand->id != CMD_START_TEAM_SERVER) ||
                       !trim(messageBox.getInputValue("name")).empty();
            }
        );
    }

    void processNicknameMessageBox()
    {
        const CMDPtr command = playParamsDialogPtr->processCommands();
        if (!command) {
            return;
        }

        const std::string userName = trim(playParamsDialogPtr->getInputValue("name"));

        // level
        int level = std::atoi(playParamsDialogPtr->getInputValue("level").c_str());
        netlink.set_local_option("level", level);

        // functions
        std::vector<std::string> tlist;
        stringmanager.getIdsContainingToken("Title", tlist);
        for (auto & token : tlist) {
            std::string name = token.substr(0, 5);
            int count = 0;
            if (playParamsDialogPtr->getInputValue(token.c_str()) == "true") {
                count = std::atoi(playParamsDialogPtr->getInputValue(name + "Count").c_str());
            }
            const std::string savename = "#" + name;
            netlink.set_local_option(savename.c_str(), std::max(0, count));
        }

        removePageControl(playParamsDialogPtr, RLPlacement::PL_TOP | RLPlacement::PL_OVERLAPPED);
        playParamsDialogPtr.reset();
        recalcPositions();

        if (command->id == CMD_CANCEL_GAME_START) {
            return;
        }

        syssettings.set("user_name", userName);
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
            R"(<div align="center" padding="20px" bgcolor="239,239,255"><text margin-bottom="1.5sc" font="comicbd.ttf" height="4sc">%s:</text><br height="3sc"/><input name="teamcount" value="2" icon="planck.png" font="comicbd.ttf" height="4sc" width="90sc" padding="8px"></input><br height="3sc"/><button default="true" font="comicbd.ttf" cmd="%i" height="8sc" padding="2sc" margin="2sc">%s</button><button font="comicbd.ttf" cmd="%i" height="8sc" padding="2sc" margin="2sc">%s</button></div>)",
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
            if (!netlink.is_connected()) {
                showNetlinkError();
                cancelLobby();
                return;
            }
            if (lobbyMode == LobbyMode::ClientWaiting && netlink.is_game_started()) {
                handOffGame();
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
        const std::string error = netlink.last_error();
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
