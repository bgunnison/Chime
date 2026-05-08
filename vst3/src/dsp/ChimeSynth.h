// Copyright (c) 2026 Brian R. Gunnison
// MIT License
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <limits>

namespace chime::dsp {

namespace detail {

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kTwoPi = 2.0 * kPi;

struct ModeTuning {
    double ratio;
    double weight;
    double decayScale;
};

inline constexpr size_t kMaxModes = 7;
using TuningSet = std::array<ModeTuning, kMaxModes>;

inline constexpr std::array<TuningSet, 7> kCharacterTunings{{
    // Chime: free-free bar-like inharmonic ratios.
    {{
        {1.000, 1.00, 1.00},
        {2.756, 0.62, 0.72},
        {5.404, 0.36, 0.48},
        {8.933, 0.21, 0.31},
        {13.340, 0.12, 0.22},
        {18.640, 0.07, 0.15},
        {0.000, 0.00, 0.00},
    }},
    // Harmonic: pitched and clean.
    {{
        {1.000, 1.00, 1.00},
        {2.000, 0.55, 0.76},
        {3.000, 0.34, 0.58},
        {4.000, 0.22, 0.43},
        {5.000, 0.14, 0.31},
        {6.000, 0.09, 0.22},
        {0.000, 0.00, 0.00},
    }},
    // Stretched: harmonic-ish but intentionally bent.
    {{
        {1.000, 1.00, 1.00},
        {2.020, 0.58, 0.76},
        {3.080, 0.36, 0.58},
        {4.240, 0.24, 0.43},
        {5.520, 0.16, 0.31},
        {6.950, 0.10, 0.22},
        {0.000, 0.00, 0.00},
    }},
    // Bell: low minor-ish partials.
    {{
        {1.000, 1.00, 1.00},
        {1.200, 0.78, 0.92},
        {1.500, 0.58, 0.76},
        {2.000, 0.38, 0.58},
        {2.400, 0.25, 0.43},
        {3.000, 0.16, 0.31},
        {0.000, 0.00, 0.00},
    }},
    // Glass: sparse, high, and hollow.
    {{
        {1.000, 1.00, 1.00},
        {2.320, 0.56, 0.84},
        {3.940, 0.34, 0.62},
        {6.150, 0.22, 0.44},
        {8.990, 0.13, 0.30},
        {12.400, 0.08, 0.20},
        {0.000, 0.00, 0.00},
    }},
    // Gong: close partials for beating and shimmer.
    {{
        {1.000, 1.00, 1.00},
        {1.160, 0.82, 0.96},
        {1.340, 0.68, 0.88},
        {1.720, 0.46, 0.72},
        {2.080, 0.34, 0.58},
        {2.570, 0.24, 0.43},
        {3.110, 0.16, 0.31},
    }},
    // Alien: irrational-ish spacing avoids ordinary musical intervals.
    {{
        {1.000, 1.00, 1.00},
        {1.414, 0.70, 0.86},
        {2.236, 0.46, 0.67},
        {3.162, 0.31, 0.49},
        {4.472, 0.21, 0.35},
        {6.325, 0.14, 0.25},
        {0.000, 0.00, 0.00},
    }},
}};

inline const TuningSet& tuningSetForCharacter(int characterIndex) {
    characterIndex = std::clamp(characterIndex, 0, static_cast<int>(kCharacterTunings.size() - 1));
    return kCharacterTunings[static_cast<size_t>(characterIndex)];
}

inline double midiNoteToFrequency(int pitch) {
    return 440.0 * std::pow(2.0, (static_cast<double>(pitch) - 69.0) / 12.0);
}

} // namespace detail

class ChimeVoice {
public:
    void prepare(double sampleRate) {
        sampleRate_ = sampleRate > 1.0 ? sampleRate : 44100.0;
        kill();
    }

    void kill() {
        active_ = false;
        pitch_ = -1;
        noteId_ = -1;
        channel_ = 0;
        strikeLevel_ = 0.0;
        strikeDecay_ = 0.0;
        levelEstimate_ = 0.0;
        ageSamples_ = 0;
        leftGain_ = rightGain_ = std::sqrt(0.5);
        for (auto& mode : modes_) {
            mode = {};
        }
    }

    bool isActive() const {
        return active_;
    }

    double loudness() const {
        return levelEstimate_ + strikeLevel_;
    }

    uint64_t ageSamples() const {
        return ageSamples_;
    }

