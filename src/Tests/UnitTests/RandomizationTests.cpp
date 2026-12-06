/*
  ==============================================================================

    RandomizationTests.cpp
    Created: 6 Dec 2026 8:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <map>
#include <vector>

#include "Core/Curve/CurveRandomizer.h"
#include "Core/Curve/DrawableCurve.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/ParameterScope.h"
#include "Generate/Overtone/Inserts/HarmonicChainState.h"
#include "Generate/Overtone/Inserts/HarmonicInsertType.h"
#include "Generate/Overtone/OvertoneRandomizer.h"
#include "Modulation/Ahdsr/AhdsrBinding.h"
#include "Modulation/ModulatorRandomizer.h"
#include "PluginProcessor.h"

//==============================================================================
/**
    Which registry values a roll may write and which it must leave, as the developer chose them.

    Rule 1 category: registry and config lookups, since every case asks which entries and parameters
    a Randomize or a Vary wrote.
*/
class RandomizationTests : public juce::UnitTest
{
public:
    RandomizationTests() : juce::UnitTest("Randomization", "Core") {}

    void runTest() override
    {
        testGeneratorRandomize();
        testGeneratorVary();
        testCurve();
        testLfoRandomize();
        testAmpEnvVary();
    }

private:
    /** Every element and lane of `handle`, in order. */
    static std::vector<float> valuesOf(const DomainStateRegistry& domainState, const DomainStateRegistry::Handle handle)
    {
        std::vector<float> values;

        for (int element = 0; element < domainState.getElementCount(handle); ++element)
            for (int lane = 0; lane < domainState.getStride(handle); ++lane)
                values.push_back(domainState.get(handle, element, lane));

        return values;
    }

    void testGeneratorRandomize()
    {
        beginTest("Randomize moves a generator's harmonics, locked card and inserts and nothing else of it");

        AddictiveAudioProcessor processor;
        auto& registry = processor.getParameterRegistry();
        auto& domainState = processor.getDomainStateRegistry();
        auto& apvts = registry.getAudioProcessorValueTreeState();
        const auto scope = oscillatorScope(0);

        HarmonicChainState(domainState, registry, 0).place(0, (int) HarmonicInsertTypeInfo::Type::Remap);

        juce::StringArray movableParameters { ParameterConfigs::generatorID(0, ParameterConfigs::basicsPhaseID),
                                              ParameterConfigs::generatorID(0, ParameterConfigs::basicsRandomizeID),
                                              ParameterConfigs::generatorID(0, ParameterConfigs::basicsCountID),
                                              ParameterConfigs::insertDepthVolumeID(0, 0),
                                              ParameterConfigs::insertDepthPhaseID(0, 0),
                                              ParameterConfigs::insertDepthRatioID(0, 0) };

        for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
            movableParameters.add(ParameterConfigs::insertParamID(0, 0, index));

        juce::StringArray movableEntries { DomainStateConfigs::generatorEntryID(0, DomainStateConfigs::harmonicVolumeID),
                                           DomainStateConfigs::generatorEntryID(0, DomainStateConfigs::harmonicPhaseID),
                                           DomainStateConfigs::generatorEntryID(0, DomainStateConfigs::chainOptionsID) };

        for (int block = 0; block < DomainStateConfigs::chainSlotCount; ++block)
            movableEntries.add(DomainStateConfigs::generatorEntryID(0, DomainStateConfigs::insertCurveID(block)));

        std::map<juce::String, float> parametersBefore;

        for (const auto& id : registry.getParameterIds(scope))
            parametersBefore[id] = apvts.getParameter(id)->getValue();

        std::map<juce::String, std::vector<float>> entriesBefore;

        for (const auto handle : domainState.getHandles(scope))
            entriesBefore[domainState.getId(handle)] = valuesOf(domainState, handle);

        juce::Random random(1);
        OvertoneRandomizer::randomize(0, registry, domainState, random);

        for (const auto& [id, before] : parametersBefore)
            if (! movableParameters.contains(id))
                expectEquals(apvts.getParameter(id)->getValue(), before, id + " moved");

        for (const auto handle : domainState.getHandles(scope))
        {
            const auto id = domainState.getId(handle);

            if (! movableEntries.contains(id))
                expect(valuesOf(domainState, handle) == entriesBefore[id], id + " moved");
        }

        const auto volumes = domainState.resolve(DomainStateConfigs::generatorEntryID(0, DomainStateConfigs::harmonicVolumeID));
        bool anyMoved = false;

        expectEquals(domainState.get(volumes, 0), 1.0f, "the first harmonic is not at full level");

        for (int harmonic = 0; harmonic < Constants::harmonicAmount; ++harmonic)
        {
            const float level = domainState.get(volumes, harmonic);
            expect(level >= 0.0f && level <= 1.0f, "harmonic " + juce::String(harmonic + 1) + " left 0..1");
            anyMoved = anyMoved || ! juce::exactlyEqual(level, domainState.getDefault(volumes, harmonic));
        }

        expect(anyMoved, "no harmonic level moved");
    }

