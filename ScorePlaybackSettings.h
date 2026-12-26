#pragma once

#include "AudioRecording.h"
#include "PlaybackInstrumentSettings.h"
#include "Settings.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace scorePlayback {

inline constexpr auto defaultPatchKey = "score_playback_default_patch";
inline constexpr auto articulationPatchesKey = "score_playback_articulations";

using audio::PlaybackArticulation;
using audio::ArticulationPatches;
using audio::playbackSounds;

struct Preferences {
    bool pcm = true, notes = false;
    std::string patch;
    PlaybackArticulation detached = PlaybackArticulation::Ordinary;
};

inline std::string key(const std::string& id) { return "score_playback_" + id; }

inline Preferences load(const std::string& id)
{
    Preferences result;
    std::istringstream input(syssettings.getStr(key(id)));
    if (!(input >> result.pcm >> result.notes >> std::quoted(result.patch))) return {};
    int role;
    if (input >> role && (role == static_cast<int>(PlaybackArticulation::Short) ||
        role == static_cast<int>(PlaybackArticulation::Pizzicato))) result.detached = static_cast<PlaybackArticulation>(role);
    return result;
}

inline void save(const std::string& id, const Preferences& prefs)
{
    std::ostringstream encoded;
    encoded << prefs.pcm << ' ' << prefs.notes << ' ' << std::quoted(prefs.patch) << ' ' << static_cast<int>(prefs.detached);
    syssettings.set(key(id), encoded.str());
    syssettings.save();
}

inline std::string defaultPatch(const audio::InstrumentLibrarySnapshot& library)
{
    if (const auto configured = syssettings.getStr(defaultPatchKey); !configured.empty()) return configured;
    const auto piano = std::find_if(library.installed.begin(), library.installed.end(),
        [](const auto& pack) { return pack.id == audio::InstrumentLibrary::pianoId; });
    if (piano != library.installed.end()) return piano->patches.front().id;
    return library.installed.empty() ? std::string{} : library.installed.front().patches.front().id;
}

inline std::string patchName(const audio::InstrumentLibrarySnapshot& library, const std::string& patchId)
{
    for (const auto& package : library.installed)
        for (const auto& patch : package.patches)
            if (patch.id == patchId) return package.patches.size() == 1 ? package.name : patch.name;
    return {};
}

inline void setDefaultPatch(const std::string& patch)
{
    if (patch.empty()) return;
    syssettings.set(defaultPatchKey, patch);
    syssettings.save();
}

inline std::string articulationPatch(const std::string& base, PlaybackArticulation role)
{
    return ArticulationPatches::decode(syssettings.getStr(articulationPatchesKey)).get(base, role);
}

inline void setArticulationPatch(const std::string& base, PlaybackArticulation role, const std::string& patch)
{
    auto settings = ArticulationPatches::decode(syssettings.getStr(articulationPatchesKey));
    if (patch.empty()) settings.choices.erase({base, role});
    else settings.choices[{base, role}] = patch;
    syssettings.set(articulationPatchesKey, settings.encode());
    syssettings.save();
}

inline std::size_t countUsers(const audio::InstrumentLibrarySnapshot& library, const std::string& package)
{
    const auto prefix = package + "/";
    const auto fallback = defaultPatch(library);
    const auto settings = ArticulationPatches::decode(syssettings.getStr(articulationPatchesKey));
    std::size_t count = 0;
    try {
        for (const auto& recording : audio::listRecordings(audio::recordingDirectory())) {
            const auto prefs = load(recording.id);
            const auto& base = prefs.patch.empty() ? fallback : prefs.patch;
            const auto uses = [&](PlaybackArticulation role) {
                auto patch = settings.get(base, role);
                if (patchName(library, patch).empty()) patch = settings.get({}, role);
                return patch.rfind(prefix, 0) == 0;
            };
            count += base.rfind(prefix, 0) == 0 || uses(prefs.detached) || uses(PlaybackArticulation::Accent) ||
                uses(PlaybackArticulation::Sustain);
        }
    } catch (const std::exception&) {
        // An unavailable recording directory has no visible references.
    }
    return count;
}

} // namespace scorePlayback
