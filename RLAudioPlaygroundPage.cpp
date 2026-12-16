#include "RLAudioPlaygroundPage.h"

#include "AudioMonitor.h"
#include "RLAudioInCrontrol.h"
#include "RLEffect.h"
#include "SysParams.h"

#include <boost/property_tree/detail/xml_parser_utils.hpp>
#include <filesystem>
#include <map>
#include <utility>

namespace {

constexpr r::Color pageBackground{10, 17, 29, 255};
enum ToolbarCommand { Back = 100, LowerTempo, RaiseTempo, SwitchLayout };

std::string xmlText(const std::string& value)
{
    return boost::property_tree::xml_parser::encode_char_entities(value);
}

int historySetting()
{
    syssettings.setDefault(sysparams::audioHistoryKey, sysparams::defaultAudioHistorySeconds);
    const int value = syssettings.getInt(sysparams::audioHistoryKey);
    return value >= 1 && value <= 60 ? value : sysparams::defaultAudioHistorySeconds;
}

int tempoSetting()
{
    syssettings.setDefault(sysparams::audioTempoKey, sysparams::defaultAudioTempo);
    const int tempo = syssettings.getInt(sysparams::audioTempoKey);
    return tempo >= sysparams::minimumAudioTempo && tempo <= sysparams::maximumAudioTempo
        ? tempo : sysparams::defaultAudioTempo;
}

class AudioInputList : public RLBaseControl {
public:
    using Controls = std::map<std::string, std::shared_ptr<RLAudioInCrontrol>>;

    AudioInputList()
    {
        paramsPtr = std::make_shared<RLDrawItemParams>();
        *paramsPtr->bgcolor = pageBackground;
    }

    ~AudioInputList() override
    {
        if (drawTexture.id) r::UnloadRenderTexture(drawTexture);
    }

    std::shared_ptr<RLAudioInCrontrol> findCard(const std::string& id) const
    {
        const auto row = rows.find(id);
        return row != rows.end() ? row->second.card : nullptr;
    }

    void update(const Controls& next, std::string message)
    {
        const bool changed = next.size() != activeCount || std::any_of(next.begin(), next.end(), [&](const auto& entry) {
            const auto row = rows.find(entry.first);
            return row == rows.end() || !row->second.active;
        });
        if (changed) {
            for (auto& [id, row] : rows) {
                row.startShare = share(row);
                row.active = false;
            }
            for (const auto& [id, card] : next) {
                auto& row = rows[id];
                row.card = card;
                row.active = true;
            }
            for (auto& [id, row] : rows) {
                if (!row.active) row.card->cancelScrollGesture();
            }
            activeCount = next.size();
            targetShare = activeCount ? 1.0f / activeCount : 0.0f;
            *layoutProgress = {};
            layoutEffect.move(layoutProgress, r::Vector2{1, 0}, layoutDurationMs);
            layoutEffect.step();
            bRefreshDrawTexture = true;
        }
        if (emptyMessage != message) {
            emptyMessage = std::move(message);
            bRefreshDrawTexture = true;
        }
    }

    r::Vector2 setDimensions(r::Vector2 size, bool, bool) override
    {
        drawSize = {std::max(0.0f, std::floor(size.x)), std::max(0.0f, std::floor(size.y))};
        const auto scale = [](const char* sc) {
            return RLDrawItem::parse_dimensions(sc, nullptr, RLScreenScaleAxis::Height);
        };
        horizontalInset = std::min(std::floor(scale("0.8sc")), std::floor(drawSize.x / 2));
        separatorHeight = std::round(scale("0.12sc"));
        targetSize = drawSize;
        layoutCards();
        bRefreshDrawTexture = true;
        return drawSize;
    }

    bool preDraw(r::Vector2 offset) override
    {
        if (layoutEffect.translation) {
            if (layoutEffect.step()) {
                layoutEffect.translation.reset();
                for (auto row = rows.begin(); row != rows.end();) {
                    if (row->second.active) ++row;
                    else row = rows.erase(row);
                }
            }
            layoutCards();
            bRefreshDrawTexture = true;
        }
        for (const auto& [id, row] : rows) {
            const auto& bounds = row.bounds;
            if (bounds.height > 0 && row.card->preDraw({offset.x + bounds.x, offset.y + bounds.y})) {
                bRefreshDrawTexture = true;
            }
        }
        if (!bRefreshDrawTexture) return false;
        render_target();
        bRefreshDrawTexture = false;
        return true;
    }

