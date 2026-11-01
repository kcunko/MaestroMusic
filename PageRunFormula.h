//
// Created by kresi on 17.1.2026..
//

#pragma once

// ****************************************************************
// množenje dvoznamenkastih brojeva sa dvoznamenkastim

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <random>
#include <string>
#include <utility>

#include <boost/algorithm/string.hpp>

#include "RLFileListBrowser.h"
#include "project_info.h"

#include "RLXMLControl.h"
#include "RLGridBoard.h"
#include "RLPage.h"
#include "RLListBrowser.h"
#include "RLEffect.h"

#include "Settings.h"
#include "StringsManager.h"
#include "FileLoader.h"

#include "commands.h"
#include "GameSession.h"
#include "GameNetLink.h"
#include "GameReport.h"
#include "DivisionAnswers.h"

class helper_factors {
public:
    helper_factors(int b, const std::string& s) {
        basestr = std::to_string(b);
        base = b;
        factorstr = s;
    }
    int base;
    std::string basestr;
    std::string factorstr;
};


class PageRunFormula : public RLPage {
public:

    enum class Mode { Practice, Game };

    PageRunFormula(
        const std::string& formula,
        r::Rectangle position,
        std::function<void()> onHome
    )
        : RLPage(formula, position),
          onHome(std::move(onHome))
    {
        if (!this->onHome) {
            throw std::invalid_argument("Home navigation callback must be provided.");
        }

        this->formula = formula;
        if (formula == "D01" || formula == "D03") {
            for (int x = 9; x >= 1; --x) formula_variants.push_back(formula + "02030" + std::to_string(x));
        } else if (formula == "D04") {
            formula_variants = {"D040002", "D040003", "D040004"};
        } else if (formula == "D02") {
            formula_variants = {formula + "0203"};
        } else if (formula == "M03") {
            formula_variants = { "M0322", "M0332", "M0342", "M0352", "M0333", "M0343", "M0353", "M0344", "M0354", "M0355" };
        }
        else if (formula == "M02") {
            formula_variants.clear();
            for (int i = 0; i<10; i++) {
                formula_variants.emplace_back(strprintf("M0202%02i", i));
                switch (i) {
                    case 0:
                        helper_factors_list.emplace_back(std::make_shared<helper_factors>(100, "100"));
                        break;
                    case 1:
                        helper_factors_list.emplace_back(std::make_shared<helper_factors>(50, "100/2"));
                        break;
                    case 2:
                        helper_factors_list.emplace_back(std::make_shared<helper_factors>(150, "300/2"));
                        break;
                    case 3:
                        helper_factors_list.emplace_back(std::make_shared<helper_factors>(200, "200"));
                        break;
                    case 4:
                        helper_factors_list.emplace_back(std::make_shared<helper_factors>(250, "500/2"));
                        break;
                    case 5:
                        helper_factors_list.emplace_back(std::make_shared<helper_factors>(300, "300"));
                        break;
                    case 6:
                        helper_factors_list.emplace_back(std::make_shared<helper_factors>(350, "700/2"));
                        break;
                    case 7:
                        helper_factors_list.emplace_back(std::make_shared<helper_factors>(400, "400"));
                        break;
                    case 8:
                        helper_factors_list.emplace_back(std::make_shared<helper_factors>(450, "900/2"));
                        break;
                    case 9:
                        helper_factors_list.emplace_back(std::make_shared<helper_factors>(500, "500"));
                        break;
                }
            }
        } else {
            stringmanager.getIdsStartingWith(formula, formula_variants, 5);
        }
        formula_variant_position = 0;
        formula_variant = activeVariantId(formula_variants[formula_variant_position]);
        buildVariantControls();
    }

    PageRunFormula(
        std::vector<MathTask> tasks,
        r::Rectangle position,
        std::function<void()> onHome,
        GameNetLink* gameLink = nullptr
    )
        : RLPage("Game", position),
          onHome(std::move(onHome)),
          mode(Mode::Game),
          gameTasks(std::move(tasks)),
          gameLink(gameLink)
    {
        if (!this->onHome) {
            throw std::invalid_argument("Home navigation callback must be provided.");
        }
        if (gameTasks.empty()) {
            throw std::invalid_argument("A game requires at least one generated task.");
        }
        if (!gameLink) {
            soloConfiguration = netlink.game_configuration();
            soloNickname = syssettings.getStr("user_name");
            soloSession = game_session_id();
        }
        for (int i = 0; i < 10; ++i) {
            helper_factors_list.emplace_back(std::make_shared<helper_factors>(
                math_task_base_for_index(i), math_task_factor_for_index(i)));
        }
        prepareGameRound();
        buildVariantControls();
    }

    ~PageRunFormula() {
        clearOutgoingXmlControls();
        clearVariantEffects();
    }

    void init()
    {
        initializeVariantControls();
    }

    std::string RT(const std::string& mstr, const std::map<std::string, std::string>& tokens) {
        std::string str = mstr;
        for (auto& token : tokens) {
            size_t pos = str.find(token.first);
            if (pos != std::string::npos) {
                str.replace(pos, token.first.length(), token.second);
            }
        }
        return str;
    }

    void get_tokens(std::map<std::string, std::string>& tokens)
    {
        tokens.clear();
        if (formula == "D01" || formula == "D03") tokens["{X}"] = formula_variant.substr(8, 1);
        if (formula == "M02") {
            auto hfPtr = helper_factors_list.at(formula_variant_position);
            tokens["{base}"] = hfPtr->basestr;
            tokens["{factor}"] = hfPtr->factorstr;
        }
    }

