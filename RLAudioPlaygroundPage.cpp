#include "RLAudioPlaygroundPage.h"
#include "BasicPitch.h"

#include "AudioMonitor.h"
#include "LocalDate.h"
#include "PitchFilters.h"
#include "RLAudioInCrontrol.h"
#include "RLCenteredXMLDialog.h"
#include "RLStreamLayout.h"
#include "RLVideoStream.h"
#include "SysParams.h"

#include <boost/property_tree/detail/xml_parser_utils.hpp>
#include <cmath>
#include <charconv>
#include <filesystem>
#include <iomanip>
#include <locale>
#include <limits>
#include <sstream>
#include <set>

namespace {

constexpr r::Color pageBackground{10, 17, 29, 255};
enum PlaygroundCommand { Back = 100, SwitchLayout, ToggleSettings, BpmUp, BpmDown, PitchUp, PitchDown };
enum FilterCommand { FilterDone = 300, FilterNew, FilterNext, FilterSave, FilterRetry, FilterRow = 400 };
enum class FilterStep { Catalog, Low, High, Name, Progress, Failed };
constexpr int filterPlacement = RLPlacement::PL_TOP | RLPlacement::PL_OVERLAPPED;
using AudioAction = audio::AudioMonitor::Action;
using Button = RLStreamActions::Button;

std::string xmlText(const std::string& value)
{
    return boost::property_tree::xml_parser::encode_char_entities(value);
}

audio::MonitorPitchMasks monitorMasks(const audio::PitchFilters& filters)
{
    audio::MonitorPitchMasks masks;
    for (const auto& [id, selected] : filters.channels) {
        if (id.rfind("input:", 0) == 0) masks.inputs.emplace(id.substr(6), filters.mask(id));
        if (id.rfind("recording:", 0) == 0) masks.recordings.emplace(id.substr(10), filters.mask(id));
    }
    return masks;
}

Button statusButton(const char* icon, const char* label, bool active)
{
    return {icon, label, active, true, true};
}

class PitchFilterDialog : public RLCenteredXMLDialog {
public:
    PitchFilterDialog() : RLCenteredXMLDialog("<div/>", 0, 0,
        RLDrawItem::parse_dimensions("72sc", nullptr, RLScreenScaleAxis::Width), 0)
    {
        setCommandClosePredicate([](const auto&) { return false; });
        const auto frame = getMessageParams();
        *frame->bgcolor = {22, 37, 56, 255};
        frame->border_color = {72, 103, 134, 255};
    }

    ~PitchFilterDialog() override
    {
        getXMLControl()->releaseRenderResources();
        if (drawTexture.id) r::UnloadRenderTexture(drawTexture);
    }

    void updateTuner(std::shared_ptr<const audio::InputAnalysis> input, bool show)
    {
        showTuner = show;
        bNeedsRender |= tuner.update(std::move(input), true);
    }

    bool preDraw(r::Vector2 offset) override
    {
        if (showTuner) bNeedsRender |= tuner.advance();
        return RLCenteredXMLDialog::preDraw(offset);
    }

    bool processMouseWheel(float delta, r::Vector2 point, r::Vector2 offset) override
    {
        if (showTuner && r::CheckCollisionPointRec(point, getContentScreenBounds(offset)) &&
                tuner.scroll(delta, point, getXMLControl()->namedItemBounds("tuner", getContentScreenOffset(offset)))) {
            bNeedsRender = true;
            return true;
        }
        return RLCenteredXMLDialog::processMouseWheel(delta, point, offset);
    }

    bool processInput(const RLInputData& input) override
    {
        if (input.cancel) {
            dismissed = true;
            return true;
        }
        return RLCenteredXMLDialog::processInput(input);
    }

    bool dismissed = false;

protected:
    void drawAdditionalContent(r::Vector2 origin) override
    {
        if (showTuner) tuner.draw(getXMLControl()->namedItemBounds("tuner", origin));
    }

private:
    RLAnalogTuner tuner;
    bool showTuner = false;
};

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

int inferenceIntervalSetting()
{
    syssettings.setDefault(sysparams::audioInferenceIntervalKey, sysparams::defaultAudioInferenceIntervalMs);
    return syssettings.getInt(sysparams::audioInferenceIntervalKey);
}

template<class Value>
bool parseNumber(std::string text, Value& result)
{
    boost::algorithm::trim(text);
    std::replace(text.begin(), text.end(), ',', '.');
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    return (input >> std::noskipws >> result) && input.eof();
}

std::string pitchText(double pitch)
{
    std::ostringstream text;
    text.imbue(std::locale::classic());
    text << std::setprecision(15) << pitch;
    return text.str();
}

double pitchSetting()
{
    double value;
    return parseNumber(syssettings.getStr(sysparams::audioPitchKey), value) && std::isfinite(value) && value > 0
        ? value : 440.0;
}

Button fullButton(bool full)
{
    return {full ? "inward-corners.png" : "outward-corners.png",
        full ? "StreamExitFullscreen" : "StreamFullscreen", full};
}

std::string recordingTitle(const audio::Recording& recording)
{
    auto title = recording.sourceName + " / " + S("AudioRecording");
    std::int64_t created = 0;
    const auto* start = recording.id.data();
    const auto* end = start + std::min(recording.id.size(), recording.id.find('-'));
    if (const auto parsed = std::from_chars(start, end, created);
        parsed.ec == std::errc{} && parsed.ptr == end && created > 0) {
        title += " " + LocalDate::format(static_cast<std::time_t>(created / 1000), "%Y-%m-%d %H:%M:%S");
    }
    return title;
}

struct Preference {
    std::string id;
    std::string name;
    bool hidden = false;
    bool pinned = false;
};

std::vector<Preference> layoutSetting()
{
    std::istringstream input(syssettings.getStr(sysparams::streamLayoutKey));
    std::vector<Preference> result;
    int version;
    if (!(input >> version) || version != 1) return result;
    Preference row;
    while (input >> std::quoted(row.id) >> std::quoted(row.name) >> row.hidden >> row.pinned) {
        if (!row.id.empty() && std::none_of(result.begin(), result.end(), [&](const auto& entry) {
                return entry.id == row.id;
            })) result.push_back(row);
    }
    return result;
}

class PlaygroundSettings : public RLXMLControl {
public:
    using RLXMLControl::RLXMLControl;
    std::function<void(bool, bool)> finishEdit;