    void start(int pitch,
               double velocity,
               int32_t noteId,
               int16_t channel,
               uint32_t seed,
               double maxDetuneCents,
               int characterIndex) {
        prepareForStart(seed);

        pitch_ = pitch;
        noteId_ = noteId;
        channel_ = channel;
        active_ = true;
        ageSamples_ = 0;

        const double clampedVelocity = std::clamp(velocity, 0.0, 1.0);
        const double detuneCents = randomDetuneCents(maxDetuneCents);
        const double detuneRatio = std::pow(2.0, detuneCents / 1200.0);
        const double baseFrequency = detail::midiNoteToFrequency(pitch) * detuneRatio;
        const double overallLevel = 0.030 + 0.085 * clampedVelocity;
        const double brightness = 0.35 + 0.65 * clampedVelocity;

        strikeLevel_ = 0.008 + 0.018 * clampedVelocity;
        strikeDecay_ = std::exp(-1.0 / (0.0035 * sampleRate_));

        const double pan = 0.5 * nextRandomSigned();
        leftGain_ = std::sqrt(0.5 * (1.0 - pan));
        rightGain_ = std::sqrt(0.5 * (1.0 + pan));

        const auto& tunings = detail::tuningSetForCharacter(characterIndex);
        for (size_t index = 0; index < tunings.size(); ++index) {
            const auto& tuning = tunings[index];
            auto& mode = modes_[index];

            if (tuning.weight <= 0.0 || tuning.ratio <= 0.0) {
                mode.enabled = false;
                continue;
            }

            const double frequency = baseFrequency * tuning.ratio;
            if (frequency >= sampleRate_ * 0.45) {
                mode.enabled = false;
                continue;
            }

            const double modeBrightness = 1.0 + brightness * (static_cast<double>(index) / tunings.size()) * 0.35;
            const double randomSpread = 0.90 + 0.20 * nextRandom01();

            mode.enabled = true;
            mode.phase = detail::kTwoPi * nextRandom01();
            mode.phaseDelta = detail::kTwoPi * frequency / sampleRate_;
            mode.amplitude = overallLevel * tuning.weight * modeBrightness * randomSpread;
            mode.decayScale = tuning.decayScale * (0.93 + 0.14 * nextRandom01());
            mode.decay = decayForScale(mode.decayScale);
        }
    }

    void setDecaySeconds(double seconds) {
        targetDecaySeconds_ = seconds > 0.0 ? seconds : 0.10;

        for (auto& mode : modes_) {
            if (mode.enabled) {
                mode.decay = decayForScale(mode.decayScale);
            }
        }
    }

    void noteOff(int pitch, int32_t noteId, int16_t channel) {
        if (!active_) {
            return;
        }
        if (pitch != pitch_ || channel != channel_) {
            return;
        }
        if (noteId >= 0 && noteId_ >= 0 && noteId != noteId_) {
            return;
        }
        // First pass is a free-ring model, so note-off does not choke the decay.
    }

    void process(double& left, double& right) {
        if (!active_) {
            return;
        }

        double mono = 0.0;
        double peakAmplitude = strikeLevel_;

        if (strikeLevel_ > 1e-7) {
            mono += nextRandomSigned() * strikeLevel_;
            strikeLevel_ *= strikeDecay_;
        }

        for (auto& mode : modes_) {
            if (!mode.enabled) {
                continue;
            }

            mono += mode.amplitude * std::sin(mode.phase);
            mode.phase += mode.phaseDelta;
            if (mode.phase >= detail::kTwoPi) {
                mode.phase -= detail::kTwoPi;
            }
            mode.amplitude *= mode.decay;
            peakAmplitude = std::max(peakAmplitude, mode.amplitude);
        }

        levelEstimate_ = std::max(std::abs(mono), levelEstimate_ * 0.9995);
        left += mono * leftGain_;
        right += mono * rightGain_;
        ++ageSamples_;

        if (peakAmplitude < 1e-5 && levelEstimate_ < 1e-5) {
            kill();
        }
    }

private:
    struct Mode {
        bool enabled{false};
        double phase{0.0};
        double phaseDelta{0.0};
        double amplitude{0.0};
        double decay{1.0};
        double decayScale{1.0};
    };

    void prepareForStart(uint32_t seed) {
        rngState_ = seed != 0 ? seed : 0x12345678u;
        strikeLevel_ = 0.0;
        strikeDecay_ = 0.0;
        levelEstimate_ = 0.0;
        for (auto& mode : modes_) {
            mode = {};
        }
    }