    void set_random_numbers(bool animateChanges = false)
    {
        gridControlPtr->clear_grid_helper_messages();
        gridControlPtr->reset_helper_data();

        // ***********************************************************************************************************
        // * M01

        MathTask mt;
        if (mode == Mode::Game) {
            mt = gameTasks.at(currentTaskIndex);
        } else if (!generate_random_math_task(level, formula_variant, mt, isDivision() ? dividendDigits() : 0)) {
            throw std::runtime_error("Unsupported formula variant: " + formula_variant);
        }

        if (isDivision()) {
            gridControlPtr->set_values(divisionPosition(0, 0), std::to_string(mt.n1), divisionPosition(0, 2),
                std::to_string(mt.n2), divisionPosition(formula == "D04" ? 1 : 0, 5), "", animateChanges);
            if (formula == "D04" && !isExpertLevel()) {
                const auto divisor = std::to_string(mt.n2);
                const size_t suffixLength = mt.n2 > 500 ? 2 : 1;
                const auto split = divisor.size() - suffixLength;
                gridControlPtr->get_grid_item(divisionPosition(0, 3))->setText(divisor.substr(split));
                gridControlPtr->get_grid_item(divisionPosition(0, 4))->setText(divisor.substr(0, split));
            }
            const auto result = gridControlPtr->get_result_draw_item();
            gridControlPtr->resultValidator = [result, quotient = formula == "D04", n1 = mt.n1, n2 = mt.n2]() {
                if (quotient) return division_integer_correct(result->paramsPtr->text, n1 / n2);
                return division_decimal_correct(result->paramsPtr->text, n1, n2);
            };
            gridControlPtr->set_focus(result);
        } else if (formula_variant == "M0102") {
            int z3 = mt.n1 / 10;
            int s1 = (mt.n1 % 10) * (mt.n2 % 10);
            gridControlPtr->set_values( 0, std::to_string(mt.n1), 8, std::to_string(mt.n2), 18, std::to_string(mt.n1*mt.n2), animateChanges );
            gridControlPtr->add_helper_data( strprintf("%02i", s1), S("M0102Help01"), "", {{0, 1, 1}, {8, 1, 1}}, 18, 999);
            gridControlPtr->add_helper_data( std::to_string(mt.n1*mt.n2), S("M0102Help02"), "", {{0, 0, 1}, {8, 0, 1}}, 18, 0 );

        } else if (formula_variant == "M0103") {
            int z3 = mt.n1 / 10;
            int s1 = (mt.n1 % 10) * (mt.n2 % 10);
            gridControlPtr->set_values( 0, std::to_string(mt.n1), 8, std::to_string(mt.n2), 18, std::to_string(mt.n1*mt.n2), animateChanges );
            gridControlPtr->add_helper_data( strprintf("%02i", s1), S("M0103Help01"), "", {{0, 2, 1}, {8, 2, 1}}, 18, 999);
            gridControlPtr->add_helper_data( std::to_string(mt.n1*mt.n2), S("M0103Help02"), "", {{0, 0, 2}, {8, 0, 2}}, 18, 0 );
            gridControlPtr->add_helper_data( std::to_string(mt.n1*mt.n2), S("M0103Help03"), "", {{0, 0, 2}, {8, 0, 2}}, 18, 0 );
            gridControlPtr->add_helper_data( std::to_string(mt.n1*mt.n2), S("M0103Help04"), "", {{0, 0, 2}, {8, 0, 2}}, 18, 0 );
        }

        // ***********************************************************************************************************
        // * M02

        else if (formula_variant.substr(0, 5) == "M0202") {
            std::shared_ptr<helper_factors> hfPtr = helper_factors_list[formula_variant_position];

            if (mode != Mode::Game) {
                mt.n1 = hfPtr->base - mt.f1;
                mt.n2 = hfPtr->base - mt.f2;
            }

            int res1 = mt.n1 - hfPtr->base;
            int res2 = mt.n2 - hfPtr->base;
            int res3 = res1*res2;
            int res4 = mt.n1+res2;

            gridControlPtr->set_values(
                0,
                std::to_string(mt.n1),
                8,
                std::to_string(mt.n2),
                gridControlPtr->get_result_grid_position(),
                std::to_string(mt.n1*mt.n2),
                animateChanges
            );

            std::map<std::string, std::string> tokens;
            get_tokens(tokens);

            gridControlPtr->add_helper_data( strprintf("%i", res1), RT(S("M0202Help01"), tokens), "", {{0, 0, 10}}, 6, 999 );
            gridControlPtr->add_helper_data( strprintf("%i", res2), RT(S("M0202Help02"), tokens), "", {{8, 0, 10}}, 14, 999 );
            gridControlPtr->add_helper_data( strprintf("%i", res3), S("M0202Help03"), "", {{6, 0, 10}, {14, 0, 10}}, 22, 999 );
            gridControlPtr->add_helper_data( strprintf("%i", res4), S("M0202Help04"), "", {{0, 0, 10}, {14, 0, 10}}, 16, 999 );
            gridControlPtr->add_helper_data( strprintf("%i", res4), S("M0202Help04"), "", {{6, 0, 10}, {8, 0, 10}}, 16, 999 );
            gridControlPtr->add_helper_data( strprintf("%i", mt.n1*mt.n2), RT(S("M0202Help05"), tokens), "", {{16, 0, 5}, {22, 0, 5}}, 24, 999 );

        }

        // ***********************************************************************************************************
        // * M03

        else if (formula == "M03")  {

            int gx = gridControlPtr->grid_x;
            int gy = gridControlPtr->get_source_grid_y();
            int source_result_pos = (gy-1)*gx;
            int result_pos = gridControlPtr->get_result_grid_position();

            gridControlPtr->set_values( 0, std::to_string(mt.n1), gx, std::to_string(mt.n2), result_pos, std::to_string(mt.n1*mt.n2), animateChanges );

            std::map<std::string, std::string> tokens;
            get_tokens(tokens);

            std::vector<int> sum;
            std::map<int, std::vector<int>> sum_ndx_list;
            for (int i = 0; i < gx; i++ ) sum.push_back(0);

            // umnošci

            const std::string ht01 = RT(S("M03Hard01"), tokens);
            int saveri = -1;
            std::string saveRes;

            for (int i = mt.n1len-1; i >= 0; i--) {
                for (int j = mt.n2len-1; j >=0; j--) {
                    int posa = i;
                    int a = mt.n1;
                    if (posa > 0) a /= pow(10, posa);
                    a = a % 10;

                    int posx = j;
                    int x = mt.n2;
                    if (posx>0) x /= pow(10, posx);
                    x = x % 10;

                    int ri = (3+j)*gx-1-i-j;
                    sum[ri%gx]+= a*x;
                    sum_ndx_list[ri%gx].emplace_back(ri);

                    if (isEasyLevel()) {
                        gridControlPtr->add_helper_data( strprintf("%i", a*x), RT(S("M03Help01"), tokens), "", {{0, mt.n1len-i-1, 1}, {gx, mt.n2len-j-1, 1}}, ri, 999 );
                    } else if  (isMediumLevel() && ((ri%gx == 0) || (ri%gx == gx-1))) {
                        if (ri%gx == gx-1) {
                            saveri = ri;
                            saveRes = strprintf("%i", a*x);
                        } else {
                            gridControlPtr->add_helper_data( strprintf("%i", a*x), ht01, "", {{ri, 0, 999 } }, ri, 999, ht01 );
                        }
                    }

                }
            }

            // sume
            for (int i = 0; i < mt.n1len-1 + (mt.n2len-2); i++ ) {
                std::vector<ItemSelectionData> item_selection_data;
                for (auto & d : sum_ndx_list[i+1]) {
                    item_selection_data.emplace_back( ItemSelectionData{d, 0, 999 } );
                }
                int ri = (gy-3)*gx+i+1;
                if (isEasyLevel()) {
                    gridControlPtr->add_helper_data( strprintf("%i", sum[i+1]), RT(S("M03Help02"), tokens), "", item_selection_data, ri, 999 );
                } else if (isMediumLevel()) {
                    gridControlPtr->add_helper_data( strprintf("%i", sum[i+1]), ht01, "", {{ri, 0, 999 } }, ri, 999, ht01 );
                }
            }

            if (saveri>=0) {
                gridControlPtr->add_helper_data( saveRes, ht01, "", {{saveri, 0, 999 } }, saveri, 999, ht01 );
            }

            // finalna kalkulacija
            int res = 0;
            int finalres = 0;
            for (int i = 0; i < mt.n1len + (mt.n2len-2); i++ ) {
                int ri = (gy-1)*gx-1-i;
                int rri = ri;
                if (isMediumLevel()) {
                    rri = i == 0
                        ? 3*gx-1
                        : (gy-3)*gx+gx-1-i;
                } else if (i == 0) {
                    rri = 3*gx-1;
                }
                {
                    std::vector<ItemSelectionData> item_selection_data;
                    item_selection_data.emplace_back( ItemSelectionData{rri,-1, 1 } );
                    res = sum[gx-2-i] + sum[gx-1-i]/10;
                    finalres = (sum[gx-1-i]%10)*pow(10,i) + finalres;
                    std::string frstr = strprintf("%i", finalres);
                    while (frstr.length() != i+1) frstr = "0" + frstr;
                    if (isEasyLevel()) {
                        gridControlPtr->add_helper_data( frstr, RT(S("M03Help03"), tokens), "", item_selection_data, result_pos, 0 );
                    } else if (isMediumLevel()) {
                        gridControlPtr->add_helper_data( frstr, RT(S("M03Hard02"), tokens), "", item_selection_data, source_result_pos, 0 );
                    }
                }
                {
                    std::vector<ItemSelectionData> item_selection_data;
                    int respos = ri - gx - 1;
                    int frespos = respos+gx;
                    if (i == mt.n1len-1+(mt.n2len-2)) {
                        respos = (3+mt.n2len-2)*gx;
                    }
                    sum[gx - 2 - i] += sum[gx-1-i]/10;
                    item_selection_data.emplace_back( ItemSelectionData{rri,0, -1 } );
                    item_selection_data.emplace_back( ItemSelectionData{respos,0, 999 } );
                    if (isEasyLevel()) {
                        gridControlPtr->add_helper_data( strprintf("%i", sum[gx - 2 - i]), RT(S("M03Help04"), tokens), "", item_selection_data, frespos, 999, RT(S("M03Help04MD"), tokens));
                    } else if (isMediumLevel()) {
                        if (i != mt.n1len + (mt.n2len-2) - 1)
                            gridControlPtr->add_helper_data( strprintf("%i", sum[gx - 2 - i]), RT(S("M03Hard03"), tokens), "", item_selection_data, respos, 999 );
                        else
                            gridControlPtr->add_helper_data( strprintf("%i", sum[gx - 2 - i]), RT(S("M03Hard04"), tokens), "", item_selection_data, source_result_pos, 0, RT(S("M03Hard05"), tokens) );
                    }
                }
            }

            {
                std::vector<ItemSelectionData> item_selection_data;
                int respos = gx*(gy-2);
                item_selection_data.emplace_back( ItemSelectionData{respos,0, 999 } );
                if (isEasyLevel())
                    gridControlPtr->add_helper_data( strprintf("%i", mt.n1*mt.n2), RT(S("M03Help05"), tokens), "", item_selection_data, source_result_pos, 0 );
            }

        }
    }

    bool processInput(const RLInputData& input) override
    {
        if (gameFinished || (gameLink && !gameLink->can_answer()) || !gridControlPtr)
            return RLPage::processInput(input);
        if (helperMessagesListBoxPtr && (input.mousePressed || input.cancel)) {
            dismissHelperMessagesList();
            return true;
        }

        if (input.submit && gridControlPtr->get_result_draw_item()->paramsPtr->bInFocus) {
            cmdmanager.add(resultCmdPtr);
            return true;
        }
        return RLPage::processInput(input);
    }

