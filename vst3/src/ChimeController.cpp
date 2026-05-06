// Copyright (c) 2026 Brian R. Gunnison
// MIT License
#include "ChimeController.h"

#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ustring.h"
#include "vstgui/lib/controls/cautoanimation.h"
#include "vstgui/plugin-bindings/vst3editor.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace chime {
using namespace Steinberg;
using namespace Steinberg::Vst;

namespace {

void addAsciiParameter(ParameterContainer& parameters,
                       const char* title,
                       const char* units,
                       ParamID id,
                       ParamValue defaultValue,
                       int32 stepCount = 0) {
    UString128 parameterTitle;
    UString128 parameterUnits;
    parameterTitle.fromAscii(title);
    parameterUnits.fromAscii(units);
    parameters.addParameter(parameterTitle, parameterUnits, stepCount, defaultValue, ParameterInfo::kCanAutomate, id);
}

bool parseAsciiFloat(TChar* string, double& value, bool& isMilliseconds) {
    UString128 ustring(string);
    char ascii[64]{};
    ustring.toAscii(ascii, static_cast<int32>(sizeof(ascii)));
    for (char& character : ascii) {
        character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    }
    isMilliseconds = std::strstr(ascii, "ms") != nullptr || std::strstr(ascii, "msec") != nullptr;
    char* end = nullptr;
    value = std::strtod(ascii, &end);
    return end != ascii;
}

} // namespace

Steinberg::tresult PLUGIN_API ChimeController::initialize(FUnknown* context) {
    const tresult result = EditControllerEx1::initialize(context);
    if (result != kResultOk) {
        return result;
    }

    addAsciiParameter(parameters, "DECAY", "s", kParamDecay, kDefaultDecay);
    addAsciiParameter(parameters, "DETUNE", "ct", kParamDetune, kDefaultDetune);
    addAsciiParameter(parameters, "Character", "", kParamCharacter, kDefaultCharacter);
    setParamNormalized(kParamDecay, kDefaultDecay);
    setParamNormalized(kParamDetune, kDefaultDetune);
    setParamNormalized(kParamCharacter, kDefaultCharacter);
    return kResultOk;
}

IPlugView* PLUGIN_API ChimeController::createView(FIDString name) {
    if (FIDStringsEqual(name, ViewType::kEditor)) {
        return new VSTGUI::VST3Editor(this, "view", "chime.uidesc");
    }
    return EditControllerEx1::createView(name);
}

Steinberg::tresult PLUGIN_API ChimeController::setComponentState(IBStream* state) {
    if (!state) {
        return kResultFalse;
    }

    IBStreamer streamer(state, kLittleEndian);
    double value = kDefaultDecay;
    if (streamer.readDouble(value)) {
        setParamNormalized(kParamDecay, value);
    }
    value = kDefaultDetune;
    if (streamer.readDouble(value)) {
        setParamNormalized(kParamDetune, value);
    }
    value = kDefaultCharacter;
    if (streamer.readDouble(value)) {
        setParamNormalized(kParamCharacter, value);
    }
    return kResultOk;
}

Steinberg::tresult PLUGIN_API ChimeController::getState(IBStream* state) {
    if (!state) {
        return kResultFalse;
    }

    IBStreamer streamer(state, kLittleEndian);
    streamer.writeDouble(decay_);
    streamer.writeDouble(detune_);
    streamer.writeDouble(character_);
    return kResultOk;
}

Steinberg::tresult PLUGIN_API ChimeController::setState(IBStream* state) {
    return setComponentState(state);
}

Steinberg::tresult PLUGIN_API ChimeController::setParamNormalized(ParamID pid, ParamValue value) {
    if (pid == kParamDecay) {
        decay_ = std::clamp(value, 0.0, 1.0);
    } else if (pid == kParamDetune) {
        detune_ = std::clamp(value, 0.0, 1.0);
    } else if (pid == kParamCharacter) {
        value = normalizedFromCharacterIndex(characterIndexFromNormalized(value));
        character_ = value;
    }
    return EditControllerEx1::setParamNormalized(pid, value);
}

Steinberg::tresult PLUGIN_API ChimeController::getParamStringByValue(ParamID pid,
                                                                         ParamValue valueNormalized,
                                                                         String128 string) {
    if (pid == kParamDecay) {
        UString128 result(string);
        char text[32]{};
        const double seconds = decaySecondsFromNormalized(valueNormalized);
        if (std::isinf(seconds)) {
            std::snprintf(text, sizeof(text), "inf");
        } else if (seconds < 1.0) {
            std::snprintf(text, sizeof(text), "%.0f ms", seconds * 1000.0);
        } else {
            std::snprintf(text, sizeof(text), "%.1f s", seconds);
        }
        result.fromAscii(text);
        return kResultOk;
    }

    if (pid == kParamDetune) {
        UString128 result(string);
        char text[32]{};
        std::snprintf(text, sizeof(text), "%.1f ct", detuneCentsFromNormalized(valueNormalized));
        result.fromAscii(text);
        return kResultOk;
    }

    if (pid == kParamCharacter) {
        UString128 result(string);
        const int index = characterIndexFromNormalized(valueNormalized);
        result.fromAscii(kCharacterNames[static_cast<size_t>(index)]);
        return kResultOk;
    }

    return EditControllerEx1::getParamStringByValue(pid, valueNormalized, string);
}

Steinberg::tresult PLUGIN_API ChimeController::getParamValueByString(ParamID pid,
                                                                         TChar* string,
                                                                         ParamValue& valueNormalized) {
    if (pid == kParamDecay) {
        double parsed = 0.0;
        bool isMilliseconds = false;
        if (!parseAsciiFloat(string, parsed, isMilliseconds)) {
            return kResultFalse;
        }
        if (isMilliseconds) {
            parsed *= 0.001;
        }
        valueNormalized = normalizedFromDecaySeconds(parsed);
        return kResultOk;
    }

    if (pid == kParamDetune) {
        double parsed = 0.0;
        bool isMilliseconds = false;
        if (!parseAsciiFloat(string, parsed, isMilliseconds)) {
            return kResultFalse;
        }
        valueNormalized = normalizedFromDetuneCents(parsed);
        return kResultOk;
    }

    if (pid == kParamCharacter) {
        double parsed = 0.0;
        bool isMilliseconds = false;
        if (!parseAsciiFloat(string, parsed, isMilliseconds)) {
            return kResultFalse;
        }
        valueNormalized = normalizedFromCharacterIndex(static_cast<int>(std::lround(parsed)));
        return kResultOk;
    }

    return EditControllerEx1::getParamValueByString(pid, string, valueNormalized);
}

VSTGUI::CView* ChimeController::verifyView(VSTGUI::CView* view,
                                           const VSTGUI::UIAttributes&,
                                           const VSTGUI::IUIDescription*,
                                           VSTGUI::VST3Editor*) {
    if (auto* animation = dynamic_cast<VSTGUI::CAutoAnimation*>(view)) {
        animation->openWindow();
    }
    return view;
}

} // namespace chime
