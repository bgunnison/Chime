// Copyright (c) 2026 Brian R. Gunnison
// MIT License
#include "ChimeController.h"
#include "ChimeIDs.h"
#include "ChimeProcessor.h"

#include "public.sdk/source/main/pluginfactory.h"

#ifdef CHIME_DEBUG_NAME
#define stringPluginName "Debug Chime"
#else
#define stringPluginName "Chime"
#endif

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace chime;

BEGIN_FACTORY_DEF(kChimeVst3Vendor, kChimeVst3Url, kChimeVst3Email)

    DEF_CLASS2(INLINE_UID_FROM_FUID(kChimeProcessorUID),
               PClassInfo::kManyInstances,
               kVstAudioEffectClass,
               stringPluginName,
               Vst::kDistributable,
               PlugType::kInstrumentSynth,
               kChimeVst3Version,
               kVstVersionString,
               ChimeProcessor::createInstance)

    DEF_CLASS2(INLINE_UID_FROM_FUID(kChimeControllerUID),
               PClassInfo::kManyInstances,
               kVstComponentControllerClass,
               stringPluginName " Controller",
               0,
               "",
               kChimeVst3Version,
               kVstVersionString,
               ChimeController::createInstance)

END_FACTORY