    CMDPtr processCommands() override {
        refreshMultiplayer();
        updateGameTimer();
        if (gameResultsPtr) {
            const CMDPtr resultCommand = gameResultsPtr->processCommands();
            if (resultCommand && resultCommand->id == CMD_RESTART_GAME) {
                restartGame();
                return nullptr;
            }
            if (resultCommand && resultCommand->id == CMD_HOME) onHome();
            else if (resultCommand && resultCommand->id == CMD_FINISH_GAME && gameLink) gameLink->finish_game();
            else if (resultCommand && resultCommand->id == CMD_LEAVE_GAME && gameLink) gameLink->leave_game();
            const auto action = messageControlsBannerPtr ? messageControlsBannerPtr->processCommands() : nullptr;
            if (action && action->id == CMD_FINISH_GAME && gameLink) gameLink->finish_game();
            else if (action && action->id == CMD_LEAVE_GAME && gameLink) gameLink->leave_game();
            return nullptr;
        }

        CMDPtr cmd = messageTitleBannerPtr ? messageTitleBannerPtr->processCommands() : nullptr;
        if (cmd) {
            if (cmd->id == CmdID::CMD_HELP_LIST) {
                effectsmanager.effects.erase(helperListButtonFlipEffectId);
                RLEffectPtr effect = std::make_shared<RLFlipAndRollEffect>(
                    helperListButtonPtr->getFlipAnglePtr(),
                    helperListButtonPtr->getFlipActivePtr(),
                    1500,
                    30.0f
                );
                effectsmanager.add(helperListButtonFlipEffectId, effect, [](const std::string&) {});
                showHelperMessagesList();
                return nullptr;
            }
            return cmd;
        }

        if (mode == Mode::Practice && messageControlsBannerPtr) {
            const auto digitsSelector = messageControlsBannerPtr->getDrawItemByName("dividendDigits");
            if (digitsSelector) {
                const auto selected = digitsSelector->getInputValue();
                if (selected.size() == 1 && selected[0] >= '2' && selected[0] <= '6' &&
                    selected[0] - '0' != dividendDigits()) {
                    selectedDividendDigits = selected[0] - '0';
                    set_random_numbers(true);
                    return nullptr;
                }
            }
            const auto selector = messageControlsBannerPtr->getDrawItemByName("formulaVariant");
            if (selector) {
                const auto selected = selector->getInputValue();
                const auto variant = std::find(formula_variants.begin(), formula_variants.end(), selected);
                if (variant != formula_variants.end()) {
                    const int selectedPosition = static_cast<int>(variant - formula_variants.begin());
                    if (selectedPosition != formula_variant_position) {
                        setFormulaVariantPosition(selectedPosition);
                        return nullptr;
                    }
                }
            }
        }

        cmd = messageControlsBannerPtr ? messageControlsBannerPtr->processCommands() : nullptr;
        if (cmd) {
            if (cmd->id == CmdID::CMD_NEXT) {
                setFormulaVariantPosition(formula_variant_position + 1);
                return nullptr;
            }
            if (cmd->id == CmdID::CMD_PREVIOUS) {
                setFormulaVariantPosition(formula_variant_position - 1);
                return nullptr;
            }
        }

        if (!cmd) {
            cmd = gridControlPtr ? gridControlPtr->processCommands() : nullptr;
        }
        if (!cmd) return nullptr;

        if (cmd->id == CMD_FINISH_GAME && gameLink) {
            gameLink->finish_game();
            return nullptr;
        } else if (cmd->id == CMD_LEAVE_GAME && mode == Mode::Game) {
            if (gameLink) gameLink->leave_game();
            else onHome();
            return nullptr;
        } else if (cmd->id == CmdID::CMD_HOME) {
            onHome();
            return nullptr;
        } else if (cmd->id == CmdID::CMD_HELP_WITH_ANSWER) {
            effectsmanager.effects.erase(helpButtonFlipEffectId);
            RLEffectPtr effect = std::make_shared<RLFlipAndRollEffect>(
                helpButtonPtr->getFlipAnglePtr(),
                helpButtonPtr->getFlipActivePtr(),
                1500,
                30.0f
            );
            effectsmanager.add(helpButtonFlipEffectId, effect, [](const std::string&) {});
            gridControlPtr->show_helper_for_result();
            return nullptr;
        } else if (cmd->id == CmdID::CMD_RELOAD) {
            effectsmanager.effects.erase(reloadButtonFlipEffectId);
            RLEffectPtr effect = std::make_shared<RLFlipAndRollEffect>(
                reloadButtonPtr->getFlipAnglePtr(),
                reloadButtonPtr->getFlipActivePtr(),
                1500,
                30.0f
            );
            effectsmanager.add(reloadButtonFlipEffectId, effect, [](const std::string&) {});
            set_random_numbers(true);
            return nullptr;
        } else if (cmd->id == CmdID::CMD_SEND_RESULT) {
            if (answerPending || gameFinished || (gameLink && !gameLink->can_answer())) return nullptr;
            answerPending = true;
            if (mode == Mode::Game) recordGameAnswer();
            effectsmanager.effects.erase(resultButtonPulsateEffectId);
            RLEffectPtr effect = std::make_shared<RLPulsateEffect>(
                resultButtonPtr->getPulsateScalePtr(),
                resultButtonPtr->getPulsateActivePtr(),
                300,
                4.0f
            );
            effectsmanager.add(
                resultButtonPulsateEffectId,
                effect,
                [this](const std::string&) { showResultFeedback(); }
            );
            return nullptr;
        } else if (cmd->id == CmdID::CMD_CHANGE_LEVEL) {
            auto prevlevel = level;
            level = (level + 1) % static_cast<int>(levelNames.size());
            if (prevlevel != level)  {
                selectedDividendDigits = 0;
                resetVariantControls();
                return nullptr;
            }

            const std::string& levelName = levelNames.at(level);
            effectsmanager.effects.erase(levelButtonFlipEffectId);
            effectsmanager.add(
                levelButtonFlipEffectId,
                std::make_shared<RLFlipAndChangeEffect>(
                    levelButtonPtr->getFlipAnglePtr(),
                    levelButtonPtr->getFlipActivePtr(),
                    450,
                    [levelButton = levelButtonPtr, levelName]() {
                        levelButton->setText(levelName);
                    }
                ),
                [](const std::string&) {}
            );
            set_random_numbers(true);
            return nullptr;
        }
        return cmd;
    }

    void onEffectFinished(const std::string& ef)
    {
        /*
        if (ef == "unfoldmath2nd") {
            set_random_numbers(true);
        }
        */
    }

protected:
    bool isDivision() const { return formula.size() == 3 && formula[0] == 'D'; }

    static std::string activeVariantId(const std::string& id) {
        return !id.empty() && id[0] == 'D' ? id : id.substr(0, 5);
    }

    std::string localizationVariantId() const {
        if (formula == "D04") return formula_variant == "D040203" ? "D040003" : formula_variant;
        return isDivision() ? formula + "0203" : formula_variant;
    }

    int dividendDigits() const {
        return selectedDividendDigits == 0 ? division_default_dividend_digits(formula, level) : selectedDividendDigits;
    }

    int divisionPosition(int x, int y) const { return y * gridControlPtr->grid_x + x; }