    void testGeneratorVary()
    {
        beginTest("Vary keeps a silent harmonic silent and every value within its amount");

        AddictiveAudioProcessor processor;
        auto& registry = processor.getParameterRegistry();
        auto& domainState = processor.getDomainStateRegistry();
        auto& apvts = registry.getAudioProcessorValueTreeState();

        const auto volumes = domainState.resolve(DomainStateConfigs::generatorEntryID(0, DomainStateConfigs::harmonicVolumeID));
        domainState.set(volumes, 4, 0.0f);

        const juce::StringArray locked { ParameterConfigs::generatorID(0, ParameterConfigs::basicsPhaseID),
                                         ParameterConfigs::generatorID(0, ParameterConfigs::basicsRandomizeID),
                                         ParameterConfigs::generatorID(0, ParameterConfigs::basicsCountID) };
        std::vector<float> before;

        for (const auto& id : locked)
            before.push_back(apvts.getParameter(id)->getValue());

        juce::Random random(2);
        OvertoneRandomizer::vary(0, 0.1f, registry, domainState, random);

        expectEquals(domainState.get(volumes, 4), 0.0f, "a silent harmonic sounds after Vary");

        for (int index = 0; index < locked.size(); ++index)
            expectWithinAbsoluteError(apvts.getParameter(locked[index])->getValue(), before[(size_t) index], 0.1f + 1.0e-3f);
    }

    void testCurve()
    {
        beginTest("a drawn curve keeps its endpoints and holds two to eight points");

        AddictiveAudioProcessor processor;
        auto& domainState = processor.getDomainStateRegistry();
        const auto handle = domainState.resolve(DomainStateConfigs::generatorEntryID(0, DomainStateConfigs::insertCurveID(0)));

        for (int seed = 0; seed < 10; ++seed)
        {
            juce::Random random(seed);
            CurveRandomizer::randomize(domainState, handle, random);

            DrawableCurve curve;
            curve.readFrom(domainState, handle);

            expectEquals(curve.getPoint(0).x, 0.0f);
            expectEquals(curve.getPoint(curve.getPointCount() - 1).x, 1.0f);
            expect(curve.getPointCount() >= CurveRandomizer::fewestPoints && curve.getPointCount() <= CurveRandomizer::mostPoints,
                   "seed " + juce::String(seed) + " drew " + juce::String(curve.getPointCount()) + " points");
        }
    }

    void testLfoRandomize()
    {
        beginTest("Randomize on an LFO never moves its trigger, timebase, grid or snap");

        AddictiveAudioProcessor processor;
        auto& registry = processor.getParameterRegistry();
        auto& domainState = processor.getDomainStateRegistry();
        auto* rate = registry.getAudioProcessorValueTreeState().getParameter(ParameterConfigs::lfoRateID(0));
        const auto curve = domainState.resolve(DomainStateConfigs::lfoCurveID(0));

        const juce::StringArray held { DomainStateConfigs::lfoTriggerID(0), DomainStateConfigs::lfoTimebaseID(0),
                                       DomainStateConfigs::lfoGridXID(0), DomainStateConfigs::lfoGridYID(0),
                                       DomainStateConfigs::lfoSnapID(0) };
        std::vector<std::vector<float>> before;

        for (const auto& id : held)
            before.push_back(valuesOf(domainState, domainState.resolve(id)));

        const float rateBefore = rate->getValue();
        const auto curveBefore = valuesOf(domainState, curve);

        juce::Random random(1);
        ModulatorRandomizer::randomize(ModulationSourceId::Lfo1, registry, domainState, random);

        for (int index = 0; index < held.size(); ++index)
            expect(valuesOf(domainState, domainState.resolve(held[index])) == before[(size_t) index], held[index] + " moved");

        expect(! juce::exactlyEqual(rate->getValue(), rateBefore) || valuesOf(domainState, curve) != curveBefore,
               "neither the rate nor the curve moved");
    }

    void testAmpEnvVary()
    {
        beginTest("Vary keeps every Amp Env parameter within its amount");

        AddictiveAudioProcessor processor;
        auto& registry = processor.getParameterRegistry();
        auto& apvts = registry.getAudioProcessorValueTreeState();
        const auto ids = AhdsrBinding::ampEnvelope().parameterIds;
        std::vector<float> before;

        for (const auto& id : ids)
            before.push_back(apvts.getParameter(id)->getValue());

        juce::Random random(3);
        ModulatorRandomizer::vary(ModulationSourceId::AmpEnv, 0.1f, registry, processor.getDomainStateRegistry(), random);

        for (size_t index = 0; index < ids.size(); ++index)
            expectWithinAbsoluteError(apvts.getParameter(ids[index])->getValue(), before[index], 0.1f + 1.0e-3f);
    }
};

static RandomizationTests randomizationTests;