    void clearFocus()
    {
        focusItem(nullptr);
    }

    bool processInput(const RLInputData& input) override
    {
        const auto editing = focusedTuningInput();
        if (editing && (input.submit || input.cancel)) {
            finishEdit(!input.cancel, true);
            return true;
        }
        const bool handled = RLXMLControl::processInput(input);
        if (editing && input.tab) finishEdit(true, false);
        return handled;
    }

protected:
    bool processContentGesture(gestureDataPtr gesture, r::Vector2 offset) override
    {
        const auto editing = focusedTuningInput();
        if (editing && gesture && gesture->g == r::GESTURE_TAP) {
            for (const auto& item : getInputDrawItems()) {
                if (item != editing && r::CheckCollisionPointRec(gesture->touchpos, itemBounds(item, offset))) {
                    finishEdit(true, true);
                    break;
                }
            }
        }
        return RLXMLControl::processContentGesture(gesture, offset);
    }

private:
    RLDrawItemPtr focusedTuningInput() const
    {
        for (const char* name : {"bpm", "pitch"}) {
            const auto item = getDrawItemByName(name);
            if (item && item->paramsPtr->bInFocus) return item;
        }
        return nullptr;
    }
};

} // namespace

struct RLAudioPlaygroundPage::Content {
    using OutputState = audio::MonitorSnapshot::OutputState;
    using Error = audio::MonitorSnapshot::Error;

    explicit Content(RLAudioPlaygroundPage& page, std::function<void()> goBack)
        : page(page), goBack(std::move(goBack)),
          toolbar(std::make_shared<RLXMLControl>("<div/>")),
          settingsBar(std::make_shared<PlaygroundSettings>("<div/>")),
          panel(std::make_shared<RLStreamLayout>(toolbar, settingsBar,
              [this](const std::string& id) { hide(id, false); },
              [this](const auto& id, const auto& anchor, bool before) { reorder(id, anchor, before); },
              pageBackground))
    {
        for (auto& pref : preferences) if (pref.id.rfind("video:", 0) == 0) pref.hidden = true;
        settingsBar->finishEdit = [this](bool commit, bool blur) { finishEdit(commit, blur); };
        panel->onLeaveFooter = [this] { if (settingsOpen) finishEdit(true, true); };
        panel->setFooterVisible(settingsOpen);
        updateToolbar();
        buildSettingsBar();
        updateOutputs();
    }

    ~Content()
    {
        for (auto& entry : videoCards) entry.second->updateDevice(nullptr, false, historySeconds);
        cameras.shutdown();
        toolbar->releaseRenderResources();
        settingsBar->releaseRenderResources();
    }