    void buildDivisionLayout()
    {
        auto& grid = *gridControlPtr;
        grid.grid_x = formula == "D04" ? 9 : 8;
        grid.grid_y = 6;
        grid.automaticOperationSymbols = false;
        grid.marginsInsideCells = true;
        grid.bottomOverflowCells = formula == "D04" ? 0.2f : 0.0f;
        auto params = std::make_shared<RLDrawItemParams>();
        params->type = DIT_TEXT;
        params->placement = PL_HMIDDLE | PL_VMIDDLE;
        params->font_resource_name = "comicbd.ttf";
        const auto field = [&](int x, int y, bool bw, int align, int span = 1, bool result = false) {
            params->placement = align;
            auto item = grid.add_grid_draw_item(divisionPosition(x, y - 1), GBIT_NUMBER | (bw ? GBIT_BW : 0) | (result ? GBIT_EQ : 0),
                params, "", span, 1, 0, 0, 0, 0, true, result);
            if (bw) {
                if (y == 4) grid.griddrawitems.back()->offsetYCells = -0.1f;
                else if (y == 5) grid.griddrawitems.back()->offsetYCells = -0.2f;
            }
            if ((x == 0 || x == 4) && (y == 1 || y == 3)) {
                grid.griddrawitems.back()->offsetYCells = y == 1 ? 0.5f : -0.5f;
                grid.griddrawitems.back()->insetXCells = x == 4 ? 0.1f : 0.0f;
            }
            return item;
        };
        field(0, 1, false, PL_VMIDDLE | PL_HMIDDLE, 3);
        field(0, 3, false, PL_VMIDDLE | PL_HMIDDLE, 3);
        field(formula == "D04" ? 1 : 0, 6, false, PL_HMIDDLE | PL_VMIDDLE, formula == "D04" ? 6 : 7, true);
        grid.decorations = {{0.05f, 2.5f, 2.95f, 2.5f, ""}, {3.5f, 2.5f, 0, 0, "="}};
        if (formula != "D04") grid.decorations.push_back({7.5f, 2.5f, 0, 0, "="});
        if (!isExpertLevel()) {
            if (formula == "D04") {
                for (int x = 1; x < grid.grid_x; x += 2) field(x, 4, true, PL_HMIDDLE | PL_VMIDDLE);
                for (int x = 2; x < grid.grid_x; x += 2) field(x, 5, true, PL_HMIDDLE | PL_VMIDDLE);
                for (int y : {3, 4}) {
                    params->placement = PL_VMIDDLE | (y == 3 ? PL_RIGHT : PL_LEFT);
                    grid.add_grid_draw_item(divisionPosition(0, y), 0, params, "", 1, 1, 0, 0, 0, 0);
                    grid.griddrawitems.back()->offsetYCells = y == 3 ? -0.1f : -0.2f;
                    grid.griddrawitems.back()->insetXCells = 0.08f;
                }
                params->image_resource_name.clear();
            } else {
                field(4, 1, true, PL_VMIDDLE | PL_HMIDDLE, 3);
                field(4, 3, true, PL_VMIDDLE | PL_HMIDDLE, 3);
                for (int x = 1; x < grid.grid_x; x += 2) field(x, 4, true, PL_HMIDDLE | PL_VMIDDLE);
                for (int x = 0; x < grid.grid_x; x += 2) field(x, 5, true, PL_HMIDDLE | PL_VMIDDLE);
                grid.decorations.insert(grid.decorations.end(), {
                    {4.1f, 2.5f, 6.9f, 2.5f, ""},
                    {4, 1.35f, 4, 3.65f, ""}, {4, 1.35f, 4.08f, 1.35f, ""}, {4, 3.65f, 4.08f, 3.65f, ""},
                    {7, 1.35f, 7, 3.65f, ""}, {6.92f, 1.35f, 7, 1.35f, ""}, {6.92f, 3.65f, 7, 3.65f, ""},
                    {7.2f, 1.2f, 0, 0, formula, 0.22f}});
            }
        }
        if (formula == "D04") {
            // Decoration rows are converted to zero-based coordinates below.
            grid.decorations.push_back({1, 4, 1, 7.2f, "", 0.5f, 3.0f, r::DARKGRAY});
            grid.decorations.push_back({0, 6, static_cast<float>(grid.grid_x), 6, "", 0.5f, 3.0f, r::DARKGRAY});
        }
        if (formula == "D04") {
            for (auto& item : grid.griddrawitems) {
                if (item->pos / grid.grid_x == 5) item->offsetYCells = 0.2f;
                if (item->pos % grid.grid_x == 1 && item->pos / grid.grid_x >= 3)
                    item->insetXCells = 0.08f;
            }
        }
        for (auto& decoration : grid.decorations) {
            decoration.y1 -= 1;
            decoration.y2 -= 1;
        }
    }

    bool canShowAnswerHelp() const
    {
        if (isDivision()) return level < 2;
        return !isExpertLevel() && !(formula == "M03" && isHardLevel());
    }