    CMDPtr processCommands() override { return nullptr; }

    bool preDrawOverlay(r::Vector2 offset) override
    {
        return forVisibleCards(offset, [](Row& row, r::Vector2 position) {
            return row.card->preDrawOverlay(position);
        });
    }

    void drawOverlay(r::Vector2 offset) override
    {
        forVisibleCards(offset, [](Row& row, r::Vector2 position) {
            row.card->drawOverlay(position);
            return false;
        });
    }

    bool processOverlayGesture(gestureDataPtr gesture, r::Vector2 offset) override
    {
        return forVisibleCards(offset, [&](Row& row, r::Vector2 position) {
            return row.card->processOverlayGesture(gesture, position);
        });
    }

    bool processOverlayMouseWheel(float delta, r::Vector2 mouse, r::Vector2 offset) override
    {
        return forVisibleCards(offset, [&](Row& row, r::Vector2 position) {
            return row.card->processOverlayMouseWheel(delta, mouse, position);
        });
    }

    bool processOverlayInput(const RLInputData& input) override
    {
        return forVisibleCards({}, [&](Row& row, r::Vector2) {
            return row.card->processOverlayInput(input);
        });
    }

    bool hasScrollCapture() const override
    {
        return std::any_of(rows.begin(), rows.end(), [](const auto& entry) {
            return entry.second.active && entry.second.card->hasScrollCapture();
        });
    }

    void cancelScrollGesture() override
    {
        for (auto& entry : rows) entry.second.card->cancelScrollGesture();
        RLBaseControl::cancelScrollGesture();
    }

private:
    struct Row {
        std::shared_ptr<RLAudioInCrontrol> card;
        r::Rectangle bounds{};
        float startShare = 0;
        bool active = false;
    };

    template<typename Action>
    bool forVisibleCards(r::Vector2 offset, Action action)
    {
        bool result = false;
        for (auto& entry : rows) {
            auto& row = entry.second;
            if (row.active && row.bounds.height > 0) {
                result |= action(row, {offset.x + row.bounds.x, offset.y + row.bounds.y});
            }
        }
        return result;
    }

    float share(const Row& row) const
    {
        const float target = row.active ? targetShare : 0.0f;
        return row.startShare + (target - row.startShare) * layoutProgress->x;
    }

    void layoutCards()
    {
        const float width = drawSize.x - 2 * horizontalInset;
        double filled = 0;
        float top = 0;
        for (auto& [id, row] : rows) {
            filled += share(row);
            // Round shared edges so fractional heights cannot leave gaps or overlaps.
            const float bottom = std::min(drawSize.y, static_cast<float>(std::round(filled * drawSize.y)));
            row.bounds = {horizontalInset, top, width, bottom - top};
            row.card->setDimensions({width, row.bounds.height}, false, false);
            top = bottom;
        }
    }

    bool processContentGesture(gestureDataPtr gesture, r::Vector2 offset) override
    {
        if (!gesture || gesture->g != r::GESTURE_TAP) return false;
        for (const auto& [id, row] : rows) {
            if (!row.active || row.bounds.width <= 0 || row.bounds.height <= 0) continue;
            auto bounds = row.bounds;
            bounds.x += offset.x;
            bounds.y += offset.y;
            if (r::CheckCollisionPointRec(gesture->touchpos, bounds)) {
                return row.card->processGesture(gesture, {bounds.x, bounds.y});
            }
        }
        return false;
    }

    void render_target() override
    {
        if (drawTexture.texture.width != drawSize.x || drawTexture.texture.height != drawSize.y) {
            if (drawTexture.id) r::UnloadRenderTexture(drawTexture);
            drawTexture = {};
            if (drawSize.x > 0 && drawSize.y > 0) {
                drawTexture = r::LoadRenderTexture(static_cast<int>(drawSize.x), static_cast<int>(drawSize.y));
            }
            drawRectPtr = std::make_shared<r::Rectangle>(r::Rectangle{0, 0, drawSize.x, -drawSize.y});
        }
        if (!drawTexture.id) return;

        r::BeginTextureMode(drawTexture);
        r::ClearBackground(pageBackground);
        if (rows.empty()) {
            const float size = RLDrawItem::parse_dimensions("2.7sc", nullptr, RLScreenScaleAxis::Height);
            const auto fitting = assetmanager.fitText("arial.ttf", emptyMessage, size, drawSize.x * 0.94f, drawSize.y, 1);
            r::DrawTextEx(fitting.font, emptyMessage.c_str(), {(drawSize.x - fitting.measured.x) / 2,
                (drawSize.y - fitting.measured.y) / 2}, static_cast<float>(fitting.size), 1, r::LIGHTGRAY);
        }
        for (const auto& [id, row] : rows) {
            const auto& bounds = row.bounds;
            if (bounds.height <= 0) continue;
            row.card->draw(bounds.x, bounds.y);
            if (bounds.y > 0) {
                r::DrawRectangleRec({bounds.x, bounds.y, bounds.width, std::min(bounds.height, separatorHeight)},
                    pageBackground);
            }
        }
        r::EndTextureMode();
    }

