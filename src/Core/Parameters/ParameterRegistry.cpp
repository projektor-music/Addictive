/*
  ==============================================================================

    ParameterRegistry.cpp
    Created: 29 Nov 2025 11:45:31am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ParameterRegistry.h"
#include "ParameterFormats.h"
#include "Core/Parameters/DelayTimeMapping.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "Core/Parameters/MixConfigs.h"

//==============================================================================

namespace
{
    /**
        Builds one envelope time's range: `minMs` to the shared 16-second maximum, at the shared
        interval, skewed so half travel lands on the shared centre.

        The minimum is the only thing that varies between the four times -- hold reaches 0 where the
        others floor above it -- so everything else is shared by construction rather than by four
        copies of it staying in step.

        Lives here rather than in ParameterConfigs.h because that file states ranges as separate
        min/max/step numbers and deliberately vends no range objects; building one is the registry's
        job.
    */
    juce::NormalisableRange<float> makeEnvelopeTimeRange(float minMs)
    {
        juce::NormalisableRange<float> range(minMs, ParameterConfigs::ampEnvTimeMaxMs,
                                             ParameterConfigs::ampEnvTimeStepMs);
        range.setSkewForCentre(ParameterConfigs::ampEnvTimeCentreMs);
        return range;
    }

    /**
        How many decimal places a value snapping to `step` needs in order to print what it stores.

        The relationship this expresses is authored, not arithmetic: a value that snaps finer than
        it displays makes the shown number stop matching the stored one, so the step is what decides
        the display and not the other way round. Deriving it here is what keeps the two from being
        two numbers in two files that happen to agree.

        Assumes a step that is a power of ten, which every parameter here uses. Counting places by
        multiplying by ten until the step reaches 1 looks simpler and is wrong: 0.01f is stored a
        hair *below* a hundredth, so it takes three multiplications to get there and reports three
        places where it means two. Rounding a logarithm has no such edge.
    */
    int decimalsForStep(float step)
    {
        if (step <= 0.0f)
            return 0;

        return juce::jlimit(0, 7, juce::roundToInt(-std::log10((double) step)));
    }

    /**
        Constructs a parameter and publishes its address into `selfRef` in the same step.

        Every parameter below goes through this rather than calling std::make_unique directly, so
        the publish cannot be forgotten. A cell left empty is a parser with no fallback to reach
        for, and nothing -- not the compiler, not a test of the parameter itself -- would catch it.

        @param selfRef the cell to publish this parameter's address into, filled in on return.
        @param args    forwarded verbatim to ParamType's constructor.
    */
    template <typename ParamType, typename... Args>
    std::unique_ptr<ParamType> makeParameter(const ParameterFormats::SelfRef& selfRef, Args&&... args)
    {
        auto parameter = std::make_unique<ParamType>(std::forward<Args>(args)...);
        selfRef->store(parameter.get());

        return parameter;
    }

    /** One effect row's printing and parsing, chosen by its unit; hertz and milliseconds print adaptively. */
    juce::AudioParameterFloatAttributes effectAttributes(const EffectParameterSpec& spec,
                                                         const ParameterFormats::SelfRef& selfRef,
                                                         const TempoSource& tempo)
    {
        using Unit = ParameterFormats::Unit;

        switch (spec.unit)
        {
            case Unit::Milliseconds: return ParameterFormats::milliseconds(selfRef, tempo, ParameterFormats::adaptiveDecimals);
            case Unit::Hertz:        return ParameterFormats::hertz(selfRef, ParameterFormats::adaptiveDecimals);
            case Unit::Decibels:     return ParameterFormats::decibels(selfRef, decimalsForStep(spec.step));
            case Unit::Percent:      return ParameterFormats::percent(selfRef, decimalsForStep(spec.step));
            case Unit::Semitones:    return ParameterFormats::semitones(selfRef, decimalsForStep(spec.step));
            default:                 return ParameterFormats::normalised(selfRef, decimalsForStep(spec.step));
        }
    }

    /**
        A delay Time row's printing and parsing, in whatever time mode `modeCell` points at.

        An empty cell prints and parses in milliseconds, which is the time mode's default.
    */
    juce::AudioParameterFloatAttributes delayTimeAttributes(const ParameterFormats::SelfRef& selfRef,
                                                            const std::shared_ptr<std::atomic<const std::atomic<float>*>>& modeCell)
    {
        const auto modeOf = [modeCell]
        {
            if (const auto* mode = modeCell->load())
                return (DelayTimeMode) juce::roundToInt(mode->load());

            return DelayTimeMode::Milliseconds;
        };

        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([modeOf](float value, int)
            {
                return DelayTimeMapping::format(modeOf(), value);
            })
            .withValueFromStringFunction([modeOf, selfRef](const juce::String& text)
            {
                if (const auto parsed = DelayTimeMapping::parse(modeOf(), text))
                    return *parsed;

                // The value already there, as every other parser here falls back to.
                if (auto* parameter = selfRef->load())
                    return parameter->getValue();

                return 0.5f;
            });
    }
}