    void buildVariantControls()
    {
        bool bPortrait = (rl_global_params.window_size.x < rl_global_params.window_size.y);

        const std::string tbs = strprintf(
            R"(<div align="center" padding="10px" bgcolor="skyblue"><img name="%s" height="5sc"/><text font="comicbd.ttf" height="5sc" bgcolor="black" padding-left="15px">%s</text></div>)",
            APP_ICON_NARROW, APP_NAME);
        titleBannerPtr = std::make_shared<RLXMLControl>(tbs);
        addControl(titleBannerPtr, RLPlacement::PL_TOP);

        std::map<std::string, std::string> tokens;
        get_tokens(tokens);

        std::string fv = localizationVariantId();
        if (formula == "M03") fv = formula+"List";

        helper_messages.clear();

        if (mode == Mode::Practice && !isExpertLevel()) {
            int pos = 1;
            std::string step = S("Step");
            while (true) {
                std::string sid = strprintf("%sHelp%02i", fv.c_str(), pos);
                std::string s = RT(S(sid),tokens);
                if (s == sid) break;
                if (s.substr(0, 4) != "TIP-") {
                    std::string message = strprintf("%s %i: %s", step.c_str(), pos, s.c_str());
                    helper_messages.push_back(message);
                }
                pos++;
            }
        }

        std::string mbs;
        if (mode == Mode::Game) {
            mbs = R"(<div align="center" padding="1sc" bgcolor="205,255,205">)" +
                game_configuration_xml(gameLink ? gameLink->snapshot().configuration : soloConfiguration) +
                game_summary_xml(currentGameStats(), true) + "</div>";
        } else {
            mbs = R"(<div align="center" padding="15px" bgcolor="205,255,205">)";
            if (!helper_messages.empty()) {
                mbs += strprintf(
                    R"(<button margin="0px" margin-right="1sc" height="4sc" icon="list.png" cmd="%i"></button>)",
                    CMD_HELP_LIST
                );
            }

            mbs += strprintf(
                R"(<text font="comicbd.ttf" height="4sc" align="center">%s</text>)",
                formula.c_str()
            );

            mbs += strprintf(
                R"(<text font="comicbd.ttf" height="4sc" align="center" margin-left="2sc" margin-right="2sc">%s</text>)",
                RT(S(localizationVariantId() + "Title"),tokens).c_str()
            );
            mbs += "</div>";
        }

        messageTitleBannerPtr = std::make_shared<RLXMLControl>(mbs);
        addControl(messageTitleBannerPtr, RLPlacement::PL_TOP);
        leaderboardPtr.reset();
        if (gameLink) {
            leaderboardPtr = std::make_shared<GameReportControl>(multiplayerStandingsXml(false));
            addControl(leaderboardPtr, RLPlacement::PL_TOP);
            lastSnapshotRevision = gameLink->snapshot().revision;
        }

        std::string rule = RT(S(localizationVariantId() + "Rule"), tokens);

        if (mode == Mode::Practice && formula != "D04" && (isEasyLevel() || isMediumLevel())) {
            const std::string& mbs3 = strprintf(
                R"(<div align="center" margin="15px" margin-top="0px" border="skyblue" padding="15px" bgcolor="255,225,225"><text font="comicbd.ttf" height="3sc" align="center">%s</text></div>)",
                rule.c_str()
            );
            messageRuleBannerPtr = std::make_shared<RLXMLControl>(mbs3);
            addControl(messageRuleBannerPtr, RLPlacement::PL_TOP);
        }

        std::string mbs4 = strprintf(R"(<div align="%s" margin="15px" margin-top="1sc" padding="5px" bgcolor="225,235,255">)",
            bPortrait ? "center" : "left");

        if (mode == Mode::Game) {
            if (gameLink) mbs4 += multiplayerActionXml();
            else mbs4 += strprintf(
                //R"(<button align="left" icon="home.png" font="comicbd.ttf" height="5sc" padding="1sc" margin="0px" margin-right="1sc" cmd="%i" border="black,3">%s</button>)",
                //CMD_LEAVE_GAME, game_xml(S("LeaveGame")).c_str());
                R"(<button align="left" icon="home.png" font="comicbd.ttf" height="5sc" padding="1sc" margin="0px" margin-right="1sc" cmd="%i" border="black,3"></button>)",
                CMD_LEAVE_GAME);
            if (canShowAnswerHelp()) {
                mbs4 += strprintf(
                    R"(<button margin="0px" padding="1sc" margin-right="1sc" height="5sc" icon="%s" font="comicbd.ttf" border="black,3" cmd="%i">%s</button>)",
                    SFILE("help", "png").c_str(),
                    CMD_HELP_WITH_ANSWER,
                    S("Help").c_str()
                );
            }
            mbs4 += strprintf(
                R"(<progress name="game" maxcount="%i" pos="%i" message="%i/%i" width="%isc" height="4sc" font="comicbd.ttf" textcolor="black"/>)",
                static_cast<int>(gameTasks.size()), static_cast<int>(currentTaskIndex + 1),
                static_cast<int>(currentTaskIndex + 1), static_cast<int>(gameTasks.size()), 40);
            mbs4 += R"(<text name="elapsed" font="comicbd.ttf" height="4sc" align="right">00:00</text>)";
        } else if (formula_variant != "M0102") {
            mbs4 += strprintf(
                R"(<button margin="0px" margin-right="1sc" padding="1sc" height="5sc" font="comicbd.ttf" border="black,3" cmd="%i"></button>)",
                CMD_CHANGE_LEVEL
            );
        }

        if (mode == Mode::Practice) {
            mbs4 += strprintf(
                R"(<button margin="0px" margin-right="1sc" padding="0.5sc" height="5sc" icon="home.png" font="comicbd.ttf" border="black,3" cmd="%i"></button>)",
                CMD_HOME
            );

            mbs4 += strprintf(
                R"(<button margin="0px" margin-right="1sc" padding="0.5sc" height="5sc" icon="reload.png" font="comicbd.ttf" border="black,3" cmd="%i"></button>)",
                CMD_RELOAD
            );

            if (canShowAnswerHelp()) {
                mbs4 += strprintf(
                    R"(<button margin="0px" padding="1sc" margin-right="1sc" height="5sc" icon="%s" font="comicbd.ttf" border="black,3" cmd="%i">%s</button>)",
                    SFILE("help", "png").c_str(),
                    CMD_HELP_WITH_ANSWER,
                    S("Help").c_str()
                );
            }
        }

        if (mode == Mode::Practice && (isDivision() || formula_variants.size() > 1)) {

            if (bPortrait) mbs4 += "<br/>";

            if (formula_variant_position > 0) {
                mbs4 += strprintf(
                    R"(<button margin="0px" icon="left.png" %s cmd="%i"></button>)",
                    !bPortrait ? "height=\"2sc\" align=\"right\"" : "height=\"3sc\" margin-top=\"1sc\"",
                    CMD_PREVIOUS
                );
            }

            if (isDivision()) {
                mbs4 += strprintf(
                    R"(<select name="dividendDigits" value="%i" font="comicbd.ttf" height="2sc" padding="0.5sc" margin-right="0.2sc" %s>)",
                    dividendDigits(), !bPortrait ? "height=\"2sc\" align=\"right\"" : "height=\"3sc\" margin-top=\"1sc\"");
                for (int digits = 2; digits <= 6; ++digits)
                    mbs4 += strprintf(R"(<option value="%i">%i %s</option>)", digits, digits, game_xml(S("Digits")).c_str());
                mbs4 += "</select>";
            }

            mbs4 += strprintf(
                R"(<select name="formulaVariant" value="%s" font="comicbd.ttf" height="2sc" padding="0.5sc" margin-left="0.2sc" margin-right="0.2sc" %s>)",
                game_xml(formula_variants[formula_variant_position]).c_str(),
                !bPortrait ? "height=\"2sc\" align=\"right\"" : isDivision() ? "height=\"3sc\" margin-top=\"1sc\" width=\"60%\"" : "height=\"3sc\" margin-top=\"1sc\""
            );

            for (std::size_t i = 0; i < formula_variants.size(); ++i) {
                const auto& id = formula_variants[i];
                const std::string titleId = (formula == "D04" ? id : isDivision() ? formula + "0203" : id.substr(0, 5)) + "Title";
                std::string label = S(titleId);
                if (label.empty()) label = SL(titleId, "HR");
                if (label.empty()) label = id;
                const auto separator = label.find(" - ");
                if (separator != std::string::npos) label = label.substr(separator + 3);
                if (formula == "M02") {
                    boost::replace_all(label, "{base}", helper_factors_list.at(i)->basestr);
                }
                if (formula == "D01" || formula == "D03") boost::replace_all(label, "{X}", id.substr(8, 1));
                mbs4 += strprintf(R"(<option value="%s">%s</option>)",
                    game_xml(id).c_str(),
                    game_xml(label).c_str());
            }
            mbs4 += "</select>";

            /*
            mbs4 += strprintf(
                R"(<text font="comicbd.ttf" height="3sc" margin-left="1sc" margin-right="1sc">(%i/%i)</text>)",
                formula_variant_position + 1,
                formula_variants.size()
            );
            */

            if (formula_variant_position + 1 < formula_variants.size()) {
                mbs4 += strprintf(
                    R"(<button margin="0px" %s icon="right.png" cmd="%i"></button>)",
                    !bPortrait ? "height=\"2sc\" align=\"right\"" : "height=\"3sc\" margin-top=\"1sc\"",
                    CMD_NEXT
                );
            }
        }
        mbs4 += "</div>";

        std::string variant = formula_variant.substr(3,2);
        auto layout = GBL_MULTIPLY_FIRST_FORMULA;
        if (formula == "M02") layout = GBL_MULTIPLY_FAST_FORMULA;
        else if (formula == "M03") layout = GBL_MULTIPLY_CROSS_FORMULA;
        else if (isDivision()) layout = formula == "D04" ? GBL_DIVISION_CROSS_FORMULA : GBL_DIVISION_FIRST_FORMULA;
        gridControlPtr = std::make_shared<RLGridBoard>(layout, variant);
        if (isDivision()) buildDivisionLayout();
        if (isMediumLevel()  && (formula == "M03")) {
            std::vector<std::string> ruleTokens;
            boost::split(ruleTokens, rule, boost::is_any_of("/"));
            for (std::string& ruleToken : ruleTokens) {
                boost::trim(ruleToken);
            }
            gridControlPtr->update_layout_for_medium_level(ruleTokens);
        } else if (isHardLevel() && (formula == "M03")) {
            gridControlPtr->update_layout_for_hard_level();
        }
        if (isExpertLevel() && !isDivision()) gridControlPtr->update_layout_for_expert_level();
        gridControlPtr->set_item_background_image("planck", "png");
        addControl(gridControlPtr, RLPlacement::PL_HMIDDLE);

        const std::string mbs5 = strprintf(R"(<div align="right" padding="5px" bgcolor="190,190,190"><text margin-bottom="1sc" font="comicbd.ttf" height="1.5sc" bgcolor="black" padding-left="5px">%s</text></div>)", APP_VERSION);
        statusBarPtr = std::make_shared<RLXMLControl>(mbs5);
        addControl(statusBarPtr, RLPlacement::PL_BOTTOM);

        messageControlsBannerPtr = std::make_shared<RLXMLControl>(mbs4);
        addControl(messageControlsBannerPtr, RLPlacement::PL_BOTTOM);

        recalcPositions();
    }

    void initializeVariantControls()
    {
        resultCmdPtr = std::make_shared<CMD>(CmdID::CMD_SEND_RESULT, S("SendResult"), "SendResult.png");
        boost::split(levelNames, S("Level"), boost::is_any_of("|"));
        if (levelNames.empty()) {
            throw std::runtime_error("Level localization must define at least one level.");
        }
        if (level >= static_cast<int>(levelNames.size())) {
            level = 0;
        }

        set_random_numbers();

        helperListButtonPtr = messageTitleBannerPtr->getDrawItemByCommand(CMD_HELP_LIST);
        if (!helper_messages.empty()) {
            if (!helperListButtonPtr) {
                throw std::runtime_error("Helper list button is missing from the message title banner.");
            }
            helperListButtonFlipEffectId = "flip-helper-list-button-" +
                                           std::to_string(reinterpret_cast<std::uintptr_t>(helperListButtonPtr.get()));
        } else {
            helperListButtonFlipEffectId.clear();
        }

        helpButtonPtr.reset();
        helpButtonFlipEffectId.clear();
        if (canShowAnswerHelp()) {
            helpButtonPtr = messageControlsBannerPtr->getDrawItemByCommand(CMD_HELP_WITH_ANSWER);
            if (!helpButtonPtr) {
                throw std::runtime_error("Help button is missing from the message controls banner.");
            }
            helpButtonFlipEffectId = "flip-help-button-" +
                                      std::to_string(reinterpret_cast<std::uintptr_t>(helpButtonPtr.get()));
        }

        reloadButtonPtr = messageControlsBannerPtr->getDrawItemByCommand(CMD_RELOAD);
        if (mode == Mode::Practice && !reloadButtonPtr) {
            throw std::runtime_error("Reload button is missing from the message controls banner.");
        }
        if (reloadButtonPtr) {
            reloadButtonFlipEffectId = "flip-reload-button-" +
                                        std::to_string(reinterpret_cast<std::uintptr_t>(reloadButtonPtr.get()));
        }

        resultButtonPtr = gridControlPtr->addButton(isDivision() ? divisionPosition(formula == "D04" ? 7 : 6, 5) : gridControlPtr->grid_x*gridControlPtr->grid_y-2, "SendResult.png", "comicbd.ttf", "", resultCmdPtr, PL_RIGHT | PL_VMIDDLE, 2, 3, {31, 128, 31, 0x50}, isDivision() ? "0px" : "3sc", "0px");
        if (isDivision()) {
            gridControlPtr->griddrawitems.back()->fillCellHeight = true;
            if (formula == "D04") gridControlPtr->griddrawitems.back()->offsetYCells = 0.2f;
            resultButtonPtr->paramsPtr->margin_screen_dimensions[0] = "2sc";
            resultButtonPtr->paramsPtr->margin_screen_dimensions[2] = "1sc";
            resultButtonPtr->paramsPtr->margin_screen_dimensions[3] = "1sc";
            RLDrawItem::refreshResponsiveSpacing(*resultButtonPtr->paramsPtr);
        }
        resultButtonParams = *resultButtonPtr->paramsPtr;
        resultButtonPulsateEffectId = "pulsate-result-button-" +
                                      std::to_string(reinterpret_cast<std::uintptr_t>(resultButtonPtr.get()));
        resultFeedbackPulsateEffectId = "pulsate-result-feedback-" +
                                        std::to_string(reinterpret_cast<std::uintptr_t>(resultButtonPtr.get()));

        levelButtonPtr = messageControlsBannerPtr->getDrawItemByCommand(CMD_CHANGE_LEVEL);
        if (levelButtonPtr) {
            levelButtonPtr->setText(levelNames.at(level));
            levelButtonFlipEffectId = "flip-level-button-" +
                                      std::to_string(reinterpret_cast<std::uintptr_t>(levelButtonPtr.get()));
            //throw std::runtime_error("Level button is missing from the message controls banner.");
        }

        if (mode == Mode::Game) updateGameTitle();

        recalcPositions();
        startEntranceEffects();
    }