    static constexpr int layoutDurationMs = 280;
    std::map<std::string, Row> rows;
    std::string emptyMessage;
    std::size_t activeCount = 0;
    float targetShare = 0;
    float horizontalInset = 0;
    float separatorHeight = 0;
    Vector2Ptr layoutProgress = std::make_shared<r::Vector2>(r::Vector2{1, 0});
    RLEffect layoutEffect{EASE_IN_OUT};
};

} // namespace

struct RLAudioPlaygroundPage::Content {
    using OutputState = audio::MonitorSnapshot::OutputState;

    explicit Content(std::function<void()> goBack)
        : goBack(std::move(goBack)),
          toolbar(std::make_shared<RLXMLControl>("<div/>")),
          outputPicker(std::make_shared<RLXMLControl>("<div/>"))
    {
        updateToolbar();
        updateOutputPicker();
    }

    ~Content()
    {
        toolbar->releaseRenderResources();
        outputPicker->releaseRenderResources();
    }

    void updateToolbar()
    {
        const auto label = [](const char* token) { return xmlText(S(token)); };
        toolbar->setXML(strprintf(
            R"(<div align="center" bgcolor="25,38,58" textcolor="white" padding="0.45sc"><button icon="home.png" icon-height="3.3sc" height="4.3sc" margin-right="1sc" cmd="%d"/><text align="center" font="arialbd.ttf" height="2.55sc" margin-right="2sc">%s</text><button font="arialbd.ttf" height="3.9sc" bgcolor="55,76,108" textcolor="white" padding="0.6sc" cmd="%d">%s</button><text font="arialbd.ttf" height="2.35sc" margin-left="0.7sc" margin-right="0.7sc">%d %s</text><button font="arialbd.ttf" height="3.9sc" bgcolor="55,76,108" textcolor="white" padding="0.6sc" cmd="%d">%s</button><button icon="%s" icon-height="3.3sc" height="4.3sc" margin-left="1.3sc" font="arialbd.ttf" font-size="1.9sc" textcolor="white" cmd="%d">%s</button></div>)",
            Back, label("Playground").c_str(), LowerTempo, label("AudioTempoDown").c_str(),
            tempo, label("AudioBpm").c_str(), RaiseTempo, label("AudioTempoUp").c_str(),
            split ? "overlapping-charts.png" : "stacked-charts.png", SwitchLayout,
            label(split ? "AudioOverlapGraphs" : "AudioSplitGraphs").c_str()));
    }

    void updateOutputPicker()
    {
        std::string options = "<option value=\"\">AudioSelectOutput</option>";
        bool selectedAvailable = false;
        for (const auto& device : outputs) {
            options += "<option value=\"" + xmlText(device.id) + "\">" + xmlText(device.name) + "</option>";
            selectedAvailable |= device.id == outputId;
        }
        if (!selectedAvailable && !outputId.empty()) {
            options += "<option value=\"" + xmlText(outputId) + "\">AudioOutputUnavailable</option>";
        }
        const auto status = outputState == OutputState::Unavailable && selectedAvailable
            ? xmlText(S("AudioOutputUnavailable")) : "";
        outputPicker->setXML(strprintf(
            R"(<div align="center" bgcolor="18,29,47" textcolor="white" padding="0.55sc"><text font="arialbd.ttf" height="2.1sc" margin-right="0.9sc">%s</text><select name="output" value="%s" arrow-icon="down-chevron.png" font="arial.ttf" width="47%%" height="3.3sc" padding="0.4sc" bgcolor="40,59,86" textcolor="white">%s</select><text font="arial.ttf" height="1.8sc" margin-left="0.7sc">%s</text></div>)",
            xmlText(S("AudioMonitorOutput")).c_str(), xmlText(outputId).c_str(), options.c_str(), status.c_str()));
    }