ParameterRegistry::ParameterRegistry(juce::AudioProcessor& processor, const TempoSource& tempo)
    : tempoSource(tempo), apvts(processor, nullptr, ParameterConfigs::parameterTreeID, createParameterLayout(tempo))
{
}

ParameterRegistry::ParameterRegistry(juce::AudioProcessor& processor, const TempoSource& tempo, juce::UndoManager* undoManager)
    : tempoSource(tempo), apvts(processor, undoManager, ParameterConfigs::parameterTreeID, createParameterLayout(tempo))
{
}

void ParameterRegistry::resetAllToDefault()
{
    for (auto* parameter : apvts.processor.getParameters())
        parameter->setValueNotifyingHost(parameter->getDefaultValue());
}

void ParameterRegistry::resetScopeToDefault(const ParameterScope scope)
{
    // Walks the scope table rather than the processor's parameter list, which is the one difference
    // from resetAllToDefault(): a parameter this registry never registered has no scope, so it can
    // only be reached by the reset that takes everything.
    for (const auto& [parameterName, parameterScope] : parameterScopes)
        if (parameterScope == scope)
            if (auto* parameter = apvts.getParameter(parameterName))
                parameter->setValueNotifyingHost(parameter->getDefaultValue());
}

std::optional<ParameterScope> ParameterRegistry::getScope(const juce::String& parameterName) const
{
    for (const auto& [name, scope] : parameterScopes)
        if (name == parameterName)
            return scope;

    return std::nullopt;
}

juce::StringArray ParameterRegistry::getParameterIds(const ParameterScope scope) const
{
    juce::StringArray ids;

    for (const auto& [parameterName, parameterScope] : parameterScopes)
        if (parameterScope == scope)
            ids.add(parameterName);

    return ids;
}

const TempoSource& ParameterRegistry::getTempoSource() const
{
    return tempoSource;
}

void ParameterRegistry::bindModeSources(const DomainStateRegistry& domainState)
{
    const auto optionHandle = domainState.resolve(EffectConfigs::optionID);

    for (const auto& [slot, cell] : delayTimeModeCells)
        cell->store(domainState.getRawPointer(optionHandle, slot));
}

juce::AudioProcessorValueTreeState& ParameterRegistry::getAudioProcessorValueTreeState() 
{
	return apvts;
}

float ParameterRegistry::getParameterValue(const juce::String& parameterName) const
{
    return apvts.getRawParameterValue(parameterName)->load();
}

std::atomic<float>* ParameterRegistry::getRawParameterPointer(const juce::String& parameterName) const
{
    return apvts.getRawParameterValue(parameterName);
}