    bool setFormulaVariantPosition(int newPosition)
    {
        if (newPosition < 0 ||
            newPosition >= static_cast<int>(formula_variants.size())) {
            return false;
        }

        formula_variant_position = newPosition;
        formula_variant = activeVariantId(formula_variants[formula_variant_position]);
        resetVariantControls();
        return true;
    }

    std::string buildHelperMessagesListText() const
    {
        std::string text;
        for (const std::string& message : helper_messages) {
            if (!text.empty()) text += "\n";
            text += message;
        }
        return text;
    }

    void showHelperMessagesList()
    {
        const std::string text = buildHelperMessagesListText();
        if (helperMessagesListBoxPtr) {
            helperMessagesListBoxPtr->setText(text);
            return;
        }

        helperMessagesListBoxPtr = addMessageBox(
            text,
            position.width * 0.1f,
            position.height * 0.1f,
            position.width * 0.8f,
            0.0f,
            RLMessageBoxTailPosition::Left,
            "3sc"
        );
        helperMessagesListBoxPtr->setConsumeTap(true);
    }

    void dismissHelperMessagesList()
    {
        if (!helperMessagesListBoxPtr) return;

        auto& messageBoxes = controls[RLPlacement::PL_TOP | RLPlacement::PL_OVERLAPPED];
        messageBoxes.erase(
            std::remove(messageBoxes.begin(), messageBoxes.end(), helperMessagesListBoxPtr),
            messageBoxes.end()
        );
        control_positions.erase(helperMessagesListBoxPtr);
        helperMessagesListBoxPtr.reset();
        bRecalcPositions = true;
    }

    void resetVariantControls()
    {
        clearOutgoingXmlControls();
        captureOutgoingXmlControls();
        clearVariantEffects();
        dismissHelperMessagesList();
        if (gridControlPtr) gridControlPtr->clear_grid_helper_messages();
        controls.clear();
        control_positions.clear();
        buildVariantControls();
        initializeVariantControls();
        addOutgoingXmlControls();
    }

    void clearVariantEffects()
    {
        effectsmanager.effects.erase(formula + "-unfoldtitle2nd");
        effectsmanager.effects.erase(formula + "-unfoldmessagetitle2nd");
        effectsmanager.effects.erase(formula + "-unfoldmessagerule2nd");
        effectsmanager.effects.erase(formula + "-unfoldmessagecontrols2nd");
        effectsmanager.effects.erase(formula + "-unfoldmath2nd");
        effectsmanager.effects.erase(formula + "-unfoldstatus2nd");
        effectsmanager.effects.erase(helperListButtonFlipEffectId);
        effectsmanager.effects.erase(helpButtonFlipEffectId);
        effectsmanager.effects.erase(reloadButtonFlipEffectId);
        effectsmanager.effects.erase(resultButtonPulsateEffectId);
        effectsmanager.effects.erase(resultFeedbackPulsateEffectId);
        effectsmanager.effects.erase(levelButtonFlipEffectId);
    }

    bool isExpertLevel() const
    {
        return level == 3;
    }

    bool isHardLevel() const
    {
        return level == 2;
    }

    bool isMediumLevel()
    {
        return level == 1;
    }

    bool isEasyLevel()
    {
        return level == 0;
    }

    void captureOutgoingXmlControls()
    {
        captureOutgoingXmlControl(titleBannerPtr, RLPlacement::PL_TOP, 1180);
        captureOutgoingXmlControl(messageTitleBannerPtr, RLPlacement::PL_TOP, 790);
        if (messageRuleBannerPtr)captureOutgoingXmlControl(messageRuleBannerPtr, RLPlacement::PL_TOP, 290);
        captureOutgoingXmlControl(messageControlsBannerPtr, RLPlacement::PL_TOP, 290);
        captureOutgoingXmlControl(statusBarPtr, RLPlacement::PL_BOTTOM, 490);
    }

    void captureOutgoingXmlControl(
        const RLXMLControlPtr& control,
        int placement,
        int durationMs
    )
    {
        if (!control || !control->drawRectPtr) return;

        const auto position = control_positions.find(control);
        if (position == control_positions.end()) return;

        outgoingXmlControls.push_back({
            control,
            placement,
            position->second,
            durationMs
        });
    }

    void addOutgoingXmlControls()
    {
        ++outgoingXmlTransitionId;

        for (std::size_t i = 0; i < outgoingXmlControls.size(); ++i) {
            OutgoingXmlControl& outgoing = outgoingXmlControls[i];
            controls[outgoing.placement].push_back(outgoing.control);
            control_positions[outgoing.control] = outgoing.position;

            outgoing.effectId = formula + "-fold-xml-" +
                                std::to_string(outgoingXmlTransitionId) + "-" +
                                std::to_string(i);
            RLEffectPtr effect = std::make_shared<RLEffect>(ACCELERATED);
            effect->foldTop(outgoing.control->drawRectPtr, outgoing.durationMs);
            effectsmanager.add(
                outgoing.effectId,
                effect,
                [this, control = outgoing.control](const std::string&) {
                    removeOutgoingXmlControl(control);
                }
            );
        }
    }

    void removeOutgoingXmlControl(const RLXMLControlPtr& control)
    {
        const auto outgoing = std::find_if(
            outgoingXmlControls.begin(),
            outgoingXmlControls.end(),
            [&control](const OutgoingXmlControl& item) {
                return item.control == control;
            }
        );
        if (outgoing == outgoingXmlControls.end()) return;

        auto& controlGroup = controls[outgoing->placement];
        controlGroup.erase(
            std::remove_if(
                controlGroup.begin(),
                controlGroup.end(),
                [&control](const RLBaseControlPtr& item) {
                    return item == control;
                }
            ),
            controlGroup.end()
        );
        control_positions.erase(control);
        outgoingXmlControls.erase(outgoing);
    }

    void clearOutgoingXmlControls()
    {
        for (const OutgoingXmlControl& outgoing : outgoingXmlControls) {
            effectsmanager.effects.erase(outgoing.effectId);

            auto& controlGroup = controls[outgoing.placement];
            controlGroup.erase(
                std::remove_if(
                    controlGroup.begin(),
                    controlGroup.end(),
                    [&outgoing](const RLBaseControlPtr& item) {
                        return item == outgoing.control;
                    }
                ),
                controlGroup.end()
            );
            control_positions.erase(outgoing.control);
        }
        outgoingXmlControls.clear();
    }

    void startEntranceEffects()
    {
        startUnfoldEffect("unfoldtitle2nd", titleBannerPtr->drawRectPtr, 1180);
        startUnfoldEffect("unfoldmessagetitle2nd", messageTitleBannerPtr->drawRectPtr, 990);
        if (messageRuleBannerPtr) startUnfoldEffect("unfoldmessagerule2nd", messageRuleBannerPtr->drawRectPtr, 990);
        startUnfoldEffect("unfoldmessagecontrols2nd", messageControlsBannerPtr->drawRectPtr, 990);
        startUnfoldEffect("unfoldmath2nd", gridControlPtr->drawRectPtr, 990);
        startUnfoldEffect("unfoldstatus2nd", statusBarPtr->drawRectPtr, 990);
    }

    void startUnfoldEffect(
        const std::string& effectId,
        const RectanglePtr& drawRectPtr,
        int durationMs
    )
    {
        RLEffectPtr effect = std::make_shared<RLEffect>(ACCELERATED);
        effect->unfoldTop(drawRectPtr, durationMs);
        effectsmanager.add(
            formula + "-" + effectId,
            effect,
            [this, effectId](const std::string&) {
                onEffectFinished(effectId);
            }
        );
    }

