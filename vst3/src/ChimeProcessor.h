// Copyright (c) 2026 Brian R. Gunnison
// MIT License
#pragma once

#include "ChimeIDs.h"
#include "dsp/ChimeSynth.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

namespace chime {

class ChimeProcessor : public Steinberg::Vst::AudioEffect {
public:
    ChimeProcessor();

    static Steinberg::FUnknown* createInstance(void*) {
        return static_cast<Steinberg::Vst::IAudioProcessor*>(new ChimeProcessor());
    }

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API terminate() SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setBusArrangements(Steinberg::Vst::SpeakerArrangement* inputs,
                                                     Steinberg::int32 numIns,
                                                     Steinberg::Vst::SpeakerArrangement* outputs,
                                                     Steinberg::int32 numOuts) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessSetup& setup) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32 symbolicSampleSize) SMTG_OVERRIDE;

private:
    void handleParameterChanges(Steinberg::Vst::ProcessData& data);
    void applyNormalizedParam(Steinberg::Vst::ParamID pid, Steinberg::Vst::ParamValue value);
    void handleEvent(const Steinberg::Vst::Event& event);
    void handleAllEvents(Steinberg::Vst::IEventList* events);

    template <typename SampleType>
    void processAudio(Steinberg::Vst::ProcessData& data,
                      SampleType** out,
                      Steinberg::int32 numChannels,
                      Steinberg::int32 numSamples);

    dsp::ChimeSynth synth_{};
    Steinberg::Vst::ParamValue decay_{kDefaultDecay};
    Steinberg::Vst::ParamValue detune_{kDefaultDetune};
    Steinberg::Vst::ParamValue character_{kDefaultCharacter};
    double sampleRate_{44100.0};
    Steinberg::int32 maxBlockSize_{0};
};

} // namespace chime
