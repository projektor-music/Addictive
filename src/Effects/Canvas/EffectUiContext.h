/*
  ==============================================================================

    EffectUiContext.h
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Timing/TempoSource.h"
#include "Effects/Patch/EffectsPatch.h"
#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Modulation/ModulationUiState.h"

class PresetSession;

//==============================================================================
/** Everything an effects surface needs; every reference outlives the surfaces built from it. */
struct EffectUiContext
{
    ParameterRegistry& parameters;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;
    EffectsPatch& patch;
    const TempoSource& tempo;
    /** Null in a screenshot entry. */
    ModulationUiState* modulation = nullptr;
    /** Null where nothing may open a window. */
    FloatingLayerComponent* floatingLayer = nullptr;
    /** Null in a screenshot entry, where no effect window offers presets. */
    PresetSession* presetSession = nullptr;
    /** Opens the manual scoped to an anchor; null in a screenshot entry. */
    std::function<void(const juce::String& scope)> openManual;
};