    void showResultFeedback()
    {
        if (gameFinished || (gameLink && !gameLink->can_answer() && gameLink->snapshot().phase != GamePhase::Playing)) return;
        const bool isResultCorrect = gridControlPtr->is_result_correct();
        *resultButtonPtr->paramsPtr = resultButtonParams;
        resultButtonPtr->paramsPtr->type = DIT_IMAGE;
        resultButtonPtr->paramsPtr->image_resource_name =
            isResultCorrect ? "thick.png" : "x.png";
        resultButtonPtr->paramsPtr->cmdPtr.reset();
        resultButtonPtr->paramsPtr->bgcolor = std::make_shared<r::Color>(r::WHITE);
        resultButtonPtr->paramsPtr->border_thickness = 0;

        effectsmanager.effects.erase(resultFeedbackPulsateEffectId);
        RLEffectChainPtr effectChain = std::make_shared<RLEffectChain>();
        effectChain->add(std::make_shared<RLPulsateEffect>(
            resultButtonPtr->getPulsateScalePtr(),
            resultButtonPtr->getPulsateActivePtr(),
            2000,
            25.0f
        ));
        if (!isResultCorrect) {
            const RLDrawItemPtr resultItem = gridControlPtr->get_result_draw_item();
            effectChain->add(std::make_shared<RLPulsateEffect>(
                resultItem->getPulsateScalePtr(),
                resultItem->getPulsateActivePtr(),
                600,
                6.0f
            ));
        }
        effectsmanager.addChain(
            resultFeedbackPulsateEffectId,
            effectChain,
            [this, isResultCorrect](const std::string&) {
                if (gameFinished || (gameLink && gameLink->snapshot().phase != GamePhase::Playing)) return;
                *resultButtonPtr->paramsPtr = resultButtonParams;
                if (mode == Mode::Game) {
                    advanceGame();
                } else {
                    answerPending = false;
                    if (isResultCorrect) set_random_numbers(true);
                }
                if (resultButtonPtr) resultButtonPtr->bRedraw = true;
            }
        );
    }

    using VariantStats = GameStats;

    void prepareGameRound()
    {
        currentTaskIndex = 0;
        correctAnswers = incorrectAnswers = score = 0;
        variantStats.clear();
        answerPending = gameFinished = false;
        multiplayerWaiting = multiplayerFinal = leaveNavigationRequested = waitingForLeave = false;
        lastSnapshotRevision = 0;
        displayedSession = gameLink ? gameLink->snapshot().session : soloSession;
        lastDisplayedSecond = -1;
        level = gameTasks.front().level;
        formula = gameTasks.front().formula;
        formula_variant = activeVariantId(gameTasks.front().formula_variant);
        formula_variant_position = gameTasks.front().helper_factor_index;
        formula_variants = {gameTasks.front().formula_variant};
        gameStartedAt = taskStartedAt = std::chrono::steady_clock::now();
    }

    void beginGameRound(std::vector<MathTask> tasks)
    {
        clearOutgoingXmlControls();
        clearVariantEffects();
        dismissHelperMessagesList();
        controls.clear();
        control_positions.clear();
        gameResultsPtr.reset();
        gameTitleBannerPtr.reset();
        gridControlPtr.reset();
        leaderboardPtr.reset();
        gameTasks = std::move(tasks);
        prepareGameRound();
        buildVariantControls();
        initializeVariantControls();
    }

    void restartGame()
    {
        if (mode != Mode::Game || !gameFinished) return;
        if (gameLink) {
            if (!multiplayerFinal || !gameLink->is_host()) return;
            if (!gameLink->restart_game()) {
                addMessageBox(gameLink->game_error(), position.width * 0.1f,
                    position.height * 0.15f, position.width * 0.8f);
                return;
            }
            beginGameRound(gameLink->snapshot().tasks);
        } else {
            auto tasks = regenerate_game_tasks(gameTasks);
            if (tasks.empty()) {
                addMessageBox("Nije moguće generirati zadatke za novu igru.", position.width * 0.1f,
                    position.height * 0.15f, position.width * 0.8f);
                return;
            }
            soloSession = game_session_id();
            beginGameRound(std::move(tasks));
        }
    }

    std::string restartButtonXml(int height) const
    {
        return strprintf(
            R"(<button font="comicbd.ttf" icon="reload.png" cmd="%i" height="%isc" padding="1sc" margin="2sc">%s</button>)",
            CMD_RESTART_GAME, height, game_xml(S("RestartGame")).c_str());
    }

    GameStats currentGameStats() const
    {
        GameStats stats;
        for (const auto& variant : variantStats) stats.merge(variant.second);
        return stats;
    }

    void addResultsChrome(const std::string& caption)
    {
        addControl(titleBannerPtr, RLPlacement::PL_TOP);
        gameTitleBannerPtr = std::make_shared<GameReportControl>(strprintf(
            R"(<div align="center" padding="15px" bgcolor="205,255,205"><text name="resultsTitle" font="comicbd.ttf" height="4sc">%s</text></div>)",
            game_xml(caption).c_str()));
        addControl(gameTitleBannerPtr, RLPlacement::PL_TOP);
        addControl(statusBarPtr, RLPlacement::PL_BOTTOM);
        messageTitleBannerPtr.reset();
        messageControlsBannerPtr.reset();
    }

