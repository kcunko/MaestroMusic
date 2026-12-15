#pragma once

namespace sysparams {

inline constexpr char audioHistoryKey[] = "audio_playground_history_seconds";
inline constexpr char audioTempoKey[] = "audio_playground_bpm";
inline constexpr char audioOutputKey[] = "audio_playground_output";
inline constexpr int defaultAudioHistorySeconds = 10;
inline constexpr int defaultAudioTempo = 120;
inline constexpr int minimumAudioTempo = 30;
inline constexpr int maximumAudioTempo = 300;

} // namespace sysparams
