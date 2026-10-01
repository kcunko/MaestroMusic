//
// Created by kresi on 17.1.2026..
//

#pragma once

// ****************************************************************
// množenje dvoznamenkastih brojeva sa dvoznamenkastim

#include <algorithm>
#include <cstdint>
#include <random>
#include <string>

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

class PageMathTemplate : public RLPage {
public:

    PageMathTemplate(const std::string& formula, r::Rectangle position) : RLPage(formula, position) {

        this->formula = formula;
        if (formula == "M03") {
            formula_variants = { "M0322", "M0332", "M0342", "M0352", "M0333","M0343" };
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
        formula_variant = formula_variants[formula_variant_position].substr(0,5);
        buildVariantControls();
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
        if (formula == "M02") {
            auto hfPtr = helper_factors_list.at(formula_variant_position);
            tokens["{base}"] = hfPtr->basestr;
            tokens["{factor}"] = hfPtr->factorstr;
        }
    }

    void set_random_numbers(bool animateChanges = false)
    {
        static std::mt19937 randomEngine(std::random_device{}());
        static std::uniform_int_distribution<int> plusminus(0, 1);
        static std::uniform_int_distribution<int> nonZeroDigit(1, 9);

        if (formula_variant == "M0102") {
            int n1 = nonZeroDigit(randomEngine);
            int n2 = 10 - n1;
            int s1 = n1*n2;
            int z3 = nonZeroDigit(randomEngine);
            n1 += 10*z3;
            n2 += 10*z3;
            gridControlPtr->clear_grid_helper_messages();
            gridControlPtr->reset_helper_data();
            gridControlPtr->set_values(
                0,
                std::to_string(n1),
                8,
                std::to_string(n2),
                18,
                std::to_string(n1*n2),
                animateChanges
            );
            gridControlPtr->add_helper_data(
                strprintf("%02i", s1),
                S("M0102Help01"),
                "",
                0, 8, 18,
                1, 1,
                1, 1,
                999);
            gridControlPtr->add_helper_data(
                std::to_string(n1*n2),
                S("M0102Help02"),
                "",
                0, 8, 18,
                0,1,
                0,1,
                0
                );
        } else if (formula_variant == "M0103") {
            int maxo;
            if (level == 0) maxo = 14;
            else if (level == 1) maxo = 50;
            else maxo = 99;
            std::uniform_int_distribution<int> nonZero2Num(10, maxo);
            int n1 = nonZeroDigit(randomEngine);
            int n2 = 10 - n1;
            int s1 = n1*n2;
            int z3 = nonZero2Num(randomEngine);
            n1 += 10*z3;
            n2 += 10*z3;
            gridControlPtr->clear_grid_helper_messages();
            gridControlPtr->reset_helper_data();
            gridControlPtr->set_values(
                0,
                std::to_string(n1),
                8,
                std::to_string(n2),
                18,
                std::to_string(n1*n2),
                animateChanges
            );
            gridControlPtr->add_helper_data(
                strprintf("%02i", s1),
                S("M0103Help01"),
                "",
                0, 8,18,
                2, 1,
                2, 1,
                999);
            gridControlPtr->add_helper_data(
                std::to_string(n1*n2),
                S("M0103Help02"),
                "",
                0, 8, 18,
                0,2,
                0,2,
                0
            );
            gridControlPtr->add_helper_data(
                std::to_string(n1*n2),
                S("M0103Help03"),
                "",
                0, 8, 18,
                0,2,
                0,2,
                0
            );
            gridControlPtr->add_helper_data(
                std::to_string(n1*n2),
                S("M0103Help04"),
                "",
                0, 8, 18,
                0,2,
                0,2,
                0
                );
        } else if (formula_variant.substr(0, 5) == "M0202") {
            std::shared_ptr<helper_factors> hfPtr = helper_factors_list[formula_variant_position];
            int maxo;
            if (level == 0) maxo = 9;
            else if (level == 1) maxo = 15;
            else maxo = 25;
            std::uniform_int_distribution<int> nonZeroDigit(1, maxo);
            int f1, f2; f1 = 1; f2 = 1;
            if (plusminus(randomEngine)>0) f1 = -1;
            if (plusminus(randomEngine)>0) f2 = -1;
            int n1 = hfPtr->base - nonZeroDigit(randomEngine) * f1;
            int n2 = hfPtr->base - nonZeroDigit(randomEngine) * f2;
            int res1 = n1 - hfPtr->base;
            int res2 = n2 - hfPtr->base;
            int res3 = res1*res2;
            int res4 = n1+res2;
            int res = n1*n2;

            gridControlPtr->clear_grid_helper_messages();
            gridControlPtr->reset_helper_data();
            gridControlPtr->set_values(
                0,
                std::to_string(n1),
                8,
                std::to_string(n2),
                25,
                std::to_string(n1*n2),
                animateChanges
            );

            std::map<std::string, std::string> tokens;
            get_tokens(tokens);

            gridControlPtr->add_helper_data(
                strprintf("%i", res1),
                RT(S("M0202Help01"), tokens),
                "",
                0, 0, 6,
                0,10,
                0,10,
                999
                );
            gridControlPtr->add_helper_data(
                strprintf("%i", res2),
                RT(S("M0202Help02"), tokens),
                "",
                8, 8, 14,
                0,10,
                0,10,
                999
                );
            gridControlPtr->add_helper_data(
                strprintf("%i", res3),
                S("M0202Help03"),
                "",
                6, 14, 22,
                0,10,
                0,10,
                999
                );
            gridControlPtr->add_helper_data(
                strprintf("%i", res4),
                S("M0202Help04"),
                "",
                0, 14, 16,
                0,10,
                0,10,
                999
                );
            gridControlPtr->add_helper_data(
                strprintf("%i", res4),
                S("M0202Help04"),
                "",
                6, 8, 16,
                0,10,
                0,10,
                999
                );
            gridControlPtr->add_helper_data(
                strprintf("%i", res),
                RT(S("M0202Help05"), tokens),
                "",
                16, 22, 25,
                0,5,
                0,5,
                999
                );
        } else if (formula_variant == "M0322") {
            int maxo;
            if (level == 0) maxo = 19;
            else if (level == 1) maxo = 50;
            else maxo = 99;
            std::uniform_int_distribution<int> randNum(10, maxo);
            int n1 = randNum(randomEngine);
            int a = trunc(n1/10);
            int b = n1%10;
            int n2 = randNum(randomEngine);
            int x = trunc(n2/10);
            int y = n2%10;
            gridControlPtr->clear_grid_helper_messages();
            gridControlPtr->reset_helper_data();
            gridControlPtr->set_values(
                0,
                std::to_string(n1),
                8,
                std::to_string(n2),
                40,
                std::to_string(n1*n2),
                animateChanges
            );

            std::map<std::string, std::string> tokens;
            get_tokens(tokens);

            // Prvu znamenku prvog broja pomnoži sa prvom znamenkom drugog broja i umnožak stavi u kućicu
            gridControlPtr->add_helper_data(
                strprintf("%i", a*x),
                RT(S("M03Help01"), tokens),
                "",
                0, 8, 16,
                0,1,
                0,1,
                999
                );

            // Prvu znamenku prvog broja pomnoži sa drugom znamenkom drugog broja i umnožak stavi u kućicu
            gridControlPtr->add_helper_data(
                strprintf("%i", a*y),
                RT(S("M03Help02"), tokens),
                "",
                0, 8, 18,
                0,1,
                1,1,
                999
                );

            // Drugu znamenku prvog broja pomnoži sa prvom znamenkom drugog broja i umnožak stavi u kućicu
            gridControlPtr->add_helper_data(
                strprintf("%i", b*x),
                RT(S("M03Help03"), tokens),
                "",
                0, 8, 20,
                1,1,
                0,1,
                999
                );

            // Drugu znamenku prvog broja pomnoži sa drugom znamenkom drugog broja i umnožak stavi u kućicu
            gridControlPtr->add_helper_data(
                strprintf("%i", b*y),
                RT(S("M03Help04"), tokens),
                "",
                0, 8, 22,
                1,1,
                1,1,
                999
                );

            // Zbroji drugi i treći umnožak i zbroj stavi u kućicu
            gridControlPtr->add_helper_data(
                strprintf("%i", (a*y + b*x)),
                RT(S("M03Help05"), tokens),
                "",
                18, 20, 26,
                0,2,
                0,2,
                999
                );

            // Zadnju znamenku stavi na desnu stranu rezultata
            gridControlPtr->add_helper_data(
                strprintf("%i", ((b*y)%10)),
                RT(S("M03Help06"), tokens),
                "",
                22, 22, 40,
                -1,1,
                -1,1,
                999
                );

            int v = (a*y + b*x)+trunc(b*y/10);
            // Ostale znamenke pribroji broju lijevo
            gridControlPtr->add_helper_data(
                strprintf("%i", v),
                RT(S("M03Help07"), tokens),
                "",
                22, 26, 34,
                0,-1,
                0,999,
                999,
                RT(S("M03Help07MD"), tokens)
                );

            // Zadnju znamenku stavi na desnu stranu rezultata

            int res = (v%10)*10 + (b*y)%10;
            gridControlPtr->add_helper_data(
                strprintf("%02i", res),
                RT(S("M03Help06"), tokens),
                "",
                34, 34, 40,
                -1,1,
                -1,1,
                0
                );

            v = a*x+trunc(v/10);
            //  Ostale znamenke pribroji broju lijevo
            gridControlPtr->add_helper_data(
                strprintf("%i", v),
                RT(S("M03Help07"), tokens),
                "",
                16, 34, 32,
                0,999,
                0,-1,
                999,
                RT(S("M03Help07MD"), tokens)
                );

            // Prepiši broj na lijevu stranu rezultata
            gridControlPtr->add_helper_data(
                strprintf("%i", a*x),
                RT(S("M03Help08"), tokens),
                "",
                32, 32, 40,
                0,999,
                0,999,
                0
                );

        }
    }

    bool processInput(const RLInputData& input) override
    {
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
        CMDPtr cmd = messageTitleBannerPtr->processCommands();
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

        cmd = messageControlsBannerPtr->processCommands();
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
            cmd = gridControlPtr->processCommands();
        }
        if (!cmd) return nullptr;

        if (cmd->id == CmdID::CMD_HELP_WITH_ANSWER) {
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
            level = (level + 1) % static_cast<int>(levelNames.size());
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
    void buildVariantControls()
    {
        const std::string& tbs = strprintf(
            R"(<div align="center" padding="10px" bgcolor="skyblue"><img name="%s" height="5sc"/><text font="comicbd.ttf" height="5sc" bgcolor="black" padding-left="15px">%s %s</text></div>)",
            APP_ICON, APP_NAME, APP_VERSION
            );
        titleBannerPtr = std::make_shared<RLXMLControl>(tbs);
        addControl(titleBannerPtr, RLPlacement::PL_TOP);

        std::map<std::string, std::string> tokens;
        get_tokens(tokens);

        helper_messages.clear();
        int pos = 1;
        std::string step = S("Step");
        while (true) {
            std::string sid = strprintf("%sHelp%02i", formula_variant.c_str(), pos);
            std::string s = RT(S(sid),tokens);
            if (s == sid) break;
            if (s.substr(0, 4) != "TIP-") {
                std::string message = strprintf("%s %i: %s", step.c_str(), pos, s.c_str());
                helper_messages.push_back(message);
            }
            pos++;
        }

        std::string mbs = R"(<div align="center" padding="15px" bgcolor="205,255,205">)";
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
            RT(S(strprintf("%sTitle", formula_variant.c_str())),tokens).c_str()
        );

        mbs += "</div>";

        messageTitleBannerPtr = std::make_shared<RLXMLControl>(mbs);
        addControl(messageTitleBannerPtr, RLPlacement::PL_TOP);

        std::string rule = S(strprintf("%sRule", formula_variant.c_str()));

        if (rule.length() > 10) {
            const std::string& mbs3 = strprintf(
                R"(<div align="center" margin="15px" margin-top="0px" border="skyblue" padding="15px" bgcolor="255,225,225"><text font="comicbd.ttf" height="3sc" align="center">%s</text></div>)",
                RT(rule,tokens).c_str()
            );
            messageRuleBannerPtr = std::make_shared<RLXMLControl>(mbs3);
            addControl(messageRuleBannerPtr, RLPlacement::PL_TOP);
        }

        std::string mbs4 = R"(<div align="center" margin="15px" margin-top="1sc" padding="5px" bgcolor="225,235,255">)";

        if (formula_variant != "M0102") {
            mbs4 += strprintf(
                R"(<button margin="0px" margin-right="1sc" padding="1sc" height="5sc" font="comicbd.ttf" border="black,3" cmd="%i"></button>)",
                CMD_CHANGE_LEVEL
            );
        }

        mbs4 += strprintf(
            R"(<button margin="0px" margin-right="1sc" padding="0.5sc" height="5sc" icon="reload.png" font="comicbd.ttf" border="black,3" cmd="%i"></button>)",
            CMD_RELOAD
        );

        mbs4 += strprintf(
            R"(<button margin="0px" padding="1sc" margin-right="1sc" height="5sc" icon="%s" font="comicbd.ttf" border="black,3" cmd="%i">%s</button>)",
            SFILE("help", "png").c_str(),
            CMD_HELP_WITH_ANSWER,
            S("Help").c_str()
        );

        if (formula_variants.size() > 1) {
            if (formula_variant_position > 0) {
                mbs4 += strprintf(
                    R"(<button margin="0px" height="2sc" align="right" icon="left.png" cmd="%i"></button>)",
                    CMD_PREVIOUS
                );
            }

            mbs4 += strprintf(
                R"(<text font="comicbd.ttf" height="3sc" margin-left="1sc" margin-right="1sc" align="right">(%i/%i)</text>)",
                formula_variant_position + 1,
                formula_variants.size()
            );

            if (formula_variant_position + 1 < formula_variants.size()) {
                mbs4 += strprintf(
                    R"(<button margin="0px" height="2sc" align="right" icon="right.png" cmd="%i"></button>)",
                    CMD_NEXT
                );
            }
        }
        mbs4 += "</div>";

        auto layout = GBL_MULTIPLY;
        if (formula == "M02") layout = GBL_FAST_FORMULA;
        else if (formula == "M03") layout = GBL_CROSS_FORMULA_2_2;
        gridControlPtr = std::make_shared<RLGridBoard>(layout);
        gridControlPtr->set_item_background_image("planck", "png");
        addControl(gridControlPtr, RLPlacement::PL_HMIDDLE);

        const std::string& mbs5 = strprintf(R"(<div align="center" padding="15px" bgcolor="190,190,190"></div>)");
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

        helpButtonPtr = messageControlsBannerPtr->getDrawItemByCommand(CMD_HELP_WITH_ANSWER);
        if (!helpButtonPtr) {
            throw std::runtime_error("Help button is missing from the message controls banner.");
        }
        helpButtonFlipEffectId = "flip-help-button-" +
                                  std::to_string(reinterpret_cast<std::uintptr_t>(helpButtonPtr.get()));

        reloadButtonPtr = messageControlsBannerPtr->getDrawItemByCommand(CMD_RELOAD);
        if (!reloadButtonPtr) {
            throw std::runtime_error("Reload button is missing from the message controls banner.");
        }
        reloadButtonFlipEffectId = "flip-reload-button-" +
                                    std::to_string(reinterpret_cast<std::uintptr_t>(reloadButtonPtr.get()));

        resultButtonPtr = gridControlPtr->addButton(gridControlPtr->grid_x*gridControlPtr->grid_y-2, "SendResult.png", "comicbd.ttf", "", resultCmdPtr, PL_RIGHT | PL_VMIDDLE, 2, 3, {31, 128, 31, 0x50}, "3sc", "0px");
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
        formula_variant = formula_variants[formula_variant_position].substr(0, 5);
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
                *resultButtonPtr->paramsPtr = resultButtonParams;
                if (isResultCorrect) {
                    set_random_numbers(true);
                }
                resultButtonPtr->bRedraw = true;
            }
        );
    }

    RLXMLControlPtr titleBannerPtr;
    RLXMLControlPtr messageTitleBannerPtr;
    RLXMLControlPtr messageRuleBannerPtr;
    RLXMLControlPtr messageControlsBannerPtr;
    RLMessageBoxPtr helperMessagesListBoxPtr;
    RLGridBoardPtr gridControlPtr;
    RLXMLControlPtr statusBarPtr;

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
    int formula_variant_position = 0;
    int level = 0;
    std::vector<std::string> formula_variants;
    std::vector<std::string> helper_messages;
    std::vector<std::string> levelNames;
    std::vector<std::shared_ptr<helper_factors>> helper_factors_list;
};