    double nextRandom01() {
        rngState_ = rngState_ * 1664525u + 1013904223u;
        return static_cast<double>(rngState_ & 0x00ffffffu) / static_cast<double>(0x01000000u);
    }

    double nextRandomSigned() {
        return 2.0 * nextRandom01() - 1.0;
    }

    double randomDetuneCents(double maxDetuneCents) {
        const double clampedMax = std::clamp(maxDetuneCents, 0.0, 50.0);
        const double magnitude = clampedMax * std::pow(nextRandom01(), 2.0);
        return nextRandom01() < 0.5 ? -magnitude : magnitude;
    }

    double decayForScale(double scale) const {
        if (!std::isfinite(targetDecaySeconds_)) {
            return 1.0;
        }

        const double seconds = std::max(0.001, targetDecaySeconds_ * scale);
        return std::exp(-1.0 / std::max(1.0, seconds * sampleRate_));
    }

    std::array<Mode, detail::kMaxModes> modes_{};
    double sampleRate_{44100.0};
    int pitch_{-1};
    int32_t noteId_{-1};
    int16_t channel_{0};
    bool active_{false};
    double strikeLevel_{0.0};
    double strikeDecay_{0.0};
    double levelEstimate_{0.0};
    double leftGain_{std::sqrt(0.5)};
    double rightGain_{std::sqrt(0.5)};
    double targetDecaySeconds_{8.8};
    uint64_t ageSamples_{0};
    uint32_t rngState_{0x12345678u};
};

class ChimeSynth {
public:
    void prepare(double sampleRate, int32_t) {
        sampleRate_ = sampleRate > 1.0 ? sampleRate : 44100.0;
        for (auto& voice : voices_) {
            voice.prepare(sampleRate_);
        }
    }

    void reset() {
        allNotesOff();
    }

    void noteOn(int pitch, double velocity, int32_t noteId, int16_t channel) {
        auto* voice = allocateVoice();
        if (!voice) {
            return;
        }

        voice->setDecaySeconds(decaySeconds_);
        voice->start(pitch, velocity, noteId, channel, nextSeed(), maxDetuneCents_, characterIndex_);
    }

    void noteOff(int pitch, int32_t noteId, int16_t channel) {
        for (auto& voice : voices_) {
            voice.noteOff(pitch, noteId, channel);
        }
    }

    void allNotesOff() {
        for (auto& voice : voices_) {
            voice.kill();
        }
    }

    void setDecaySeconds(double seconds) {
        decaySeconds_ = seconds > 0.0 ? seconds : 0.10;
    }

    void setMaxDetuneCents(double cents) {
        maxDetuneCents_ = std::clamp(cents, 0.0, 50.0);
    }

    void setCharacterIndex(int index) {
        characterIndex_ = std::clamp(index, 0, static_cast<int>(detail::kCharacterTunings.size() - 1));
    }

    void processSample(double& left, double& right) {
        left = 0.0;
        right = 0.0;

        for (auto& voice : voices_) {
            voice.process(left, right);
        }

        left = std::tanh(left * 0.9);
        right = std::tanh(right * 0.9);
    }

    bool isSilent() const {
        for (const auto& voice : voices_) {
            if (voice.isActive()) {
                return false;
            }
        }
        return true;
    }

private:
    static constexpr size_t kMaxVoices = 48;
    static constexpr double kVoiceStealLoudnessLimit = 0.0015;

    ChimeVoice* allocateVoice() {
        for (auto& voice : voices_) {
            if (!voice.isActive()) {
                return &voice;
            }
        }

        ChimeVoice* quietest = &voices_[0];
        for (auto& voice : voices_) {
            if (voice.loudness() < quietest->loudness()) {
                quietest = &voice;
            } else if (voice.loudness() == quietest->loudness() && voice.ageSamples() > quietest->ageSamples()) {
                quietest = &voice;
            }
        }

        return quietest->loudness() <= kVoiceStealLoudnessLimit ? quietest : nullptr;
    }

    uint32_t nextSeed() {
        rngState_ = rngState_ * 1664525u + 1013904223u;
        return rngState_;
    }

    std::array<ChimeVoice, kMaxVoices> voices_{};
    double sampleRate_{44100.0};
    double decaySeconds_{8.8};
    double maxDetuneCents_{0.0};
    int characterIndex_{0};
    uint32_t rngState_{0x9e3779b9u};
};

} // namespace chime::dsp