    void updateToolbar()
    {
        toolbar->setXML(strprintf(
            R"(<div bgcolor="25,38,58" textcolor="white" padding="0.675sc">
                <button icon="home.png" icon-height="4.95sc" height="6.45sc" margin-right="1sc" cmd="%d"/>
                <text font="arialbd.ttf" height="2.55sc" margin-right="1sc">%s</text>
                <button align="right" icon="%s" icon-height="4.95sc" height="6.45sc" margin-right="0.7sc" cmd="%d"/>
                <button align="right" icon="settings.png" icon-height="4.95sc" height="6.45sc"
                    padding-left="0.4sc" padding-right="0.4sc" bgcolor="%s" cmd="%d"/>
            </div>)",
            Back, xmlText(S("Playground")).c_str(), split ? "overlapping-charts.png" : "stacked-charts.png",
            SwitchLayout, settingsOpen ? "55,79,113" : "40,59,86", ToggleSettings));
        panel->measureChrome();
    }

    void buildSettingsBar()
    {
        const auto tuningInput = [](const char* name, const std::string& value, const char* width,
                                    int increase, int decrease) {
            return strprintf(
                R"(<td align="center" width="%s">
                    <input name="%s" value="%s" width="100%%" height="4sc" font="arial.ttf" font-size="2.15sc"
                        padding="0.25sc" padding-top="0.925sc" padding-bottom="0.925sc" bgcolor="40,59,86"/>
                </td><td align="center" width="3.5scavg" bgcolor="49,71,102">
                    <button icon="down-chevron.png" flip-icon-y="true" icon-height="1.6sc" height="2sc"
                        padding-left="1scavg" padding-top="0.2sc" padding-bottom="0.2sc" width="100%%"
                        bgcolor="49,71,102" cmd="%d"/>
                    <br height="0"/>
                    <button icon="down-chevron.png" icon-height="1.6sc" height="2sc"
                        padding-left="1scavg" padding-top="0.2sc" padding-bottom="0.2sc" width="100%%"
                        bgcolor="49,71,102" cmd="%d"/>
                </td>)", width, name, xmlText(value).c_str(), increase, decrease);
        };
        settingsBar->setXML(strprintf(
            R"(<div align="center" bgcolor="18,29,47" textcolor="white" padding="0.55sc">
                <table inline="true" align="center" width="42scavg" margin-right="0.7sc" margin-bottom="0.25sc"><tr>
                    <td align="center" padding-right="0.7sc">
                        <text font="arialbd.ttf" height="2.15sc">%s</text>
                    </td>
                    <td align="center" width="55%%">
                        <select name="output" arrow-icon="down-chevron.png" font="arial.ttf" font-size="2.15sc"
                            width="100%%" height="4sc" padding="0.4sc" bgcolor="40,59,86">
                            <option value="">AudioSelectOutput</option>
                        </select>
                    </td>
                </tr></table>
                <table inline="true" align="center" width="37scavg" margin-bottom="0.25sc"><tr>
                    <td align="center" padding-right="0.5sc"><text font="arialbd.ttf" height="2.15sc">%s</text></td>
                    %s
                    <td align="center" padding-left="0.8scavg" padding-right="0.5sc">
                        <text font="arialbd.ttf" height="2.15sc">%s</text>
                    </td>
                    %s
                    <td align="center" padding-left="0.5sc"><text font="arial.ttf" height="2.15sc">%s</text></td>
                </tr></table>
                <text name="status" align="center" width="100%%" hide-when-empty="true" font="arial.ttf" height="2.15sc"/>
            </div>)",
            xmlText(S("AudioMonitorOutput")).c_str(),
            xmlText(S("AudioBpm")).c_str(), tuningInput("bpm", std::to_string(tempo), "8scavg", BpmUp, BpmDown).c_str(),
            xmlText(S("AudioReferenceA")).c_str(), tuningInput("pitch", pitchText(pitch), "10scavg", PitchUp, PitchDown).c_str(),
            xmlText(S("AudioHertz")).c_str()));
        settingsBar->clearFocus();
        panel->measureChrome();
    }

    void finishEdit(bool commit, bool blur, int step = 0)
    {
        const auto bpm = settingsBar->getDrawItemByName("bpm");
        const auto a4 = settingsBar->getDrawItemByName("pitch");
        const auto oldBpm = tempo;
        const auto oldA4 = pitch;
        const auto oldBpmText = std::to_string(tempo);
        const auto oldA4Text = pitchText(pitch);
        const bool changed = bpm->getInputValue() != oldBpmText || a4->getInputValue() != oldA4Text;
        if (!changed && !step && (!blur || (!bpm->paramsPtr->bInFocus && !a4->paramsPtr->bInFocus))) return;

        if (commit && changed) {
            int value;
            double reference;
            bool valid = true;
            if (parseNumber(bpm->getInputValue(), value) && value >= sysparams::minimumAudioTempo &&
                value <= sysparams::maximumAudioTempo) tempo = value;
            else valid = false;
            if (parseNumber(a4->getInputValue(), reference) && std::isfinite(reference) && reference > 0)
                pitch = reference;
            else valid = false;
            tuningStatus = valid ? std::string{} : S("AudioInvalidTuning");
        }
        if (step == BpmUp && tempo < sysparams::maximumAudioTempo) ++tempo;
        if (step == BpmDown && tempo > sysparams::minimumAudioTempo) --tempo;
        if (step == PitchUp || step == PitchDown) {
            const double next = pitch + (step == PitchUp ? 1.0 : -1.0);
            if (std::isfinite(next) && next > 0) pitch = next;
        }
        if (step && !changed) tuningStatus.clear();
        bpm->setText(std::to_string(tempo));
        a4->setText(pitchText(pitch));
        if (blur) settingsBar->clearFocus();
        updateSettingsStatus();
        if (changed) panel->measureChrome();
        if (tempo != oldBpm || pitch != oldA4) {
            syssettings.set(sysparams::audioTempoKey, tempo);
            syssettings.set(sysparams::audioPitchKey, pitchText(pitch));
            monitor.setTuning(tempo, pitch);
        }
    }

    void updateOutputs()
    {
        auto output = settingsBar->getDrawItemByName("output");
        settingsBar->cancelScrollGesture();
        auto& options = output->paramsPtr->options;
        options = {{"", "AudioSelectOutput", ""}};
        int selected = 0;
        for (const auto& device : outputs) {
            if (device.id == outputId) selected = static_cast<int>(options.size());
            options.push_back({device.id, device.name, ""});
        }
        if (!selected && !outputId.empty()) {
            selected = static_cast<int>(options.size());
            options.push_back({outputId, "AudioOutputUnavailable", ""});
        }
        output->setSelectedOption(selected);
    }

    void updateSettingsStatus()
    {
        const bool selectedAvailable = std::any_of(outputs.begin(), outputs.end(), [this](const auto& device) {
            return device.id == outputId;
        });
        const auto status = !tuningStatus.empty() ? tuningStatus : !mediaStatus.empty() ? mediaStatus :
            outputState == OutputState::Unavailable && selectedAvailable ? S("AudioOutputUnavailable") : "";
        settingsBar->getDrawItemByName("status")->setText(status);
    }

    auto find(const std::string& id)
    {
        return std::find_if(preferences.begin(), preferences.end(), [&](const auto& row) { return row.id == id; });
    }

    void persistLayout()
    {
        std::ostringstream encoded;
        encoded << "1\n";
        for (const auto& row : preferences)
            encoded << std::quoted(row.id) << ' ' << std::quoted(row.name) << ' '
                    << row.hidden << ' ' << row.pinned << '\n';
        syssettings.set(sysparams::streamLayoutKey, encoded.str());
    }

    void remember(std::string id, const std::string& title, bool hidden, const std::string& above = {})
    {
        const auto item = find(id);
        if (item != preferences.end()) {
            if (item->name == title) return;
            item->name = title;
        } else {
            const auto placement = above.empty() ? preferences.end() : find(above);
            preferences.insert(placement, {std::move(id), title, hidden, false});
        }
        persistLayout();
    }

    void hide(const std::string& id, bool hidden)
    {
        const auto item = find(id);
        if (item == preferences.end()) return;
        item->hidden = hidden;
        if (fullscreen == id) fullscreen.clear();
        // Keep a restored, silent stream reachable until it has displayed signal once.
        if (hidden) restored.erase(id);
        else restored.insert(id);
        persistLayout();
    }

    void pin(const std::string& id)
    {
        const auto item = find(id);
        if (item == preferences.end()) return;
        item->pinned = !item->pinned;
        if (!item->pinned) restored.erase(id);
        persistLayout();
    }

    void zoom(const std::string& id)
    {
        if (fullscreen == id) fullscreen.clear();
        else fullscreen = id;
    }

    void reorder(const std::string& id, const std::string& anchor, bool before)
    {
        const auto source = find(id);
        if (source == preferences.end() || find(anchor) == preferences.end() || id == anchor) return;
        auto moved = std::move(*source);
        preferences.erase(source);
        auto target = find(anchor);
        preferences.insert(before ? target : std::next(target), std::move(moved));
        persistLayout();
    }

    void processNotes()
    {
        for (const auto& event : noteEvents) {
            if (event.tuner) continue;
            const auto score = scoreFor(event.deviceId);
            if (event.reset) score->clear();
            if (event.tempo) score->setTempo(event.tempo, event.note.frame);
            else score->apply(event.note);
        }
    }

    void updateTunerInputs(const audio::MonitorSnapshot& snapshot)
    {
        std::set<std::string> requested;
        for (const auto& input : snapshot.inputs) {
            const auto panel = audioPanels.find("input:" + input.device.id);
            if (panel != audioPanels.end() && panel->second.tuner) requested.insert(input.device.id);
        }
        if (filterDialog && (filterStep == FilterStep::Low || filterStep == FilterStep::High) &&
            !calibrationSource.empty()) requested.insert(calibrationSource);
        monitor.setTunerInputs(std::move(requested));
    }

    std::shared_ptr<audio::LiveScore> scoreFor(const std::string& id)
    {
        auto& score = scores[id];
        if (!score) {
            score = std::make_shared<audio::LiveScore>();
            score->setTempo(activeTempo, 0);
        }
        return score;
    }

    void sync(const audio::MonitorSnapshot& snapshot)
    {
        if (auto scan = cameras.poll(); scan && scan->success) {
            std::map<std::string, LocalVideoDevice> next;
            for (auto& [index, device] : scan->devices) {
                const auto key = "video:" + (device.sourceIdentity.empty() ? device.devicePath : device.sourceIdentity);
                remember(key, device.deviceName, true);
                if (!cameraDevices.count(key)) find(key)->hidden = true;
                next.emplace(key, std::move(device));
            }
            if (!scan->includesCsi) {
                for (auto& [id, device] : cameraDevices) if (device.devicePath.rfind("libcamera:", 0) == 0)
                    next.emplace(id, std::move(device));
            }
            for (const auto& [id, device] : cameraDevices)
                if (!next.count(id)) hide(id, true);
            cameraDevices.swap(next);
        }

        for (const auto& input : snapshot.inputs) remember("input:" + input.device.id, input.device.name, false);
        std::map<std::string, const audio::MonitorRecording*> recordings;
        for (const auto& clip : snapshot.recordings) {
            const auto id = "recording:" + clip.file.id;
            const auto title = recordingTitle(clip.file);
            remember(id, title, false, "input:" + clip.file.sourceId);
            recordings.emplace(id, &clip);
        }

        for (auto it = deleting.begin(); it != deleting.end();) {
            if (!recordings.count(*it)) {
                if (const auto row = find(*it); row != preferences.end()) preferences.erase(row);
                savedCards.erase(*it);
                if (auto next = filters; next.channels.erase(*it)) saveFilters(std::move(next));
                restored.erase(*it);
                if (fullscreen == *it) fullscreen.clear();
                it = deleting.erase(it);
                persistLayout();
            } else {
                ++it;
            }
        }

        std::map<std::string, const audio::MonitorInput*> inputs;
        for (const auto& input : snapshot.inputs) inputs.emplace("input:" + input.device.id, &input);
        std::vector<RLStreamLayout::Entry> rows;
        for (const auto& pref : preferences) {
            if (const auto clip = recordings.find(pref.id); clip != recordings.end()) {
                rows.push_back(savedRow(pref, *clip->second));
                continue;
            }
            if (pref.id.rfind("video:", 0) == 0) {
                const auto camera = cameraDevices.find(pref.id);
                rows.push_back(videoRow(pref, camera == cameraDevices.end() ? nullptr : &camera->second));
            } else if (pref.id.rfind("input:", 0) == 0) {
                const auto input = inputs.find(pref.id);
                auto row = audioRow(pref, input == inputs.end() ? nullptr : input->second);
                if (row.visible || row.hidden || row.card) rows.push_back(std::move(row));
            }
        }
        panel->update(std::move(rows), fullscreen, S(snapshot.captureAvailable ? "AudioWaitingForSignal" : "AudioNoInputs"),
            mediaStatus);
    }

    static RLStreamLayout::Entry entry(const Preference& row, bool visible)
    {
        return {row.id, row.name, nullptr, {}, visible && !row.hidden, row.hidden};
    }

    template<class Control>
    static void attach(RLStreamLayout::Entry& row, const std::shared_ptr<Control>& card)
    {
        row.card = card;
        row.onTitle = [card](r::Vector2 point) { return card->onTitle(point); };
    }

    RLStreamLayout::Entry audioRow(const Preference& pref, const audio::MonitorInput* input)
    {
        const auto inputId = pref.id.substr(6);
        const bool signal = input && input->analysis && (input->analysis->hasSignal || !input->analysis->notes.empty());
        if (signal && !pref.hidden) restored.erase(pref.id);
        const bool hasDraft = input && input->hasDraft;
        const bool recording = input && input->recording;
        const bool saving = input && input->saving;
        auto row = entry(pref, signal || pref.pinned || restored.count(pref.id) ||
            hasDraft || recording || saving || fullscreen == pref.id);
        const auto found = audioCards.find(pref.id);
        if (!row.visible && input) row.hidden = true;
        if (!row.visible && found == audioCards.end()) return row;
        auto& card = audioCards[pref.id];
        if (!card) card = std::make_shared<RLAudioStream>(pref.name, nullptr, scoreFor(inputId), engraver);
        const bool monitored = !monitoring.count(inputId) || monitoring.at(inputId);
        card->setTitle(pref.name);
        card->update(input ? input->analysis : nullptr, split, monitored, tempo, historySeconds);
        const auto& panels = audioPanels[pref.id];
        card->setPanels(panels.staff, panels.tuner);
        if (row.visible || row.hidden) {
            card->setActions({
                {monitored ? "headphones.png" : "crossed-headphones.png", monitored ? "AudioMuteInput" : "AudioUnmuteInput"},
                {"pushpin.png", pref.pinned ? "StreamUnpin" : "StreamPin", pref.pinned},
                {"downward-arrow.png", "StreamHide"},
                fullButton(fullscreen == pref.id),
                {recording ? "red-square.png" : "red-circle.png", recording ? "AudioStopRecording" : "AudioStartRecording",
                    recording, !saving && (recording || (input && input->connected))},
                {"floppy-disk.png", "AudioSaveRecording", saving, hasDraft && !saving},
                {"trash-bin.png", "StreamClear", false, input && !saving},
                statusButton("note.png", panels.staff ? "AudioHideNotes" : "AudioShowNotes", panels.staff),
                statusButton("analog-gauge.png", panels.tuner ? "AudioHideTuner" : "AudioShowTuner", panels.tuner),
                statusButton("filter.png", "AudioFilters", filters.active(pref.id))},
                [this, id = pref.id, inputId, monitored, recording](std::size_t action) {
                    switch (action) {
                    case 0:
                        monitoring[inputId] = !monitored;
                        monitor.setMonitoring(inputId, !monitored);
                        break;
                    case 1: pin(id); break;
                    case 2: hide(id, true); break;
                    case 3: zoom(id); break;
                    case 4: media(recording ? AudioAction::Stop : AudioAction::Start, inputId); break;
                    case 5: media(AudioAction::Save, inputId); break;
                    case 6: media(AudioAction::Reset, inputId); break;
                    case 7: audioPanels[id].staff = !audioPanels[id].staff; break;
                    case 8: audioPanels[id].tuner = !audioPanels[id].tuner; break;
                    case 9: openFilters(id); break;
                    }
                });
        }
        attach(row, card);
        return row;
    }

    RLStreamLayout::Entry savedRow(const Preference& pref, const audio::MonitorRecording& clip)
    {
        auto row = entry(pref, true);
        auto& card = savedCards[pref.id];
        if (!card) card = std::make_shared<RLAudioStream>(pref.name, nullptr, clip.score, engraver);
        card->setScore(clip.score);
        card->update(clip.analysis, false, true, tempo, historySeconds);
        card->setTitle(pref.name);
        card->setRecordingPosition(clip.progress, static_cast<double>(clip.file.frames) / audio::sampleRate);
        const bool staff = audioPanels[pref.id].staff;
        card->setPanels(staff, false);
        card->setActions({
            {clip.playing ? "parallel-bars.png" : "right-triangle.png", clip.playing ? "AudioPause" : "AudioPlay",
                clip.playing, !deleting.count(pref.id)},
            {"downward-arrow.png", "StreamHide"}, fullButton(fullscreen == pref.id),
            {"trash-bin.png", "AudioDeleteRecording", false, !deleting.count(pref.id)},
            statusButton("note.png", staff ? "AudioHideNotes" : "AudioShowNotes", staff),
            statusButton("filter.png", "AudioFilters", filters.active(pref.id))},
            [this, id = pref.id, source = clip.file.id](std::size_t action) {
                switch (action) {
                case 0: media(AudioAction::PlayPause, source); break;
                case 1: hide(id, true); break;
                case 2: zoom(id); break;
                case 3:
                    deleting.insert(id);
                    media(AudioAction::Erase, source);
                    break;
                case 4: audioPanels[id].staff = !audioPanels[id].staff; break;
                case 5: openFilters(id); break;
                }
            });
        attach(row, card);
        return row;
    }

    RLStreamLayout::Entry videoRow(const Preference& pref, const LocalVideoDevice* device)
    {
        auto row = entry(pref, true);
        const auto old = videoCards.find(pref.id);
        if (!row.visible && old == videoCards.end()) return row;
        auto& card = videoCards[pref.id];
        if (!card) card = std::make_shared<RLVideoStream>(pref.id, pref.name);
        card->updateDevice(device, row.visible, historySeconds);
        card->setActions({
            {"downward-arrow.png", "StreamHide"}, fullButton(fullscreen == pref.id),
            {"trash-bin.png", "StreamClear"}}, [this, id = pref.id](std::size_t action) {
                switch (action) {
                case 0: hide(id, true); break;
                case 1: zoom(id); break;
                case 2: videoCards.at(id)->clearHistory(); break;
                }
            });
        attach(row, card);
        return row;
    }

    static std::string filterButton(int command, const char* text, const char* tooltip = "",
        const char* icon = "", bool primary = false)
    {
        return strprintf(
            R"(<button cmd="%d" tooltip-key="%s" icon="%s" icon-height="2sc" height="4.3sc"
                font="arialbd.ttf" font-size="2sc" padding="0.55sc" margin="0.35sc"
                bgcolor="%s" default="%s">%s</button>)",
            command, tooltip, icon, primary ? "47,106,84" : "41,61,83", primary ? "true" : "false",
            text[0] ? xmlText(S(text)).c_str() : "");
    }

    static std::string filterText(const char* key, const char* size = "2.3sc")
    {
        return strprintf(R"(<text width="100%%" height="%s" font-size="%s" margin-bottom="0.65sc">%s</text>)",
            size, size, xmlText(S(key)).c_str());
    }

    static std::string filterTitle(const char* key)
    {
        return R"(<tr><td><div margin="1sc" padding="0.55sc" bgcolor="15,28,44">
            <text width="100%" height="3.3sc" font="arialbd.ttf" font-size="2.8sc">)" +
            xmlText(S(key)) + "</text></div></td></tr>";
    }

    void openFilters(const std::string& id)
    {
        if (filterDialog) return;
        filterChannel = id;
        filterDialog = std::make_shared<PitchFilterDialog>();
        page.addControl(filterDialog, filterPlacement);
        page.setModalControl(filterDialog);
        showFilterStep(FilterStep::Catalog);
    }

    void closeFilters()
    {
        page.removeControl(filterDialog, filterPlacement);
        filterDialog.reset();
    }

    bool recordingFilter() const { return filterChannel.rfind("recording:", 0) == 0; }

    bool saveFilters(audio::PitchFilters next)
    {
        const auto previous = syssettings.getStr(sysparams::audioFiltersKey);
        syssettings.set(sysparams::audioFiltersKey, next.encode());
        if (!syssettings.save()) {
            syssettings.set(sysparams::audioFiltersKey, previous);
            return false;
        }
        filters = std::move(next);
        return true;
    }

    void showFilterStep(FilterStep step)
    {
        const auto row = [](const std::string& content) { return "<tr><td>" + content + "</td></tr>"; };
        filterStep = step;
        filterDialog->dismissed = false;
        filterDialog->updateTuner(nullptr, false);
        std::string xml = R"(<div width="62sc" align="center" bgcolor="22,37,56" textcolor="white"
            font="arial.ttf" font-size="2.1sc" padding="1.15sc" vscrollbar="true"><table width="100%">)";
        switch (step) {
        case FilterStep::Catalog: {
            filterCommands.clear();
            xml += filterTitle("AudioFilters");
            int command = FilterRow;
            for (const bool active : {true, false}) {
                std::string list = R"(<table width="100%">)";
                const int firstCommand = command;
                for (const auto& [id, filter] : filters.presets) {
                    if (filters.active(filterChannel, id) != active) continue;
                    const auto caption = filter.name + "  " + RLAnalogTuner::noteName(filter.low) + " - " +
                        RLAnalogTuner::noteName(filter.high);
                    list += R"(<tr><td width="85%"><text height="2.2sc" font-size="2.2sc" padding="0.5sc">)" + xmlText(caption) +
                        R"(</text></td><td width="15%">)";
                    list += filterButton(command, active ? "" : "AudioFilterPlus",
                        active ? "AudioDeactivateFilter" : "AudioActivateFilter", active ? "x.png" : "");
                    list += "</td></tr>";
                    filterCommands.emplace(command++, std::make_pair(id, !active));
                }
                const bool empty = firstCommand == command;
                xml += filterTitle(active ? (empty ? "AudioNoActiveFilters" : "AudioActiveFilters") :
                    (empty ? "AudioNoAvailableFilters" : "AudioAvailableFilters"));
                if (!empty) xml += row(list + "</table>");
            }
            xml += R"(<tr><td padding-top="1sc">)" + filterButton(FilterNew, "AudioNewFilter", "", "", true) +
                filterButton(FilterDone, "AudioFilterClose") + "</td></tr>";
            break;
        }
        case FilterStep::Low:
        case FilterStep::High: {
            calibration = {};
            autoEnteredNote.clear();
            xml += filterTitle(step == FilterStep::Low ? "AudioEnterLowestNote" : "AudioEnterHighestNote");
            xml += row(R"(<table width="100%"><tr><td width="72%" padding-right="0.8sc">
                <text width="100%" height="2.5sc" font-size="2.1sc">)" + xmlText(S("AudioRepeatNote")) +
                R"(</text></td><td width="28%">
                <input name="filterValue" width="100%" height="6sc" padding="0.55sc" bgcolor="40,59,86"
                    font="arialbd.ttf" font-size="4.2sc"/>
                </td></tr></table>)");
            if (recordingFilter()) {
                xml += row(R"(<select name="source" width="100%" height="4sc" margin-bottom="0.55sc"
                    arrow-icon="down-chevron.png" bgcolor="40,59,86" font-size="2.1sc">
                    <option value="">AudioChooseLiveInput</option></select>)");
            }
            xml += row(R"(<text name="tuner" width="100%" height="18sc" margin-bottom="0.5sc"/>)");
            xml += row(filterButton(FilterNext, "AudioFilterNext", "", "", true) + filterButton(FilterDone, "AudioFilterCancel"));
            break;
        }
        case FilterStep::Name:
            xml += row(filterText("AudioEnterFilterName", "2.8sc"));
            xml += row(R"(<input name="filterValue" width="100%" height="4.6sc" padding="0.6sc"
                bgcolor="40,59,86" font-size="2.1sc"/>)");
            xml += row(filterButton(FilterSave, "AudioFilterSave", "", "", true) + filterButton(FilterDone, "AudioFilterCancel"));
            break;
        case FilterStep::Progress:
            progressComplete = false;
            xml += row(filterText("AudioRecalculatingNotes", "2.7sc"));
            xml += row(R"(<progress name="analysisProgress" width="100%" height="4sc" maxcount="100" pos="0"
                message="0%" font="arialbd.ttf" font-size="2.1sc" textcolor="white"/>)");
            break;
        case FilterStep::Failed:
            xml += row(filterText("AudioRecalculateFailed"));
            xml += row(filterButton(FilterRetry, "AudioFilterRetry", "", "", true) + filterButton(FilterDone, "AudioFilterClose"));
            break;
        }
        xml += row(R"(<text name="filterStatus" width="100%" height="2.1sc" font-size="2.1sc"
            hide-when-empty="true" textcolor="255,175,153"/>)");
        filterDialog->setXML(xml + "</table></div>");
        if (step == FilterStep::Low || step == FilterStep::High)
            filterDialog->updateTuner(nullptr, true);
    }

    void filterStatus(const char* key)
    {
        filterDialog->getXMLControl()->set_text("filterStatus", S(key));
    }

    void reanalyzeFilter()
    {
        showFilterStep(FilterStep::Progress);
        monitor.reanalyzeRecording(filterChannel.substr(10), filters.activeMask(filterChannel), ++analysisRevision);
    }

    void applyFilters(audio::PitchFilters next)
    {
        if (!saveFilters(std::move(next))) {
            filterStatus("AudioFilterSaveFailed");
            return;
        }
        if (recordingFilter()) {
            reanalyzeFilter();
        } else {
            monitor.setInputPitchMask(filterChannel.substr(6), filters.activeMask(filterChannel));
            showFilterStep(FilterStep::Catalog);
        }
    }

    void handleFilterCommand(int command)
    {
        if (command == FilterDone) {
            if (filterStep == FilterStep::Catalog) closeFilters();
            else if (filterStep != FilterStep::Progress) showFilterStep(FilterStep::Catalog);
            return;
        }
        if (filterStep == FilterStep::Catalog) {
            if (command == FilterNew) {
                calibrationDevices.clear();
                calibrationSource = recordingFilter() ? "" : filterChannel.substr(6);
                showFilterStep(FilterStep::Low);
            } else if (const auto action = filterCommands.find(command); action != filterCommands.end()) {
                auto next = filters;
                next.setActive(filterChannel, action->second.first, action->second.second);
                applyFilters(std::move(next));
            }
        } else if (command == FilterNext && (filterStep == FilterStep::Low || filterStep == FilterStep::High)) {
            const auto pitch = audio::parsePitch(filterDialog->getInputValue("filterValue"), stringmanager.getLang() == "HR");
            if (!pitch) return filterStatus("AudioInvalidFilterNote");
            if (filterStep == FilterStep::Low) {
                filterLow = *pitch;
                showFilterStep(FilterStep::High);
            } else if (*pitch >= filterLow) {
                filterHigh = *pitch;
                showFilterStep(FilterStep::Name);
            } else {
                filterStatus("AudioInvalidFilterRange");
            }
        } else if (command == FilterSave && filterStep == FilterStep::Name) {
            auto name = filterDialog->getInputValue("filterValue");
            boost::algorithm::trim(name);
            if (name.empty() || name.find_first_of("\r\n") != std::string::npos)
                return filterStatus("AudioInvalidFilterName");
            auto next = filters;
            int id = 1;
            if (!next.presets.empty()) {
                if (next.presets.rbegin()->first == std::numeric_limits<int>::max())
                    return filterStatus("AudioFilterSaveFailed");
                id = next.presets.rbegin()->first + 1;
            }
            next.presets.emplace(id, audio::PitchFilter{std::move(name), filterLow, filterHigh});
            next.setActive(filterChannel, id, true);
            applyFilters(std::move(next));
        } else if (command == FilterRetry && filterStep == FilterStep::Failed) {
            reanalyzeFilter();
        }
    }

    void updateCalibration(const audio::MonitorSnapshot& snapshot)
    {
        const auto xml = filterDialog->getXMLControl();
        if (recordingFilter()) {
            std::vector<audio::AudioDevice> devices;
            for (const auto& input : snapshot.inputs) if (input.connected) devices.push_back(input.device);
            const auto selector = xml->getDrawItemByName("source");
            if (devices != calibrationDevices || selector->paramsPtr->options.size() != devices.size() + 1) {
                xml->cancelScrollGesture();
                auto& options = selector->paramsPtr->options;
                options = {{"", "AudioChooseLiveInput", ""}};
                int selected = 0;
                for (const auto& device : devices) {
                    if (device.id == calibrationSource) selected = static_cast<int>(options.size());
                    options.push_back({device.id, device.name, ""});
                }
                selector->setSelectedOption(selected);
                calibrationDevices = std::move(devices);
            }
            const auto picked = selector->getInputValue();
            if (picked != calibrationSource) {
                calibrationSource = picked;
                calibration = {};
                if (!autoEnteredNote.empty() && filterDialog->getInputValue("filterValue") == autoEnteredNote)
                    xml->set_text("filterValue", "");
                autoEnteredNote.clear();
            }
        }
        const auto input = std::find_if(snapshot.inputs.begin(), snapshot.inputs.end(), [&](const auto& item) {
            return item.connected && item.device.id == calibrationSource;
        });
        if (input == snapshot.inputs.end() || !input->analysis) {
            calibration = {};
            filterDialog->updateTuner(nullptr, true);
            return;
        }
        filterDialog->updateTuner(input->analysis, true);
        for (const auto& event : noteEvents) {
            if (!event.tuner || event.deviceId != calibrationSource) continue;
            const auto& note = event.note;
            if (note.type == audio::NoteEvent::Type::NoteOn) {
                calibration.attacks.insert(note.id);
                continue;
            }
            if (!calibration.attacks.erase(note.id) || !note.duration) continue;
            const auto begin = note.samplePosition - *note.duration;
            constexpr auto minimumLength = audio::basicpitch::rate * 15 / 100;
            constexpr auto minimumGap = audio::basicpitch::rate * 12 / 100;
            const auto previousEnd = calibration.lastEnd;
            calibration.lastEnd = std::max(calibration.lastEnd, note.samplePosition);
            if (*note.duration < minimumLength || (previousEnd && begin < previousEnd + minimumGap)) continue;
            if (calibration.pitch != note.midi) {
                calibration.pitch = note.midi;
                calibration.count = 0;
            }
            const auto value = filterDialog->getInputValue("filterValue");
            if (++calibration.count >= 3 && (value.empty() || value == autoEnteredNote)) {
                autoEnteredNote = RLAnalogTuner::noteName(note.midi);
                xml->set_text("filterValue", autoEnteredNote);
                xml->set_text("filterStatus", "");
            }
        }
    }

    void updateFilterDialog(const audio::MonitorSnapshot& snapshot)
    {
        if (!filterDialog) return;
        if (filterDialog->dismissed) {
            filterDialog->dismissed = false;
            handleFilterCommand(FilterDone);
            return;
        }
        if (const auto command = filterDialog->processCommands()) {
            handleFilterCommand(command->id);
            return;
        }
        if (filterStep == FilterStep::Low || filterStep == FilterStep::High) {
            updateCalibration(snapshot);
        } else if (filterStep == FilterStep::Progress) {
            const auto clip = std::find_if(snapshot.recordings.begin(), snapshot.recordings.end(), [&](const auto& row) {
                return filterChannel == "recording:" + row.file.id;
            });
            using State = audio::MonitorRecording::AnalysisState;
            if (clip == snapshot.recordings.end() || (clip->analysisRevision == analysisRevision &&
                    clip->analysisState == State::Failed)) {
                showFilterStep(FilterStep::Failed);
            } else if (clip->analysisRevision == analysisRevision) {
                const auto xml = filterDialog->getXMLControl();
                if (progressComplete && !xml->getDrawItemByName("analysisProgress")->paramsPtr->progress_transition_active) {
                    showFilterStep(FilterStep::Catalog);
                    return;
                }
                const bool ready = clip->analysisState == State::Ready;
                const double fraction = clip->file.frames ? double(clip->analyzedFrames) / clip->file.frames : 0;
                const int percentage = ready ? 100 : std::clamp(static_cast<int>(fraction * 100), 0, 99);
                xml->set_progress("analysisProgress", percentage, std::to_string(percentage) + "%");
                progressComplete = ready;
            }
        }
    }

    void media(AudioAction action, const std::string& id)
    {
        if (!mediaStatus.empty()) {
            mediaStatus.clear();
            updateSettingsStatus();
        }
        monitor.act(action, id);
    }

    bool updateError(const audio::MonitorSnapshot& snapshot)
    {
        if (lastError == snapshot.errorRevision) return false;
        lastError = snapshot.errorRevision;
        switch (snapshot.error) {
        case Error::Capture: mediaStatus = S("AudioCaptureError"); break;
        case Error::Save: mediaStatus = S("AudioSaveError"); break;
        case Error::Playback: mediaStatus = S("AudioPlaybackError"); break;
        case Error::Transcription: mediaStatus = S("AudioTranscriptionError"); break;
        case Error::Erase:
            deleting.clear();
            mediaStatus = S("AudioEraseError");
            break;
        case Error::None: mediaStatus.clear(); break;
        }
        return true;
    }

    struct Panels { bool staff = false, tuner = false; };

    int historySeconds = historySetting();
    int tempo = tempoSetting();
    int activeTempo = tempo;
    double pitch = pitchSetting();
    bool split = false, settingsOpen = false;
    std::string outputId = syssettings.getStr(sysparams::audioOutputKey);
    OutputState outputState = OutputState::Unselected;
    audio::PitchFilters filters = audio::PitchFilters::decode(syssettings.getStr(sysparams::audioFiltersKey));
    audio::AudioMonitor monitor{historySeconds, outputId, tempo, pitch, monitorMasks(filters), inferenceIntervalSetting()};
    std::shared_ptr<audio::ScoreEngraver> engraver = std::make_shared<audio::ScoreEngraver>(
        (std::filesystem::path(getexepath()).parent_path() / "verovio-data").string());
    RLAudioPlaygroundPage& page;
    std::function<void()> goBack;
    std::shared_ptr<RLXMLControl> toolbar;
    std::shared_ptr<PlaygroundSettings> settingsBar;
    std::shared_ptr<RLStreamLayout> panel;
    std::vector<audio::AudioDevice> outputs;
    std::map<std::string, bool> monitoring;
    std::map<std::string, std::shared_ptr<audio::LiveScore>> scores;
    std::map<std::string, std::shared_ptr<RLAudioStream>> audioCards;
    std::map<std::string, std::shared_ptr<RLAudioStream>> savedCards;
    std::map<std::string, Panels> audioPanels;
    std::map<std::string, std::shared_ptr<RLVideoStream>> videoCards;
    std::vector<audio::InputNoteEvent> noteEvents;
    std::vector<Preference> preferences = layoutSetting();
    std::set<std::string> restored, deleting;
    std::string fullscreen, mediaStatus, tuningStatus;
    std::uint64_t lastError = 0;
    LocalVideoDeviceMonitor cameras{[](bool csi, const auto& previous) {
        return scanLocalVideoDevices(csi, previous, false);
    }};
    std::map<std::string, LocalVideoDevice> cameraDevices;
    std::shared_ptr<PitchFilterDialog> filterDialog;
    FilterStep filterStep = FilterStep::Catalog;
    std::string filterChannel, calibrationSource, autoEnteredNote;
    std::vector<audio::AudioDevice> calibrationDevices;
    std::map<int, std::pair<int, bool>> filterCommands;
    struct {
        std::set<std::uint64_t> attacks;
        std::uint64_t lastEnd = 0;
        int pitch = -1;
        int count = 0;
    } calibration;
    int filterLow = 0, filterHigh = 0;
    std::uint64_t analysisRevision = 0;
    bool progressComplete = false;
};

