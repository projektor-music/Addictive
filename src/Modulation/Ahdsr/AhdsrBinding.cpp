/*
  ==============================================================================

    AhdsrBinding.cpp
    Created: 31 Oct 2026 9:12:39am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "AhdsrBinding.h"

#include "Core/Parameters/ParameterConfigs.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

float AhdsrBinding::sustainToLevel(const float value) const
{
    // The floor converts to exactly zero, so a silent sustain needs no special case.
    return sustainInDecibels ? juce::Decibels::decibelsToGain(value, ParameterConfigs::ampEnvSustainMinDb)
                             : value / 100.0f;
}

float AhdsrBinding::levelToSustain(const float level) const
{
    // The floor maps a level of exactly zero to -60 dB rather than to negative infinity.
    return sustainInDecibels ? juce::Decibels::gainToDecibels(level, ParameterConfigs::ampEnvSustainMinDb)
                             : level * 100.0f;
}

AhdsrBinding AhdsrBinding::ampEnvelope()
{
    AhdsrBinding binding;

    binding.parameterIds = { ParameterConfigs::ampEnvAttackID, ParameterConfigs::ampEnvHoldID,
                             ParameterConfigs::ampEnvDecayID, ParameterConfigs::ampEnvSustainID,
                             ParameterConfigs::ampEnvReleaseID, ParameterConfigs::ampEnvAttackTensionID,
                             ParameterConfigs::ampEnvDecayTensionID, ParameterConfigs::ampEnvReleaseTensionID };

    // A parallel list rather than a lookup from the ID, because a target NUMBER and a parameter ID are
    // two independent frozen things: deriving one from the other is what ModulationTargets refuses to do.
    binding.stageTargets = { ModTarget::AmpEnv_Attack, ModTarget::AmpEnv_Hold, ModTarget::AmpEnv_Decay,
                             ModTarget::AmpEnv_Sustain, ModTarget::AmpEnv_Release };

    binding.title = "Amp Envelope";
    binding.manualAnchor = ManualAnchors::ampEnv;

    return binding;
}

AhdsrBinding AhdsrBinding::envelope(const int instance)
{
    AhdsrBinding binding;

    binding.parameterIds = { ParameterConfigs::envAttackID(instance), ParameterConfigs::envHoldID(instance),
                             ParameterConfigs::envDecayID(instance), ParameterConfigs::envSustainID(instance),
                             ParameterConfigs::envReleaseID(instance), ParameterConfigs::envAttackTensionID(instance),
                             ParameterConfigs::envDecayTensionID(instance), ParameterConfigs::envReleaseTensionID(instance) };

    binding.stageTargets = { ModulationTargets::envelopeTarget(instance, ModulationTargets::envAttackOffset),
                             ModulationTargets::envelopeTarget(instance, ModulationTargets::envHoldOffset),
                             ModulationTargets::envelopeTarget(instance, ModulationTargets::envDecayOffset),
                             ModulationTargets::envelopeTarget(instance, ModulationTargets::envSustainOffset),
                             ModulationTargets::envelopeTarget(instance, ModulationTargets::envReleaseOffset) };

    binding.title = "Env " + juce::String(instance + 1);
    binding.manualAnchor = ManualAnchors::envelope;
    binding.sustainInDecibels = false;
    binding.source = ModulationTargets::envelopeSource(instance);

    return binding;
}
