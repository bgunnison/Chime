// Copyright (c) 2026 Brian R. Gunnison
// MIT License
#include "ChimeProcessor.h"

#include "ChimeController.h"

#include "base/source/fstreamer.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

#include <algorithm>

namespace chime {
using namespace Steinberg;
using namespace Steinberg::Vst;

namespace {

void writeOutputSilence(ProcessData& data) {
    for (int32 bus = 0; bus < data.numOutputs; ++bus) {
        auto& out = data.outputs[bus];
        out.silenceFlags = 0;

        if (out.channelBuffers32 && data.symbolicSampleSize == kSample32) {
            for (uint32 channel = 0; channel < out.numChannels; ++channel) {
                std::fill_n(out.channelBuffers32[channel], data.numSamples, 0.0f);
            }
        }

        if (out.channelBuffers64 && data.symbolicSampleSize == kSample64) {
            for (uint32 channel = 0; channel < out.numChannels; ++channel) {
                std::fill_n(out.channelBuffers64[channel], data.numSamples, 0.0);
            }
        }
    }
}

uint64 silenceFlagsForChannels(uint32 numChannels) {
    if (numChannels == 0) {
        return 0;
    }
    if (numChannels >= 64) {
        return ~0ull;
    }
    return (1ull << numChannels) - 1ull;
}

} // namespace

ChimeProcessor::ChimeProcessor() {
    setControllerClass(kChimeControllerUID);
    setProcessing(true);
    applyNormalizedParam(kParamDecay, kDefaultDecay);
    applyNormalizedParam(kParamDetune, kDefaultDetune);
    applyNormalizedParam(kParamCharacter, kDefaultCharacter);
}

Steinberg::tresult PLUGIN_API ChimeProcessor::initialize(FUnknown* context) {
    const tresult result = AudioEffect::initialize(context);
    if (result != kResultOk) {
        return result;
    }

    addAudioOutput(STR16("Main Out"), SpeakerArr::kStereo);
    addEventInput(STR16("MIDI In"), 1);

    return kResultOk;
}

Steinberg::tresult PLUGIN_API ChimeProcessor::terminate() {
    return AudioEffect::terminate();
}

Steinberg::tresult PLUGIN_API ChimeProcessor::setState(IBStream* state) {
    if (!state) {
        return kResultFalse;
    }

    IBStreamer streamer(state, kLittleEndian);
    double value = kDefaultDecay;
    if (streamer.readDouble(value)) {
        applyNormalizedParam(kParamDecay, value);
    }
    value = kDefaultDetune;
    if (streamer.readDouble(value)) {
        applyNormalizedParam(kParamDetune, value);
    }
    value = kDefaultCharacter;
    if (streamer.readDouble(value)) {
        applyNormalizedParam(kParamCharacter, value);
    }
    return kResultOk;
}

Steinberg::tresult PLUGIN_API ChimeProcessor::getState(IBStream* state) {
    if (!state) {
        return kResultFalse;
    }

    IBStreamer streamer(state, kLittleEndian);
    streamer.writeDouble(decay_);
    streamer.writeDouble(detune_);
    streamer.writeDouble(character_);
    return kResultOk;
}

Steinberg::tresult PLUGIN_API ChimeProcessor::setBusArrangements(SpeakerArrangement* inputs,
                                                                     int32 numIns,
                                                                     SpeakerArrangement* outputs,
                                                                     int32 numOuts) {
    if (numIns != 0 || numOuts != 1) {
        return kResultFalse;
    }
    if (outputs[0] != SpeakerArr::kStereo) {
        return kResultFalse;
    }
    return AudioEffect::setBusArrangements(inputs, numIns, outputs, numOuts);
}

Steinberg::tresult PLUGIN_API ChimeProcessor::setupProcessing(ProcessSetup& setup) {
    sampleRate_ = setup.sampleRate > 0.0 ? setup.sampleRate : 44100.0;
    maxBlockSize_ = setup.maxSamplesPerBlock;
    synth_.prepare(sampleRate_, maxBlockSize_);
    synth_.setDecaySeconds(decaySecondsFromNormalized(decay_));
    synth_.setMaxDetuneCents(detuneCentsFromNormalized(detune_));
    synth_.setCharacterIndex(characterIndexFromNormalized(character_));
    return AudioEffect::setupProcessing(setup);
}

Steinberg::tresult PLUGIN_API ChimeProcessor::setActive(TBool state) {
    if (state) {
        synth_.reset();
    } else {
        synth_.allNotesOff();
    }
    return AudioEffect::setActive(state);
}

Steinberg::tresult PLUGIN_API ChimeProcessor::canProcessSampleSize(int32 symbolicSampleSize) {
    if (symbolicSampleSize == kSample32 || symbolicSampleSize == kSample64) {
        return kResultOk;
    }
    return kResultFalse;
}

void ChimeProcessor::handleParameterChanges(ProcessData& data) {
    if (!data.inputParameterChanges) {
        return;
    }

    const int32 count = data.inputParameterChanges->getParameterCount();
    for (int32 i = 0; i < count; ++i) {
        IParamValueQueue* queue = data.inputParameterChanges->getParameterData(i);
        if (!queue || queue->getPointCount() <= 0) {
            continue;
        }

        for (int32 pointIndex = 0; pointIndex < queue->getPointCount(); ++pointIndex) {
            ParamValue value = 0.0;
            int32 sampleOffset = 0;
            if (queue->getPoint(pointIndex, sampleOffset, value) == kResultOk) {
                applyNormalizedParam(queue->getParameterId(), value);
            }
        }
    }
}

void ChimeProcessor::applyNormalizedParam(ParamID pid, ParamValue value) {
    if (pid == kParamDecay) {
        decay_ = std::clamp(value, 0.0, 1.0);
        synth_.setDecaySeconds(decaySecondsFromNormalized(decay_));
    } else if (pid == kParamDetune) {
        detune_ = std::clamp(value, 0.0, 1.0);
        synth_.setMaxDetuneCents(detuneCentsFromNormalized(detune_));
    } else if (pid == kParamCharacter) {
        character_ = normalizedFromCharacterIndex(characterIndexFromNormalized(value));
        synth_.setCharacterIndex(characterIndexFromNormalized(character_));
    }
}

void ChimeProcessor::handleEvent(const Event& event) {
    switch (event.type) {
        case Event::kNoteOnEvent:
            if (event.noteOn.velocity <= 0.0f) {
                synth_.noteOff(event.noteOn.pitch, event.noteOn.noteId, event.noteOn.channel);
            } else {
                synth_.noteOn(event.noteOn.pitch, event.noteOn.velocity, event.noteOn.noteId, event.noteOn.channel);
            }
            break;
        case Event::kNoteOffEvent:
            synth_.noteOff(event.noteOff.pitch, event.noteOff.noteId, event.noteOff.channel);
            break;
        default:
            break;
    }
}

void ChimeProcessor::handleAllEvents(IEventList* events) {
    if (!events) {
        return;
    }

    const int32 eventCount = events->getEventCount();
    Event event{};
    for (int32 i = 0; i < eventCount; ++i) {
        if (events->getEvent(i, event) == kResultOk) {
            handleEvent(event);
        }
    }
}

Steinberg::tresult PLUGIN_API ChimeProcessor::process(ProcessData& data) {
    handleParameterChanges(data);

    if (data.numOutputs == 0 || !data.outputs) {
        handleAllEvents(data.inputEvents);
        return kResultOk;
    }

    if (data.numSamples <= 0) {
        return kResultOk;
    }

    auto& outBus = data.outputs[0];
    if (outBus.numChannels == 0) {
        return kResultOk;
    }

    if (data.symbolicSampleSize == kSample32) {
        if (!outBus.channelBuffers32) {
            writeOutputSilence(data);
            return kResultOk;
        }
        processAudio<float>(data, outBus.channelBuffers32, static_cast<int32>(outBus.numChannels), data.numSamples);
    } else if (data.symbolicSampleSize == kSample64) {
        if (!outBus.channelBuffers64) {
            writeOutputSilence(data);
            return kResultOk;
        }
        processAudio<double>(data, outBus.channelBuffers64, static_cast<int32>(outBus.numChannels), data.numSamples);
    } else {
        writeOutputSilence(data);
        return kResultFalse;
    }

    outBus.silenceFlags = synth_.isSilent() ? silenceFlagsForChannels(outBus.numChannels) : 0;
    return kResultOk;
}

template <typename SampleType>
void ChimeProcessor::processAudio(ProcessData& data, SampleType** out, int32 numChannels, int32 numSamples) {
    const int32 eventCount = data.inputEvents ? data.inputEvents->getEventCount() : 0;
    int32 nextEvent = 0;
    Event event{};

    for (int32 sampleIndex = 0; sampleIndex < numSamples; ++sampleIndex) {
        while (data.inputEvents && nextEvent < eventCount) {
            if (data.inputEvents->getEvent(nextEvent, event) != kResultOk) {
                ++nextEvent;
                continue;
            }
            if (event.sampleOffset > sampleIndex) {
                break;
            }
            handleEvent(event);
            ++nextEvent;
        }

        double left = 0.0;
        double right = 0.0;
        synth_.processSample(left, right);

        out[0][sampleIndex] = static_cast<SampleType>(numChannels > 1 ? left : 0.5 * (left + right));
        for (int32 channel = 1; channel < numChannels; ++channel) {
            out[channel][sampleIndex] = static_cast<SampleType>(channel == 1 ? right : 0.5 * (left + right));
        }
    }

    while (data.inputEvents && nextEvent < eventCount) {
        if (data.inputEvents->getEvent(nextEvent, event) == kResultOk) {
            handleEvent(event);
        }
        ++nextEvent;
    }
}

} // namespace chime