    void setMonitoring(const std::string& id, bool enabled)
    {
        monitoring[id] = enabled;
        monitor.setMonitoring(id, enabled);
    }

    void updateInputs(const std::shared_ptr<const audio::MonitorSnapshot>& snapshot)
    {
        AudioInputList::Controls cards;
        for (const auto& stream : snapshot->inputs) {
            const auto& id = stream.device.id;
            const auto score = scoreFor(id);
            auto card = inputList->findCard(id);
            if (!card) {
                card = std::make_shared<RLAudioInCrontrol>(stream.device.name,
                    [this, id](bool enabled) { setMonitoring(id, enabled); }, score, engraver);
            }
            score->setTempo(tempo, stream.sampleFrame);
            const auto state = monitoring.find(id);
            card->update(std::shared_ptr<const audio::InputAnalysis>(snapshot, &stream.analysis),
                split, state == monitoring.end() || state->second, tempo, historySeconds);
            cards.emplace(id, std::move(card));
        }
        inputList->update(cards, S(snapshot->captureAvailable ? "AudioWaitingForSignal" : "AudioNoInputs"));
    }

    std::shared_ptr<audio::LiveScore> scoreFor(const std::string& id)
    {
        auto& score = scores[id];
        if (!score) {
            score = std::make_shared<audio::LiveScore>();
            score->setTempo(tempo, 0);
        }
        return score;
    }

    int historySeconds = historySetting();
    int tempo = tempoSetting();
    bool split = false;
    std::string outputId = syssettings.getStr(sysparams::audioOutputKey);
    OutputState outputState = OutputState::Unselected;
    audio::AudioMonitor monitor{historySeconds, outputId};
    std::shared_ptr<audio::ScoreEngraver> engraver = std::make_shared<audio::ScoreEngraver>(
        (std::filesystem::path(getexepath()).parent_path() / "verovio-data").string());
    std::function<void()> goBack;
    std::shared_ptr<RLXMLControl> toolbar;
    std::shared_ptr<RLXMLControl> outputPicker;
    std::shared_ptr<AudioInputList> inputList = std::make_shared<AudioInputList>();
    std::vector<audio::AudioDevice> outputs;
    std::map<std::string, bool> monitoring;
    std::map<std::string, std::shared_ptr<audio::LiveScore>> scores;
    std::vector<audio::InputNoteEvent> noteEvents;
};

RLAudioPlaygroundPage::RLAudioPlaygroundPage(r::Rectangle position, std::function<void()> goBack)
    : RLPage("AudioPlayground", position, true, pageBackground),
      content(std::make_unique<Content>(std::move(goBack)))
{
    addControl(content->toolbar, PL_TOP);
    addControl(content->outputPicker, PL_TOP);
    addControl(content->inputList, PL_HMIDDLE | PL_VMIDDLE);
    recalcPositions();
}

RLAudioPlaygroundPage::~RLAudioPlaygroundPage() = default;

CMDPtr RLAudioPlaygroundPage::processCommands()
{
    if (const auto command = content->toolbar->processCommands()) {
        if (command->id == Back) {
            content->goBack();
            return nullptr;
        }
        if (command->id == SwitchLayout) {
            content->split = !content->split;
        } else if (command->id == LowerTempo || command->id == RaiseTempo) {
            const int change = command->id == LowerTempo ? -1 : 1;
            content->tempo = std::clamp(content->tempo + change,
                sysparams::minimumAudioTempo, sysparams::maximumAudioTempo);
            syssettings.set(sysparams::audioTempoKey, content->tempo);
        }
        content->updateToolbar();
        bRecalcPositions = true;
    }
    if (const auto output = content->outputPicker->getDrawItemByName("output")) {
        const auto selected = output->getInputValue();
        if (selected != content->outputId) {
            content->outputId = selected;
            syssettings.set(sysparams::audioOutputKey, selected);
            content->monitor.selectOutput(selected);
        }
    }

    const auto snapshot = content->monitor.readNotation(content->noteEvents);
    for (const auto& entry : content->noteEvents) content->scoreFor(entry.deviceId)->apply(entry.note);
    if (content->outputs != snapshot->outputs || content->outputState != snapshot->outputState) {
        content->outputs = snapshot->outputs;
        content->outputState = snapshot->outputState;
        content->updateOutputPicker();
        bRecalcPositions = true;
    }
    content->updateInputs(snapshot);
    return nullptr;
}
