#pragma once

#include <algorithm>
#include <chrono>
#include <cctype>
#include <functional>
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

        const std::string titleBanner = strprintf(
            R"(<div align="center" bgcolor="skyblue"><img name="%s" height="30sc"/><br/><text margin-bottom="1sc" font="comicbd.ttf" height="10sc" bgcolor="black" padding-left="15px">%s</text></div>)",
            "MaestroMath.png",
            APP_NAME
        );
        titleBannerPtr = std::make_shared<RLXMLControl>(titleBanner);
        addControl(titleBannerPtr, RLPlacement::PL_TOP);

        const std::string gameTitleBanner = strprintf(
            R"(<div align="center" padding="15px" bgcolor="205,255,205"><text font="comicbd.ttf" height="4sc" align="center">%s</text></div>)",
            escapeXml(S("Game")).c_str()
        );
        gameTitleBannerPtr = std::make_shared<RLXMLControl>(gameTitleBanner);
        addControl(gameTitleBannerPtr, RLPlacement::PL_TOP);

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
        if (lobbyMode != LobbyMode::Selection) {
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
        if (nicknameMessageBoxPtr) {
            processNicknameMessageBox();
            return nullptr;
        }

        refreshLobbyIfDue();

        if (!primaryControlPtr) {
            return nullptr;
        }

        const CMDPtr command = primaryControlPtr->processCommands();
        if (!command) {
            return nullptr;
        }

        if (lobbyMode == LobbyMode::Selection) {
            if (command->id == CMD_HOME) {
                onHome();
            } else if (command->id == CMD_START_SOLO ||
                command->id == CMD_START_SERVER ||
                command->id == CMD_START_CLIENT) {
                showNicknameMessageBox(static_cast<CmdID>(command->id));
            }
            return nullptr;
        }

        if (command->id == CMD_CANCEL_GAME_START) {
            cancelLobby();
        } else if (lobbyMode == LobbyMode::Server &&
                   command->id == CMD_START_MULTIPLAYER) {
            handleGameCommand(CMD_START_MULTIPLAYER);
        } else if (lobbyMode == LobbyMode::Client &&
                   command->id >= ConnectGameCommandBase &&
                   command->id < ConnectGameCommandBase + static_cast<int>(discoveredGames.size())) {
            connectToGame(discoveredGames[command->id - ConnectGameCommandBase].uri);
        }

        return nullptr;
    }