juce::AudioProcessorValueTreeState::ParameterLayout ParameterRegistry::createParameterLayout(const TempoSource& tempo)
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;

    // Every parameter goes through this rather than parameters.push_back() directly, so a scope
    // cannot be forgotten -- the same reason makeParameter() exists one call inward. The ID is read
    // back off the constructed parameter rather than passed again, so the table cannot name a
    // different parameter than the one it scopes.
    const auto push = [this, &parameters](const ParameterScope scope,
                                          std::unique_ptr<juce::RangedAudioParameter> parameter)
    {
        parameterScopes.emplace_back(parameter->paramID, scope);
        parameters.push_back(std::move(parameter));
    };

    // No harmonics here. Both arrays -- 512 volumes and 512 phases, 1,024 of the 1,038 parameters
    // this function used to register -- became domain state on 2026-08-28, which is the entire
    // reason that tier exists: they are modulatable-only, and no host was ever going to automate
    // them. What is left is the fourteen a host genuinely wants.

    //parameter ordering reflects function call ordering.
    juce::String octaveName = ParameterConfigs::octaveID;
    juce::String semitoneName = ParameterConfigs::semitoneID;
    juce::String centName = ParameterConfigs::centID;
    juce::String coarsePitchName = ParameterConfigs::coarsePitchID;
    juce::String frequencyOffsetName = ParameterConfigs::frequencyOffsetID;

    int octaveMin = ParameterConfigs::octaveMin;
    int semitoneMin = ParameterConfigs::semitoneMin;
    int centMin = ParameterConfigs::centMin;
    float coarsePitchMin = ParameterConfigs::coarsePitchMin;
    int frequencyOffsetMin = ParameterConfigs::frequencyOffsetMin;

    int octaveMax = ParameterConfigs::octaveMax;
    int semitoneMax = ParameterConfigs::semitoneMax;
    int centMax = ParameterConfigs::centMax;
    float coarsePitchMax = ParameterConfigs::coarsePitchMax;
    int frequencyOffsetMax = ParameterConfigs::frequencyOffsetMax;

    float coarsePitchStep = ParameterConfigs::coarsePitchStep;

    int octaveDefault = ParameterConfigs::octaveDefault;
    int semitoneDefault = ParameterConfigs::semitoneDefault;
    int centDefault = ParameterConfigs::centDefault;
    float coarsePitchDefault = ParameterConfigs::coarsePitchDefault;
    int frequencyOffsetDefault = ParameterConfigs::frequencyOffsetDefault;

    // Every generator's tuning, generator 1's under its frozen flat names.
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        const auto scope = oscillatorScope(generator);

        auto octaveSelfRef = ParameterFormats::makeSelfRef();
        push(scope,
             makeParameter<juce::AudioParameterInt>(octaveSelfRef, juce::ParameterID(ParameterConfigs::generatorID(generator, octaveName)), ParameterConfigs::generatorDisplayName(generator, "Octave"), octaveMin, octaveMax, octaveDefault,
                                                    ParameterFormats::integerUnit(octaveSelfRef, ParameterFormats::Unit::Octaves)));
        auto semitoneSelfRef = ParameterFormats::makeSelfRef();
        push(scope,
             makeParameter<juce::AudioParameterInt>(semitoneSelfRef, juce::ParameterID(ParameterConfigs::generatorID(generator, semitoneName)), ParameterConfigs::generatorDisplayName(generator, "Semitone"), semitoneMin, semitoneMax, semitoneDefault,
                                                    ParameterFormats::integerUnit(semitoneSelfRef, ParameterFormats::Unit::Semitones)));
        auto centSelfRef = ParameterFormats::makeSelfRef();
        push(scope,
             makeParameter<juce::AudioParameterInt>(centSelfRef, juce::ParameterID(ParameterConfigs::generatorID(generator, centName)), ParameterConfigs::generatorDisplayName(generator, "Cent"), centMin, centMax, centDefault,
                                                    ParameterFormats::integerUnit(centSelfRef, ParameterFormats::Unit::Cents)));

        // Built from an explicit NormalisableRange rather than the min/max/default AudioParameterFloat
        // constructor, which is the one that supplies an interval of 0.01 of its own accord. The value is
        // the same either way; stating it here is what stops it being a JUCE default nobody can see.
        juce::NormalisableRange<float> coarsePitchRange(coarsePitchMin, coarsePitchMax, coarsePitchStep);
        auto coarsePitchSelfRef = ParameterFormats::makeSelfRef();
        push(scope,
             makeParameter<juce::AudioParameterFloat>(coarsePitchSelfRef, juce::ParameterID(ParameterConfigs::generatorID(generator, coarsePitchName)), ParameterConfigs::generatorDisplayName(generator, "Coarse Pitch"), coarsePitchRange, coarsePitchDefault,
                                                      ParameterFormats::semitones(coarsePitchSelfRef, decimalsForStep(coarsePitchStep))));
        auto frequencyOffsetSelfRef = ParameterFormats::makeSelfRef();
        push(scope,
             makeParameter<juce::AudioParameterInt>(frequencyOffsetSelfRef, juce::ParameterID(ParameterConfigs::generatorID(generator, frequencyOffsetName)), ParameterConfigs::generatorDisplayName(generator, "Frequency Offset"), frequencyOffsetMin, frequencyOffsetMax, frequencyOffsetDefault,
                                                    ParameterFormats::integerUnit(frequencyOffsetSelfRef, ParameterFormats::Unit::Hertz)));
    }

    // The anchor amplitude envelope. Appended after the tuning group rather than slotted among it, so
    // the list keeps reflecting call order: pitch resolves what frequency a note plays at, then
    // amplitude shapes what comes out of it. Position is only what the host *lists* parameters in --
    // it is not what identifies them, because the VST3 wrapper derives each parameter's host-side ID
    // by hashing its string ID, so appending here cannot repoint existing automation.
    juce::String ampEnvAttackName = ParameterConfigs::ampEnvAttackID;
    juce::String ampEnvHoldName = ParameterConfigs::ampEnvHoldID;
    juce::String ampEnvDecayName = ParameterConfigs::ampEnvDecayID;
    juce::String ampEnvSustainName = ParameterConfigs::ampEnvSustainID;
    juce::String ampEnvReleaseName = ParameterConfigs::ampEnvReleaseID;

    // Every envelope time prints three significant digits, keeping the fields short, while the 0.01 ms
    // step keeps short times exact. The tempo reaches only these four: a note value is a duration,
    // and nothing else in the plugin measures one.
    const int ampEnvTimeDecimals = ParameterFormats::adaptiveDecimals;

    auto ampEnvAttackSelfRef = ParameterFormats::makeSelfRef();
    push(ParameterScope::Modulation,
         makeParameter<juce::AudioParameterFloat>(ampEnvAttackSelfRef, juce::ParameterID(ampEnvAttackName), "Attack", makeEnvelopeTimeRange(ParameterConfigs::ampEnvAttackMinMs), ParameterConfigs::ampEnvAttackDefaultMs,
                                                  ParameterFormats::milliseconds(ampEnvAttackSelfRef, tempo, ampEnvTimeDecimals)));
    auto ampEnvHoldSelfRef = ParameterFormats::makeSelfRef();
    push(ParameterScope::Modulation,
         makeParameter<juce::AudioParameterFloat>(ampEnvHoldSelfRef, juce::ParameterID(ampEnvHoldName), "Hold", makeEnvelopeTimeRange(ParameterConfigs::ampEnvHoldMinMs), ParameterConfigs::ampEnvHoldDefaultMs,
                                                  ParameterFormats::milliseconds(ampEnvHoldSelfRef, tempo, ampEnvTimeDecimals)));
    auto ampEnvDecaySelfRef = ParameterFormats::makeSelfRef();
    push(ParameterScope::Modulation,
         makeParameter<juce::AudioParameterFloat>(ampEnvDecaySelfRef, juce::ParameterID(ampEnvDecayName), "Decay", makeEnvelopeTimeRange(ParameterConfigs::ampEnvDecayMinMs), ParameterConfigs::ampEnvDecayDefaultMs,
                                                  ParameterFormats::milliseconds(ampEnvDecaySelfRef, tempo, ampEnvTimeDecimals)));

    // Sustain is a level, not a time, so it shares neither the range factory above nor the tension
    // range below: decibels over a skewed scale, where the floor means silence.
    juce::NormalisableRange<float> ampEnvSustainRange(ParameterConfigs::ampEnvSustainMinDb, ParameterConfigs::ampEnvSustainMaxDb, ParameterConfigs::ampEnvSustainStepDb);

    // Skewed even though the scale is already logarithmic: decibels fix a linear gain control
    // spending its travel where the ear hears nothing, but they leave every decibel equally wide,
    // and a decibel near 0 matters far more than one near the floor. Anchoring half the travel on
    // -6 dB -- half the perceived volume -- moves the resolution to where notes actually sit.
    ampEnvSustainRange.setSkewForCentre(ParameterConfigs::ampEnvSustainCentreDb);
    auto ampEnvSustainSelfRef = ParameterFormats::makeSelfRef();
    push(ParameterScope::Modulation,
         makeParameter<juce::AudioParameterFloat>(ampEnvSustainSelfRef, juce::ParameterID(ampEnvSustainName), "Sustain", ampEnvSustainRange, ParameterConfigs::ampEnvSustainDefaultDb,
                                                  ParameterFormats::decibels(ampEnvSustainSelfRef, decimalsForStep(ParameterConfigs::ampEnvSustainStepDb))));

    auto ampEnvReleaseSelfRef = ParameterFormats::makeSelfRef();
    push(ParameterScope::Modulation,
         makeParameter<juce::AudioParameterFloat>(ampEnvReleaseSelfRef, juce::ParameterID(ampEnvReleaseName), "Release", makeEnvelopeTimeRange(ParameterConfigs::ampEnvReleaseMinMs), ParameterConfigs::ampEnvReleaseDefaultMs,
                                                  ParameterFormats::milliseconds(ampEnvReleaseSelfRef, tempo, ampEnvTimeDecimals)));

    // One range for all three tensions, built once for the same reason the harmonic ranges are: they
    // are the same quantity measured on the same scale, and only the stage they bend differs.
    juce::NormalisableRange<float> ampEnvTensionRange(ParameterConfigs::ampEnvTensionMin, ParameterConfigs::ampEnvTensionMax, ParameterConfigs::ampEnvTensionStep);
    juce::String ampEnvAttackTensionName = ParameterConfigs::ampEnvAttackTensionID;
    juce::String ampEnvDecayTensionName = ParameterConfigs::ampEnvDecayTensionID;
    juce::String ampEnvReleaseTensionName = ParameterConfigs::ampEnvReleaseTensionID;

    // "Curve" rather than "Tension" in the display names: tension is what the code calls the
    // number, curve is what a user watches it do to the stage's shape.
    const int ampEnvTensionDecimals = decimalsForStep(ParameterConfigs::ampEnvTensionStep);

    auto ampEnvAttackTensionSelfRef = ParameterFormats::makeSelfRef();
    push(ParameterScope::Modulation,
         makeParameter<juce::AudioParameterFloat>(ampEnvAttackTensionSelfRef, juce::ParameterID(ampEnvAttackTensionName), "Attack Curve", ampEnvTensionRange, ParameterConfigs::ampEnvTensionDefault,
                                                  ParameterFormats::normalised(ampEnvAttackTensionSelfRef, ampEnvTensionDecimals)));
    auto ampEnvDecayTensionSelfRef = ParameterFormats::makeSelfRef();
    push(ParameterScope::Modulation,
         makeParameter<juce::AudioParameterFloat>(ampEnvDecayTensionSelfRef, juce::ParameterID(ampEnvDecayTensionName), "Decay Curve", ampEnvTensionRange, ParameterConfigs::ampEnvTensionDefault,
                                                  ParameterFormats::normalised(ampEnvDecayTensionSelfRef, ampEnvTensionDecimals)));
    auto ampEnvReleaseTensionSelfRef = ParameterFormats::makeSelfRef();
    push(ParameterScope::Modulation,
         makeParameter<juce::AudioParameterFloat>(ampEnvReleaseTensionSelfRef, juce::ParameterID(ampEnvReleaseTensionName), "Release Curve", ampEnvTensionRange, ParameterConfigs::ampEnvTensionDefault,
                                                  ParameterFormats::normalised(ampEnvReleaseTensionSelfRef, ampEnvTensionDecimals)));

    // The drawable LFO's free rate. Skewed the same way the two decibel levels are, and for the same
    // reason: half the control should land on the value the parameter spends most of its life at,
    // which for a rate is a moderate wobble rather than the middle of 0.01 and 40.
    juce::NormalisableRange<float> lfo1RateRange(ParameterConfigs::lfo1RateMinHz, ParameterConfigs::lfo1RateMaxHz, ParameterConfigs::lfo1RateStepHz);
    lfo1RateRange.setSkewForCentre(ParameterConfigs::lfo1RateCentreHz);

    for (int instance = 0; instance < Constants::modulatorInstanceCap; ++instance)
    {
        auto lfoRateSelfRef = ParameterFormats::makeSelfRef();
        push(ParameterScope::Modulation,
             makeParameter<juce::AudioParameterFloat>(lfoRateSelfRef, juce::ParameterID(ParameterConfigs::lfoRateID(instance)), "LFO " + juce::String(instance + 1) + " Rate", lfo1RateRange, ParameterConfigs::lfo1RateDefaultHz,
                                                      ParameterFormats::hertz(lfoRateSelfRef, decimalsForStep(ParameterConfigs::lfo1RateStepHz))));
    }

    // The added envelopes share the anchor's times and tensions, and differ in reading sustain as a percentage.
    juce::NormalisableRange<float> envSustainRange(ParameterConfigs::envSustainMinPercent, ParameterConfigs::envSustainMaxPercent, ParameterConfigs::envSustainStepPercent);

    for (int instance = 0; instance < Constants::modulatorInstanceCap; ++instance)
    {
        const auto displayName = "Env " + juce::String(instance + 1) + " ";

        const auto pushTime = [&](const juce::String& id, const juce::String& stage, const float minMs, const float defaultMs)
        {
            auto selfRef = ParameterFormats::makeSelfRef();
            push(ParameterScope::Modulation,
                 makeParameter<juce::AudioParameterFloat>(selfRef, juce::ParameterID(id), displayName + stage, makeEnvelopeTimeRange(minMs), defaultMs,
                                                          ParameterFormats::milliseconds(selfRef, tempo, ampEnvTimeDecimals)));
        };

        const auto pushTension = [&](const juce::String& id, const juce::String& stage)
        {
            auto selfRef = ParameterFormats::makeSelfRef();
            push(ParameterScope::Modulation,
                 makeParameter<juce::AudioParameterFloat>(selfRef, juce::ParameterID(id), displayName + stage + " Curve", ampEnvTensionRange, ParameterConfigs::ampEnvTensionDefault,
                                                          ParameterFormats::normalised(selfRef, ampEnvTensionDecimals)));
        };

        pushTime(ParameterConfigs::envAttackID(instance), "Attack", ParameterConfigs::ampEnvAttackMinMs, ParameterConfigs::ampEnvAttackDefaultMs);
        pushTime(ParameterConfigs::envHoldID(instance), "Hold", ParameterConfigs::ampEnvHoldMinMs, ParameterConfigs::ampEnvHoldDefaultMs);
        pushTime(ParameterConfigs::envDecayID(instance), "Decay", ParameterConfigs::ampEnvDecayMinMs, ParameterConfigs::ampEnvDecayDefaultMs);

        auto sustainSelfRef = ParameterFormats::makeSelfRef();
        push(ParameterScope::Modulation,
             makeParameter<juce::AudioParameterFloat>(sustainSelfRef, juce::ParameterID(ParameterConfigs::envSustainID(instance)), displayName + "Sustain", envSustainRange, ParameterConfigs::envSustainDefaultPercent,
                                                      ParameterFormats::percent(sustainSelfRef, decimalsForStep(ParameterConfigs::envSustainStepPercent))));

        pushTime(ParameterConfigs::envReleaseID(instance), "Release", ParameterConfigs::ampEnvReleaseMinMs, ParameterConfigs::ampEnvReleaseDefaultMs);

        pushTension(ParameterConfigs::envAttackTensionID(instance), "Attack");
        pushTension(ParameterConfigs::envDecayTensionID(instance), "Decay");
        pushTension(ParameterConfigs::envReleaseTensionID(instance), "Release");
    }

    // The oscillator's output level. Built exactly like sustain above -- same range, same skew
    // anchor, same unit -- because it is the same quantity, and the two constant sets are separate
    // only so one could later move without dragging the other with it.
    juce::String oscVolumeName = ParameterConfigs::oscVolumeID;
    juce::NormalisableRange<float> oscVolumeRange(ParameterConfigs::oscVolumeMinDb, ParameterConfigs::oscVolumeMaxDb, ParameterConfigs::oscVolumeStepDb);
    oscVolumeRange.setSkewForCentre(ParameterConfigs::oscVolumeCentreDb);
    juce::NormalisableRange<float> basicsPhaseRange(ParameterConfigs::basicsPhaseMin, ParameterConfigs::basicsPhaseMax, ParameterConfigs::basicsPhaseStep);
    juce::NormalisableRange<float> basicsRandomizeRange(ParameterConfigs::basicsRandomizeMin, ParameterConfigs::basicsRandomizeMax, ParameterConfigs::basicsRandomizeStep);

    // The five insert blocks, eight parameters each. Appended last, and built in a loop where every
    // group above is written out by hand -- the difference is that these forty differ only by an
    // index, so writing them out would be forty near-identical lines with forty chances to paste the
    // wrong ID into the wrong name.
    //
    // Every block is declared whether or not anything ever occupies it. A host fixes its parameter
    // count at instantiation, so a block allocated on placement is not a thing that can exist; the
    // cost of an unoccupied block is an inert lane in the automation list.
    // Three ranges rather than one shared object: the three targets have different ceilings, because
    // depth past 100 % means something different to each of them. Volume can only attenuate, so it
    // keeps 100; phase and ratio both have somewhere to go.
    juce::NormalisableRange<float> insertDepthVolumeRange(ParameterConfigs::insertDepthMin, ParameterConfigs::insertDepthVolumeMax, ParameterConfigs::insertDepthStep);
    juce::NormalisableRange<float> insertDepthPhaseRange(ParameterConfigs::insertDepthMin, ParameterConfigs::insertDepthPhaseMax, ParameterConfigs::insertDepthStep);
    juce::NormalisableRange<float> insertDepthRatioRange(ParameterConfigs::insertDepthMin, ParameterConfigs::insertDepthRatioMax, ParameterConfigs::insertDepthStep);
    juce::NormalisableRange<float> insertParamRange(ParameterConfigs::insertParamMin, ParameterConfigs::insertParamMax);

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        const auto scope = oscillatorScope(generator);

        auto oscVolumeSelfRef = ParameterFormats::makeSelfRef();
        push(scope,
             makeParameter<juce::AudioParameterFloat>(oscVolumeSelfRef, juce::ParameterID(ParameterConfigs::generatorID(generator, oscVolumeName)), ParameterConfigs::generatorDisplayName(generator, "Output Volume"), oscVolumeRange, ParameterConfigs::oscVolumeDefaultDb,
                                                      ParameterFormats::decibels(oscVolumeSelfRef, decimalsForStep(ParameterConfigs::oscVolumeStepDb))));

        // The harmonic chain's locked slot. Appended last for the same reason the envelope was appended
        // after the tuning group: the list keeps reflecting call order, and position is not what
        // identifies a parameter to a host.
        auto basicsPhaseSelfRef = ParameterFormats::makeSelfRef();
        push(scope,
             makeParameter<juce::AudioParameterFloat>(basicsPhaseSelfRef, juce::ParameterID(ParameterConfigs::generatorID(generator, ParameterConfigs::basicsPhaseID)), ParameterConfigs::generatorDisplayName(generator, "Harmonic Phase"), basicsPhaseRange, ParameterConfigs::basicsPhaseDefault,
                                                      ParameterFormats::degrees(basicsPhaseSelfRef, decimalsForStep(ParameterConfigs::basicsPhaseStep))));

        auto basicsRandomizeSelfRef = ParameterFormats::makeSelfRef();
        push(scope,
             makeParameter<juce::AudioParameterFloat>(basicsRandomizeSelfRef, juce::ParameterID(ParameterConfigs::generatorID(generator, ParameterConfigs::basicsRandomizeID)), ParameterConfigs::generatorDisplayName(generator, "Phase Randomization"), basicsRandomizeRange, ParameterConfigs::basicsRandomizeDefault,
                                                      ParameterFormats::percent(basicsRandomizeSelfRef, decimalsForStep(ParameterConfigs::basicsRandomizeStep))));

        // Normalised, which here means "no suffix": a count of partials is a bare number, and the unit
        // exists to say what a value is measured in rather than to decorate it.
        auto basicsCountSelfRef = ParameterFormats::makeSelfRef();
        push(scope,
             makeParameter<juce::AudioParameterInt>(basicsCountSelfRef, juce::ParameterID(ParameterConfigs::generatorID(generator, ParameterConfigs::basicsCountID)), ParameterConfigs::generatorDisplayName(generator, "Harmonic Count"), ParameterConfigs::basicsCountMin, ParameterConfigs::basicsCountMax, ParameterConfigs::basicsCountDefault,
                                                    ParameterFormats::integerUnit(basicsCountSelfRef, ParameterFormats::Unit::Normalised)));

        for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
        {
            auto depthVolumeSelfRef = ParameterFormats::makeSelfRef();
            push(scope,
                 makeParameter<juce::AudioParameterFloat>(depthVolumeSelfRef, juce::ParameterID(ParameterConfigs::insertDepthVolumeID(generator, block)), ParameterConfigs::generatorDisplayName(generator, ParameterConfigs::insertDepthVolumeDisplayName(block)), insertDepthVolumeRange, ParameterConfigs::insertDepthDefault,
                                                          ParameterFormats::percent(depthVolumeSelfRef, 0)));

            auto depthPhaseSelfRef = ParameterFormats::makeSelfRef();
            push(scope,
                 makeParameter<juce::AudioParameterFloat>(depthPhaseSelfRef, juce::ParameterID(ParameterConfigs::insertDepthPhaseID(generator, block)), ParameterConfigs::generatorDisplayName(generator, ParameterConfigs::insertDepthPhaseDisplayName(block)), insertDepthPhaseRange, ParameterConfigs::insertDepthDefault,
                                                          ParameterFormats::percent(depthPhaseSelfRef, 0)));

            auto depthRatioSelfRef = ParameterFormats::makeSelfRef();
            push(scope,
                 makeParameter<juce::AudioParameterFloat>(depthRatioSelfRef, juce::ParameterID(ParameterConfigs::insertDepthRatioID(generator, block)), ParameterConfigs::generatorDisplayName(generator, ParameterConfigs::insertDepthRatioDisplayName(block)), insertDepthRatioRange, ParameterConfigs::insertDepthDefault,
                                                          ParameterFormats::percent(depthRatioSelfRef, 0)));

            // Normalised, which here means "no suffix", because the block genuinely does not know what
            // the value measures -- that is the occupying effect's to say, and it says it on its own
            // editor rather than in the host's automation list.
            for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
            {
                auto paramSelfRef = ParameterFormats::makeSelfRef();
                push(scope,
                     makeParameter<juce::AudioParameterFloat>(paramSelfRef, juce::ParameterID(ParameterConfigs::insertParamID(generator, block, index)), ParameterConfigs::generatorDisplayName(generator, ParameterConfigs::insertParamDisplayName(block, index)), insertParamRange, ParameterConfigs::insertParamDefault,
                                                              ParameterFormats::normalised(paramSelfRef, ParameterConfigs::insertParamDecimals)));
            }
        }
    }

    // The keyboard strip's two wheels, Global because they belong to no one component.
    juce::NormalisableRange<float> pitchBendRange(ParameterConfigs::pitchBendMin, ParameterConfigs::pitchBendMax, ParameterConfigs::pitchBendStep);
    auto pitchBendSelfRef = ParameterFormats::makeSelfRef();
    push(ParameterScope::Global,
         makeParameter<juce::AudioParameterFloat>(pitchBendSelfRef, juce::ParameterID(ParameterConfigs::pitchBendID), "Pitch Bend", pitchBendRange, ParameterConfigs::pitchBendDefault,
                                                  ParameterFormats::normalised(pitchBendSelfRef, decimalsForStep(ParameterConfigs::pitchBendStep))));

    juce::NormalisableRange<float> modWheelRange(ParameterConfigs::modWheelMin, ParameterConfigs::modWheelMax, ParameterConfigs::modWheelStep);
    auto modWheelSelfRef = ParameterFormats::makeSelfRef();
    push(ParameterScope::Global,
         makeParameter<juce::AudioParameterFloat>(modWheelSelfRef, juce::ParameterID(ParameterConfigs::modWheelID), "Mod Wheel", modWheelRange, ParameterConfigs::modWheelDefault,
                                                  ParameterFormats::normalised(modWheelSelfRef, decimalsForStep(ParameterConfigs::modWheelStep))));

    // Skewed so half its travel covers the first 500 ms, where most glides live.
    juce::NormalisableRange<float> glideTimeRange(ParameterConfigs::glideTimeMinMs, ParameterConfigs::glideTimeMaxMs, ParameterConfigs::glideTimeStepMs);
    glideTimeRange.setSkewForCentre(ParameterConfigs::glideTimeCentreMs);
    auto glideTimeSelfRef = ParameterFormats::makeSelfRef();
    push(ParameterScope::Global,
         makeParameter<juce::AudioParameterFloat>(glideTimeSelfRef, juce::ParameterID(ParameterConfigs::glideTimeID), "Glide", glideTimeRange, ParameterConfigs::glideTimeDefaultMs,
                                                  ParameterFormats::milliseconds(glideTimeSelfRef, tempo, ParameterFormats::adaptiveDecimals)));

    // Every effect instance's own parameters, then its cable gains, slot by slot. Every slot is
    // registered whether or not anything occupies it, for the same reason the insert blocks are.
    juce::NormalisableRange<float> cableGainRange(EffectParameterSpecs::cableGainMinDb, EffectParameterSpecs::cableGainMaxDb,
                                                  EffectParameterSpecs::cableGainStepDb);
    cableGainRange.setSkewForCentre(EffectParameterSpecs::cableGainCentreDb);

    for (const auto& typeInfo : EffectConfigs::types)
    {
        for (int set = 0; set < typeInfo.instanceCap; ++set)
        {
            const int slot = EffectConfigs::slotOf(typeInfo.type, set);
            const auto& table = EffectParameterSpecs::specsFor(typeInfo.type);

            ModeCell modeCell;

            if (typeInfo.type == EffectType::Delay)
            {
                modeCell = std::make_shared<std::atomic<const std::atomic<float>*>>(nullptr);
                delayTimeModeCells.emplace_back(slot, modeCell);
            }

            for (int index = 0; index < (int) table.size(); ++index)
            {
                const auto& spec = table[(size_t) index];

                juce::NormalisableRange<float> range(spec.min, spec.max, spec.step);

                if (! juce::exactlyEqual(spec.skewCentre, EffectParameterSpecs::noSkew))
                    range.setSkewForCentre(spec.skewCentre);

                auto selfRef = ParameterFormats::makeSelfRef();
                const juce::ParameterID id(EffectParameterSpecs::parameterId(slot, index));
                const auto name = EffectParameterSpecs::parameterName(slot, index);

                push(ParameterScope::Effects,
                     makeParameter<juce::AudioParameterFloat>(selfRef, id, name, range, spec.defaultValue,
                                                              spec.isDelayTime ? delayTimeAttributes(selfRef, modeCell)
                                                                               : effectAttributes(spec, selfRef, tempo)));
            }

            const auto pushCableGain = [&](const bool isOutput, const int node, const int cable)
            {
                auto selfRef = ParameterFormats::makeSelfRef();
                push(ParameterScope::Effects,
                     makeParameter<juce::AudioParameterFloat>(selfRef,
                                                              juce::ParameterID(EffectParameterSpecs::cableGainId(slot, isOutput, node, cable)),
                                                              EffectParameterSpecs::cableGainName(slot, isOutput, node, cable),
                                                              cableGainRange, EffectParameterSpecs::cableGainDefaultDb,
                                                              ParameterFormats::decibels(selfRef, decimalsForStep(EffectParameterSpecs::cableGainStepDb))));
            };

            for (int node = 0; node < typeInfo.inputNodes; ++node)
                for (int cable = 0; cable < EffectConfigs::cablesPerNode; ++cable)
                    pushCableGain(false, node, cable);

            for (int node = 0; node < typeInfo.outputNodes; ++node)
                for (int cable = 0; cable < EffectConfigs::cablesPerNode; ++cable)
                    pushCableGain(true, node, cable);
        }
    }

    // The matrix's two halves, then each channel's three continuous controls.
    juce::NormalisableRange<float> levelRange(MixConfigs::levelMin, MixConfigs::levelMax, MixConfigs::levelStep);
    juce::NormalisableRange<float> channelVolumeRange(MixConfigs::volumeMinDb, MixConfigs::volumeMaxDb, MixConfigs::volumeStepDb);
    channelVolumeRange.setSkewForCentre(MixConfigs::volumeCentreDb);
    juce::NormalisableRange<float> channelWidthRange(MixConfigs::widthMin, MixConfigs::widthMax, MixConfigs::levelStep);

    const auto pushPercent = [&](const juce::String& id, const juce::String& name,
                                 const juce::NormalisableRange<float>& range, const float defaultValue)
    {
        auto selfRef = ParameterFormats::makeSelfRef();
        push(ParameterScope::Mix,
             makeParameter<juce::AudioParameterFloat>(selfRef, juce::ParameterID(id), name, range, defaultValue,
                                                      ParameterFormats::percent(selfRef, decimalsForStep(MixConfigs::levelStep))));
    };

    for (int source = 0; source < Constants::matrixSlotCount; ++source)
        for (int destination = 0; destination < Constants::matrixSlotCount; ++destination)
            pushPercent(MixConfigs::modAmountID(source, destination),
                        MixConfigs::slotName(source) + " To " + MixConfigs::slotName(destination) + " Amount", levelRange, 0.0f);

    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
        for (int channel = 0; channel < Constants::outputBusCount; ++channel)
            pushPercent(MixConfigs::sendLevelID(slot, channel),
                        MixConfigs::slotName(slot) + " To " + MixConfigs::channelName(channel) + " Level", levelRange,
                        channel == 0 ? 100.0f : 0.0f);

    for (int channel = 0; channel < Constants::outputBusCount; ++channel)
    {
        const auto name = MixConfigs::channelName(channel);

        auto volumeSelfRef = ParameterFormats::makeSelfRef();
        push(ParameterScope::Mix,
             makeParameter<juce::AudioParameterFloat>(volumeSelfRef, juce::ParameterID(MixConfigs::channelVolumeID(channel)), name + " Volume",
                                                      channelVolumeRange, 0.0f,
                                                      ParameterFormats::decibels(volumeSelfRef, decimalsForStep(MixConfigs::volumeStepDb))));

        pushPercent(MixConfigs::channelPanID(channel), name + " Pan", levelRange, 0.0f);
        pushPercent(MixConfigs::channelWidthID(channel), name + " Width", channelWidthRange, MixConfigs::widthDefault);
    }

    return { parameters.begin(), parameters.end() };
}