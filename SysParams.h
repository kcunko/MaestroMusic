#pragma once

namespace sysparams {

inline constexpr char audioHistoryKey[] = "audio_playground_history_seconds";
inline constexpr char audioTempoKey[] = "audio_playground_bpm";
inline constexpr char audioPitchKey[] = "audio_playground_reference_pitch";
inline constexpr char streamLayoutKey[] = "audio_playground_stream_layout";
inline constexpr char audioOutputKey[] = "audio_playground_output";
inline constexpr char audioFiltersKey[] = "audio_playground_pitch_filters";
inline constexpr int defaultAudioHistorySeconds = 10;
inline constexpr int defaultAudioTempo = 120;
inline constexpr int minimumAudioTempo = 30;
inline constexpr int maximumAudioTempo = 300;

} // namespace sysparams