private:

    enum class LobbyMode {
        Selection,
        Server,
        Client
    };

    struct DiscoveredGame {
        std::string userName;
        std::string uri;
    };

    static constexpr int PrimaryPlacement = RLPlacement::PL_HMIDDLE | RLPlacement::PL_VMIDDLE;
    static constexpr int ConnectGameCommandBase = 1000;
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

    RLXMLControlPtr createServerLobbyControl()
    {
        const std::string hostUserId = netlink.user_id();

        std::string xml = strprintf(
            R"(<div align="center" padding="20px" bgcolor="239,239,255"><text font="comicbd.ttf" height="4sc">%s</text><br height="2sc"/>)",
            escapeXml(S("WaitingForPlayers")).c_str()
        );

        const std::vector<std::string> users = netlink.get_users();
        bool hasClient = false;
        for (const std::string& user : users) {
            if (user == hostUserId) {
                continue;
            }
            hasClient = true;
            xml += strprintf(
                R"(<text icon="planck.png" bgcolor="255,255,255" margin-top="1sc" margin-right="2sc" padding="1sc" height="4sc">%s</text>)",
                escapeXml(user).c_str()
            );
        }

        if (hasClient) {
            xml += strprintf(
                R"(<br/><button padding="1.5sc" margin-top="3sc" margin-right="2sc" icon="PlayServer.png" cmd="%i" height="10sc">%s</button>)",
                CMD_START_MULTIPLAYER,
                escapeXml(S("Start")).c_str()
            );
        }

        xml += strprintf(
            R"(<button padding="2sc" margin-top="3sc" font="comicbd.ttf" cmd="%i" height="10sc">%s</button></div>)",
            CMD_CANCEL_GAME_START,
            escapeXml(S("Cancel")).c_str()
        );
        return std::make_shared<RLXMLControl>(xml);
    }

    RLXMLControlPtr createClientLobbyControl() const
    {
        std::string xml = strprintf(
            R"(<div align="center" padding="20px" bgcolor="239,239,255"><text font="comicbd.ttf" height="5sc">%s</text><br height="2sc"/>)",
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

    void showNicknameMessageBox(CmdID command)
    {
        const std::string xml = strprintf(
            R"(<div align="center" padding="20px" bgcolor="239,239,255"><text margin-bottom="1.5sc" font="comicbd.ttf" height="4sc">%s:</text><br height="3sc"/><input name="name" value="%s" icon="planck.png" font="comicbd.ttf" height="4sc" width="90sc" padding="8px"></input><br height="3sc"/><button default="true" font="comicbd.ttf" cmd="%i" height="8sc" padding="2sc" margin="2sc">%s</button><button font="comicbd.ttf" cmd="%i" height="8sc" padding="2sc" margin="2sc">%s</button></div>)",
            escapeXml(S("EnterNickname")).c_str(),
            escapeXml(syssettings.getStr("user_name")).c_str(),
            command,
            escapeXml(S("OK")).c_str(),
            CMD_CANCEL_GAME_START,
            escapeXml(S("Cancel")).c_str()
        );

        nicknameMessageBoxPtr = addXMLMessageBox(
            xml,
            position.width * 0.1f,
            position.height * 0.2f,
            position.width * 0.8f
        );
        nicknameMessageBoxPtr->setCommandValidator(
            [command](const CMDPtr& selectedCommand, const RLXMLMessageBox& messageBox) {
                return selectedCommand->id != command ||
                       !trim(messageBox.getInputValue("name")).empty();
            }
        );
    }

    void processNicknameMessageBox()
    {
        const CMDPtr command = nicknameMessageBoxPtr->processCommands();
        if (!command) {
            return;
        }

        const std::string userName = trim(nicknameMessageBoxPtr->getInputValue("name"));
        removePageControl(nicknameMessageBoxPtr, RLPlacement::PL_TOP | RLPlacement::PL_OVERLAPPED);
        nicknameMessageBoxPtr.reset();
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
                startServerLobby(userName);
                break;
            case CMD_START_CLIENT:
                startClientLobby(userName);
                break;
            default:
                break;
        }
    }

    void startServerLobby(const std::string& userName)
    {
        if (!netlink.init(userName) || !netlink.start(DEFAUL_SERVER_PORT)) {
            showNetlinkError();
            return;
        }

        lobbyMode = LobbyMode::Server;
        lastNetworkError.clear();
        nextLobbyRefresh = std::chrono::steady_clock::now() + LobbyRefreshInterval;

        const std::string hostUserId = netlink.user_id();

        std::string gameTitleBanner = strprintf(
            R"(<div align="center" padding="15px" bgcolor="205,255,205"><text font="comicbd.ttf" height="4sc" align="center">%s</text>)",
            escapeXml(S("Game")).c_str()
        );
        gameTitleBanner += strprintf(
                R"(<text icon="planck_bw.png" bgcolor="255,255,255" margin-left="2sc" padding="1sc" height="4sc">%s</text></div>)",
                escapeXml(hostUserId).c_str()
            );
        removePageControl(gameTitleBannerPtr, PL_TOP);
        gameTitleBannerPtr = std::make_shared<RLXMLControl>(gameTitleBanner);
        addControl(gameTitleBannerPtr, RLPlacement::PL_TOP);
        //replacePrimaryControl(gameTitleBannerPtr, true, RLPlacement::PL_TOP);

        replacePrimaryControl(createServerLobbyControl(), true);
    }

    void startClientLobby(const std::string& userName)
    {
        if (!netlink.init(userName) || !netlink.search(DEFAUL_SERVER_PORT)) {
            showNetlinkError();
            return;
        }

        lobbyMode = LobbyMode::Client;
        clientConnected = false;
        discoveredGames.clear();
        lastNetworkError.clear();
        nextLobbyRefresh = std::chrono::steady_clock::now() + LobbyRefreshInterval;
        replacePrimaryControl(createClientLobbyControl(), true);
    }

    void refreshLobbyIfDue()
    {
        if (lobbyMode == LobbyMode::Selection || clientConnected) {
            return;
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

    void connectToGame(const std::string& uri)
    {
        netlink.stop();
        if (!netlink.connect(uri)) {
            showNetlinkError();
            if (netlink.search(DEFAUL_SERVER_PORT)) {
                lastNetworkError.clear();
            } else {
                showNetlinkError();
            }
            return;
        }

        clientConnected = true;
        handleGameCommand(CMD_START_MULTIPLAYER);
    }

    void cancelLobby()
    {
        netlink.stop();
        lobbyMode = LobbyMode::Selection;
        clientConnected = false;
        discoveredGames.clear();
        lastNetworkError.clear();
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
        if (primaryControlPtr) {
            removePageControl(primaryControlPtr, placement);
        }
        primaryControlPtr = control;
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
    RLXMLControlPtr gameTitleBannerPtr;
    RLBaseControlPtr primaryControlPtr;
    RLXMLMessageBoxPtr nicknameMessageBoxPtr;
    RLXMLControlPtr statusBarPtr;

    GameCommandHandler handleGameCommand;
    std::function<void()> onHome;
    LobbyMode lobbyMode = LobbyMode::Selection;
    std::vector<DiscoveredGame> discoveredGames;
    std::chrono::steady_clock::time_point nextLobbyRefresh{};
    std::string lastNetworkError;
    bool clientConnected = false;
};

typedef std::shared_ptr<PagePlayGameStart> PagePlayGameStartPtr;