RLAudioPlaygroundPage::RLAudioPlaygroundPage(r::Rectangle position, std::function<void()> goBack)
    : RLPage("AudioPlayground", position, true, pageBackground),
      content(std::make_unique<Content>(*this, std::move(goBack)))
{
    addControl(content->panel, PL_HMIDDLE | PL_VMIDDLE);
    recalcPositions();
}

RLAudioPlaygroundPage::~RLAudioPlaygroundPage() = default;

bool RLAudioPlaygroundPage::processPageInput(const RLInputData& input)
{
    if (!input.cancel || content->fullscreen.empty()) return false;
    content->fullscreen.clear();
    return true;
}

CMDPtr RLAudioPlaygroundPage::processCommands()
{
    if (const auto command = content->toolbar->processCommands()) {
        if (command->id == Back) {
            content->goBack();
            return nullptr;
        }
        if (command->id == SwitchLayout) {
            content->split = !content->split;
            content->updateToolbar();
        }
        if (command->id == ToggleSettings) {
            content->settingsOpen = !content->settingsOpen;
            content->settingsBar->clearFocus();
            content->panel->setFooterVisible(content->settingsOpen);
            content->updateToolbar();
        }
    }
    if (content->settingsOpen && content->fullscreen.empty()) {
        if (const auto command = content->settingsBar->processCommands())
            content->finishEdit(true, true, command->id);
        const auto selected = content->settingsBar->getDrawItemByName("output")->getInputValue();
        if (selected != content->outputId) {
            content->outputId = selected;
            syssettings.set(sysparams::audioOutputKey, selected);
            content->monitor.selectOutput(selected);
            content->updateSettingsStatus();
        }
    }

    const auto snapshot = content->monitor.readNotation(content->noteEvents);
    content->processNotes();
    const bool errorChanged = content->updateError(*snapshot);
    const bool outputsChanged = content->outputs != snapshot->outputs;
    if (outputsChanged) {
        content->outputs = snapshot->outputs;
        content->updateOutputs();
    }
    if (outputsChanged || content->outputState != snapshot->outputState || errorChanged) {
        content->outputState = snapshot->outputState;
        content->updateSettingsStatus();
    }
    content->sync(*snapshot);
    content->updateTunerInputs(*snapshot);
    content->updateFilterDialog(*snapshot);
    return nullptr;
}
