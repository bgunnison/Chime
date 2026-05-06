// Copyright (c) 2026 Brian R. Gunnison
// MIT License
#pragma once

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/vst/vsttypes.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace chime {

#ifdef CHIME_DEBUG_UIDS
// {5E330A08-5F72-4F13-B7E9-73FBFF90566C}
static const Steinberg::FUID kChimeProcessorUID(0x5E330A08, 0x5F724F13, 0xB7E973FB, 0xFF90566C);
// {2232BFB1-CFC8-4D97-B58E-98A6720140DF}
static const Steinberg::FUID kChimeControllerUID(0x2232BFB1, 0xCFC84D97, 0xB58E98A6, 0x720140DF);
#else
// {83BF571B-F06D-4BBC-B148-F3D99279963A}
static const Steinberg::FUID kChimeProcessorUID(0x83BF571B, 0xF06D4BBC, 0xB148F3D9, 0x9279963A);
// {6646D90B-B7E8-4F74-88D3-E303CACC239A}
static const Steinberg::FUID kChimeControllerUID(0x6646D90B, 0xB7E84F74, 0x88D3E303, 0xCACC239A);
#endif

#ifdef CHIME_DEBUG_NAME
constexpr Steinberg::FIDString kChimeVst3Name = "Debug Chime";
#else
constexpr Steinberg::FIDString kChimeVst3Name = "Chime";
#endif

constexpr Steinberg::FIDString kChimeVst3Vendor = "VirtualRobot";
constexpr Steinberg::FIDString kChimeVst3Version = "0.1.0 (" __DATE__ " " __TIME__ ")";
constexpr const char kChimeVst3Build[] = __DATE__ " " __TIME__;
constexpr Steinberg::FIDString kChimeVst3Url = "https://ableplugs.local/chime";
constexpr Steinberg::FIDString kChimeVst3Email = "support@ableplugs.local";

enum ParamIDs : Steinberg::Vst::ParamID {
    kParamDecay = 0,
    kParamDetune = 1,
    kParamCharacter = 2
};

inline constexpr double kDefaultDecay = 0.70;
inline constexpr double kMinDecaySeconds = 0.10;
inline constexpr double kMaxFiniteDecaySeconds = 60.0;
inline constexpr double kInfiniteDecayNormalized = 1.0;
inline constexpr double kDefaultDetune = 0.0;
inline constexpr double kMaxDetuneCents = 50.0;
inline constexpr int kCharacterCount = 7;
inline constexpr int kDefaultCharacterIndex = 0;
inline constexpr double kDefaultCharacter = 0.0;
inline constexpr std::array<Steinberg::FIDString, kCharacterCount> kCharacterNames{{
    "Chime",
    "Harmonic",
    "Stretched",
    "Bell",
    "Glass",
    "Gong",
    "Alien",
}};

inline double decaySecondsFromNormalized(double normalized) {
    normalized = std::clamp(normalized, 0.0, 1.0);
    if (normalized >= kInfiniteDecayNormalized) {
        return std::numeric_limits<double>::infinity();
    }

    return kMinDecaySeconds * std::pow(kMaxFiniteDecaySeconds / kMinDecaySeconds, normalized);
}

inline double normalizedFromDecaySeconds(double seconds) {
    if (!std::isfinite(seconds)) {
        return kInfiniteDecayNormalized;
    }

    seconds = std::clamp(seconds, kMinDecaySeconds, kMaxFiniteDecaySeconds);
    return std::log(seconds / kMinDecaySeconds) / std::log(kMaxFiniteDecaySeconds / kMinDecaySeconds);
}

inline double detuneCentsFromNormalized(double normalized) {
    return std::clamp(normalized, 0.0, 1.0) * kMaxDetuneCents;
}

inline double normalizedFromDetuneCents(double cents) {
    cents = std::clamp(cents, 0.0, kMaxDetuneCents);
    return cents / kMaxDetuneCents;
}

inline int characterIndexFromNormalized(double normalized) {
    normalized = std::clamp(normalized, 0.0, 1.0);
    return static_cast<int>(std::lround(normalized * static_cast<double>(kCharacterCount - 1)));
}

inline double normalizedFromCharacterIndex(int index) {
    index = std::clamp(index, 0, kCharacterCount - 1);
    return static_cast<double>(index) / static_cast<double>(kCharacterCount - 1);
}

} // namespace chime
