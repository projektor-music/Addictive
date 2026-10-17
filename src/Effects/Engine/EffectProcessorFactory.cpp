/*
  ==============================================================================

    EffectProcessorFactory.cpp
    Created: 17 Oct 2026 1:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EffectProcessorFactory.h"

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Chorus/ChorusEffect.h"
#include "Effects/Compressor/CompressorEffect.h"
#include "Effects/Delay/DelayEffect.h"
#include "Effects/Distortion/DistortionEffect.h"
#include "Effects/Engine/PassThroughEffect.h"
#include "Effects/Eq/EqEffect.h"
#include "Effects/Filter/FilterEffect.h"
#include "Effects/Reverb/ReverbEffect.h"

//==============================================================================

std::unique_ptr<EffectProcessor> EffectProcessorFactory::create(const int slot, EffectContext& context)
{
    // One case per type, so each effect that gains a processor replaces exactly its own line.
    switch (EffectConfigs::typeOfSlot(slot))
    {
        case EffectType::AudioIn:    return std::make_unique<PassThroughEffect>(slot, context);
        case EffectType::AudioOut:   return std::make_unique<PassThroughEffect>(slot, context);
        case EffectType::Reverb:     return std::make_unique<ReverbEffect>(slot, context);
        case EffectType::Delay:      return std::make_unique<DelayEffect>(slot, context);
        case EffectType::Distortion: return std::make_unique<DistortionEffect>(slot, context);
        case EffectType::Eq:         return std::make_unique<EqEffect>(slot, context);
        case EffectType::Compressor: return std::make_unique<CompressorEffect>(slot, context);
        case EffectType::Chorus:     return std::make_unique<ChorusEffect>(slot, context);
        case EffectType::Filter:     return std::make_unique<FilterEffect>(slot, context);
        case EffectType::None:
        default:                     return std::make_unique<PassThroughEffect>(slot, context);
    }
}