    void updateGameTimer()
    {
        if (mode != Mode::Game || gameFinished || !messageControlsBannerPtr) return;
        const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - gameStartedAt).count();
        if (elapsed == lastDisplayedSecond) return;
        lastDisplayedSecond = elapsed;
        messageControlsBannerPtr->set_text(
            "elapsed", strprintf("%02i:%02i", static_cast<int>(elapsed / 60),
                                  static_cast<int>(elapsed % 60)));
    }

    void updateGameTitle()
    {
        if (!messageTitleBannerPtr || mode != Mode::Game) return;
        messageTitleBannerPtr->set_text("correct", std::to_string(correctAnswers));
        messageTitleBannerPtr->set_text("incorrect", std::to_string(incorrectAnswers));
        messageTitleBannerPtr->set_text("score", std::to_string(score));
        messageTitleBannerPtr->set_text("totalTime", game_time(currentGameStats().totalSeconds));
        const int displayPosition = gameFinished
            ? static_cast<int>(gameTasks.size())
            : static_cast<int>(currentTaskIndex + 1);
        if (!messageControlsBannerPtr) return;
        messageControlsBannerPtr->set_progress(
            "game", displayPosition,
            strprintf("%i/%i", displayPosition, static_cast<int>(gameTasks.size())));
    }

    std::string multiplayerActionXml() const
    {
        if (!gameLink || gameLink->is_leaving()) return {};
        return strprintf(
            R"(<button align="left" icon="home.png" font="comicbd.ttf" height="5sc" padding="1sc" margin-right="1sc" cmd="%i" border="black,3">%s</button>)",
            gameLink->is_host() ? CMD_FINISH_GAME : CMD_LEAVE_GAME,
            //game_xml(S(gameLink->is_host() ? "FinishGame" : "LeaveGame")).c_str());
            game_xml("").c_str());
    }

    std::string multiplayerStandingsXml(bool all, bool wrapped = true) const
    {
        const auto& state = gameLink->snapshot();
        const auto self = state.players.find(gameLink->user_id());
        const auto selfId = self == state.players.end() ? std::string{} :
            state.teams ? self->second.team : self->second.id;
        const auto xml = game_standings_xml(state, selfId, all);
        return wrapped ? R"(<div align="center" bgcolor="239,239,255">)" + xml + "</div>" : xml;
    }

    void renderMultiplayerScreen(bool final)
    {
        const auto scroll = gameResultsPtr ? gameResultsPtr->getScrollPos() : r::Vector2{};
        clearOutgoingXmlControls();
        clearVariantEffects();
        dismissHelperMessagesList();
        controls.clear();
        control_positions.clear();
        gridControlPtr.reset();
        leaderboardPtr.reset();
        gameFinished = true;
        multiplayerWaiting = !final;
        multiplayerFinal = final;
        const auto& state = gameLink->snapshot();
        lastSnapshotRevision = state.revision;
        addResultsChrome(S(final ? "GameResults" : gameLink->is_leaving() ? "LeavingGame" :
                state.phase == GamePhase::Stopping ? "GameStopping" : "WaitingForPlayers"));

        std::string xml = R"(<div align="center" vscrollbar="true" padding="1sc" bgcolor="239,239,255">)";
        if (state.connectionLost) xml += strprintf(
            R"(<text height="3sc" bgcolor="255,225,225">%s</text><br/>)", game_xml(S("GameConnectionLost")).c_str());
        if (final && !state.connectionLost) {
            const auto self = state.players.find(gameLink->user_id());
            const auto selfId = self == state.players.end() ? std::string{} :
                state.teams ? self->second.team : self->second.id;
            xml += game_configuration_xml(state.configuration) +
                game_high_scores_xml(state.highScores, state.teams, state.session, selfId);
        } else xml += multiplayerStandingsXml(final, false);
        if (final) {
            const auto standings = game_standings(state);
            for (const auto& entry : standings) {
                xml += game_variant_xml(entry);
                if (state.teams) for (const auto& item : state.players) {
                    if (item.second.team == entry.id) xml += game_variant_xml(item.second);
                }
            }
            if (gameLink->is_host() && !state.connectionLost) xml += restartButtonXml(10);
            xml += strprintf(R"(<button font="comicbd.ttf" icon="home.png" cmd="%i" height="10sc" padding="1sc" margin="2sc">%s</button>)",
                CMD_HOME, game_xml(S("ReturnToMenu")).c_str());
        } else {
            xml += game_roster_xml(state, gameLink->user_id(), currentTaskIndex >= gameTasks.size() ||
                (answerPending && currentTaskIndex + 1 == gameTasks.size()));
            messageControlsBannerPtr = std::make_shared<GameReportControl>(
                R"(<div align="left" padding="1sc" bgcolor="225,235,255">)" + multiplayerActionXml() + "</div>");
            addControl(messageControlsBannerPtr, RLPlacement::PL_BOTTOM);
        }
        xml += "</div>";
        gameResultsPtr = std::make_shared<GameReportControl>(xml);
        gameResultsPtr->setAutoScroll(false, true);
        addControl(gameResultsPtr, RLPlacement::PL_HMIDDLE);
        recalcPositions();
        gameResultsPtr->setScrollPos(scroll);
    }

    void refreshMultiplayer()
    {
        if (!gameLink) return;
        if (gameLink->is_leaving() && gameLink->leave_complete()) {
            if (!leaveNavigationRequested) { leaveNavigationRequested = true; onHome(); }
            return;
        }
        const auto& state = gameLink->snapshot();
        if (state.phase == GamePhase::Playing && state.session != displayedSession) {
            beginGameRound(state.tasks);
            return;
        }
        if (state.phase == GamePhase::Finished) {
            if (!multiplayerFinal) renderMultiplayerScreen(true);
            return;
        }
        if (gameLink->is_leaving() || state.phase == GamePhase::Stopping || gameFinished) {
            if (!multiplayerWaiting || lastSnapshotRevision != state.revision ||
                (gameLink->is_leaving() && !waitingForLeave)) {
                waitingForLeave = gameLink->is_leaving();
                renderMultiplayerScreen(false);
            }
            return;
        }
        if (state.revision != lastSnapshotRevision && leaderboardPtr) {
            removeControl(leaderboardPtr, RLPlacement::PL_TOP);
            leaderboardPtr = std::make_shared<GameReportControl>(multiplayerStandingsXml(false));
            addControl(leaderboardPtr, RLPlacement::PL_TOP);
            lastSnapshotRevision = state.revision;
            recalcPositions();
        }
    }

    void recordGameAnswer()
    {
        const bool correct = gridControlPtr->is_result_correct();
        const auto now = std::chrono::steady_clock::now();
        const double seconds = std::chrono::duration<double>(now - taskStartedAt).count();
        VariantStats& stats = variantStats[gameTasks[currentTaskIndex].formula_variant];
        stats.add(correct, seconds);
        if (gameLink) gameLink->submit_answer(currentTaskIndex, correct, seconds);
        if (correct) {
            ++correctAnswers;
            score += game_answer_score(correct, seconds);
        } else {
            ++incorrectAnswers;
        }
        updateGameTitle();
    }

    void advanceGame()
    {
        if (gameFinished || (gameLink && gameLink->snapshot().phase != GamePhase::Playing)) return;
        answerPending = false;
        if (++currentTaskIndex >= gameTasks.size()) {
            finishGame();
            return;
        }

        const MathTask& next = gameTasks[currentTaskIndex];
        const bool requiresLayoutChange = next.formula != formula ||
            activeVariantId(next.formula_variant) != formula_variant ||
            next.level != level ||
            (next.formula == "M02" && next.helper_factor_index != formula_variant_position);
        formula = next.formula;
        formula_variant = activeVariantId(next.formula_variant);
        formula_variant_position = next.helper_factor_index;
        level = next.level;
        taskStartedAt = std::chrono::steady_clock::now();

        if (requiresLayoutChange) {
            formula_variants = {next.formula_variant};
            resetVariantControls();
        } else {
            set_random_numbers(true);
            updateGameTitle();
        }
    }

    void finishGame()
    {
        if (gameFinished) return;
        gameFinished = true;
        if (gameLink) {
            renderMultiplayerScreen(false);
            return;
        }
        updateGameTitle();
        clearOutgoingXmlControls();
        clearVariantEffects();
        dismissHelperMessagesList();
        controls.clear();
        control_positions.clear();

        gridControlPtr.reset();
        addResultsChrome(S("GameResults"));

        std::string report = R"(<div align="center" vscrollbar="true" padding="20px" bgcolor="239,239,255">)";
        GamePlayerStats entry;
        entry.id = "solo";
        entry.name = soloNickname;
        entry.stats = currentGameStats();
        entry.variants = variantStats;
        GameSnapshot result;
        result.session = soloSession;
        result.configuration = soloConfiguration;
        result.phase = GamePhase::Finished;
        result.players.emplace(entry.id, entry);
        const auto highScores = GameHighScoresStore(netlink).record(result);
        report += game_configuration_xml(soloConfiguration) +
            game_high_scores_xml(highScores, false, soloSession, entry.id);
        report += game_variant_xml(entry);
        report += restartButtonXml(5);
        report += strprintf(
            R"(<button font="comicbd.ttf" icon="home.png" cmd="%i" height="5sc" padding="1sc" margin="2sc">%s</button></div>)",
            CMD_HOME, game_xml(S("ReturnToMenu")).c_str());
        gameResultsPtr = std::make_shared<GameReportControl>(report);
        gameResultsPtr->setAutoScroll(false, true);
        addControl(gameResultsPtr, RLPlacement::PL_HMIDDLE);
        recalcPositions();
    }

    GameConfigurationIdentity soloConfiguration;
    std::string soloNickname;
    std::string soloSession;
    std::string displayedSession;
    RLXMLControlPtr titleBannerPtr;
    RLXMLControlPtr gameTitleBannerPtr;
    RLXMLControlPtr messageTitleBannerPtr;
    RLXMLControlPtr messageRuleBannerPtr;
    RLXMLControlPtr messageControlsBannerPtr;
    RLMessageBoxPtr helperMessagesListBoxPtr;
    RLGridBoardPtr gridControlPtr;
    RLXMLControlPtr statusBarPtr;
    RLXMLControlPtr gameResultsPtr;

    CMDPtr resultCmdPtr;

    RLDrawItemPtr helperListButtonPtr;
    RLDrawItemPtr helpButtonPtr;
    RLDrawItemPtr reloadButtonPtr;
    RLDrawItemPtr resultButtonPtr;
    RLDrawItemPtr levelButtonPtr;

    RLDrawItemParams resultButtonParams;

    std::string helperListButtonFlipEffectId;
    std::string helpButtonFlipEffectId;
    std::string reloadButtonFlipEffectId;
    std::string resultButtonPulsateEffectId;
    std::string resultFeedbackPulsateEffectId;
    std::string levelButtonFlipEffectId;

    struct OutgoingXmlControl {
        RLXMLControlPtr control;
        int placement;
        r::Rectangle position;
        int durationMs;
        std::string effectId;
    };
    std::vector<OutgoingXmlControl> outgoingXmlControls;
    int outgoingXmlTransitionId = 0;

    std::string formula;
    std::string formula_variant;
    std::function<void()> onHome;
    int formula_variant_position = 0;
    int level = 0;
    int selectedDividendDigits = 0;
    std::vector<std::string> formula_variants;
    std::vector<std::string> helper_messages;
    std::vector<std::string> levelNames;
    std::vector<std::shared_ptr<helper_factors>> helper_factors_list;

    GameNetLink* gameLink = nullptr;
    RLXMLControlPtr leaderboardPtr;
    std::uint64_t lastSnapshotRevision = 0;
    bool multiplayerWaiting = false;
    bool multiplayerFinal = false;
    bool leaveNavigationRequested = false;
    bool waitingForLeave = false;

    Mode mode = Mode::Practice;
    std::vector<MathTask> gameTasks;
    std::size_t currentTaskIndex = 0;
    std::chrono::steady_clock::time_point gameStartedAt{};
    std::chrono::steady_clock::time_point taskStartedAt{};
    long long lastDisplayedSecond = -1;
    int correctAnswers = 0;
    int incorrectAnswers = 0;
    int score = 0;
    bool answerPending = false;
    bool gameFinished = false;
    std::map<std::string, VariantStats> variantStats;
};
