/*
  ==============================================================================

    DomainStateSerializationTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterScope.h"
#include "Core/Serialization/PresetSerializer.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers what a domain-state value survives: a round trip through a tree, through XML, and through
    the real packed path a host uses -- plus every way a saved tree is allowed to disagree with the
    layout reading it.

    The tolerance rules carry most of the weight, and each gets its own test. They are the part that
    cannot be verified by inspection: a preset written by a different build is a normal input here,
    not an error, so "it did not crash" is not the assertion -- which rule fired is.

    Most of it runs against synthetic layouts through the registry's declaration-taking constructor.
    The shipping layout is two scalars, so it cannot exercise the blob path at all, and a disagreeing
    layout can only be built by declaring two of them.

    Deliberately not covered: whether the packed container itself round-trips, which PresetSerializer
    has its own suite for, and thread safety, which no single-threaded test can demonstrate.
*/
class DomainStateSerializationTests : public juce::UnitTest
{
public:
    DomainStateSerializationTests() : juce::UnitTest("DomainStateSerialization", "Core") {}

    void runTest() override
    {
        beginTest("the node stamps the layout version, and replaces itself rather than accumulating");
        {
            DomainStateRegistry registry;

            juce::ValueTree state("STATE");
            registry.writeInto(state);
            registry.writeInto(state);

            expectEquals(state.getNumChildren(), 1, "a second write must replace, not append");

            const auto node = state.getChildWithName(DomainStateConfigs::domainStateTreeID);

            expect(node.isValid());
            expectEquals((int) node.getProperty(DomainStateConfigs::versionProperty),
                         DomainStateConfigs::layoutVersion);
        }

        beginTest("a scalar round-trips as a readable property rather than as a blob");
        {
            DomainStateRegistry source;

            const auto mute = source.resolve(DomainStateConfigs::oscMuteID);
            source.set(mute, 0, 1.0f);

            juce::ValueTree state("STATE");
            source.writeInto(state);

            const auto entryNode = entryNodeFor(state, DomainStateConfigs::oscMuteID);

            expect(entryNode.isValid());
            expect(entryNode.hasProperty(DomainStateConfigs::entryValueProperty));
            expect(! entryNode.hasProperty(DomainStateConfigs::entryDataProperty),
                   "a single-float entry must not be packed");

            DomainStateRegistry destination;
            const auto result = destination.readFrom(state);

            expectEquals(destination.get(destination.resolve(DomainStateConfigs::oscMuteID), 0), 1.0f);
            expect(result.ok());
            expectEquals(result.entriesRestored, declaredEntryCount());
            expectEquals(result.entriesDefaulted, 0);
        }

        beginTest("a multi-element entry round-trips through the packed blob");
        {
            auto source = makeArrayRegistry(arrayElements);

            const auto array = source.resolve(arrayID);

            for (int element = 0; element < arrayElements; ++element)
                source.set(array, element, (float) element / (float) arrayElements);

            juce::ValueTree state("STATE");
            source.writeInto(state);

            const auto entryNode = entryNodeFor(state, arrayID);

            expect(entryNode.hasProperty(DomainStateConfigs::entryDataProperty));
            expect(! entryNode.hasProperty(DomainStateConfigs::entryValueProperty),
                   "a multi-element entry must not carry a readable scalar property");

            auto destination = makeArrayRegistry(arrayElements);
            const auto result = destination.readFrom(state);

            expect(result.ok());
            expectEquals(result.entriesRestored, 1);

            const auto restored = destination.resolve(arrayID);

            for (int element = 0; element < arrayElements; ++element)
                expectEquals(destination.get(restored, element), (float) element / (float) arrayElements,
                             "element " + juce::String(element) + " did not survive");
        }

        beginTest("a strided entry round-trips every lane, and its active count with them");
        {
            auto source = makeCurveRegistry();

            const auto curve = source.resolve(curveID);

            for (int element = 0; element < curveElements; ++element)
                for (int lane = 0; lane < curveStride; ++lane)
                    source.set(curve, element, laneValue(element, lane), lane);

            source.setActiveCount(curve, 2);

            juce::ValueTree state("STATE");
            source.writeInto(state);

            auto destination = makeCurveRegistry();
            expect(destination.readFrom(state).ok());

            const auto restored = destination.resolve(curveID);

            expectEquals(destination.getActiveCount(restored), 2, "the active count is part of the state");

            for (int element = 0; element < curveElements; ++element)
                for (int lane = 0; lane < curveStride; ++lane)
                    expectEquals(destination.get(restored, element, lane), laneValue(element, lane),
                                 "element " + juce::String(element) + " lane " + juce::String(lane));
        }

        beginTest("the packed blob survives an XML round trip without an encoder of our own");
        {
            auto source = makeArrayRegistry(arrayElements);

            const auto array = source.resolve(arrayID);
            source.set(array, 3, 0.375f);

            juce::ValueTree state("STATE");
            source.writeInto(state);

            // The real container, not a hand-built tree: this is the step that would silently turn a
            // binary property into an unreadable string if JUCE did not base64 it on the way through.
            const auto packed = PresetSerializer::savePacked(state);
            const auto reloaded = PresetSerializer::parsePacked(packed.getData(), (int) packed.getSize());

            expect(reloaded.isValid());

            auto destination = makeArrayRegistry(arrayElements);
            expect(destination.readFrom(reloaded).ok());

            expectEquals(destination.get(destination.resolve(arrayID), 3), 0.375f);
        }

        beginTest("a domain-state value survives the processor's own save and load");
        {
            AddictiveAudioProcessor source;

            auto& sourceState = source.getDomainStateRegistry();
            sourceState.set(sourceState.resolve(DomainStateConfigs::oscPolarityID), 0, 1.0f);

            juce::MemoryBlock packed;
            source.getStateInformation(packed);

            AddictiveAudioProcessor destination;
            destination.setStateInformation(packed.getData(), (int) packed.getSize());

            auto& destinationState = destination.getDomainStateRegistry();

            expectEquals(destinationState.get(destinationState.resolve(DomainStateConfigs::oscPolarityID), 0),
                         1.0f, "polarity did not survive a host save/load");
            expectEquals(destinationState.get(destinationState.resolve(DomainStateConfigs::oscMuteID), 0),
                         0.0f, "mute was never set and must not have moved");
        }

        //==============================================================================
        // The five tolerance rules, one test each.

        beginTest("tolerance: an entry in the layout but absent from the tree resets to default");
        {
            auto source = makeArrayRegistry(arrayElements);

            const auto array = source.resolve(arrayID);
            source.set(array, 0, 0.9f);

            juce::ValueTree state("STATE");
            source.writeInto(state);

            // Remove the entry node, leaving the domain-state node itself intact -- which is exactly
            // the shape a preset written before this entry existed would have.
            auto node = state.getChildWithName(DomainStateConfigs::domainStateTreeID);
            node.removeChild(entryNodeFor(state, arrayID), nullptr);

            auto destination = makeArrayRegistry(arrayElements);
            const auto result = destination.readFrom(state);

            expect(result.ok(), "an absent entry is tolerated, not malformed");
            expectEquals(result.entriesDefaulted, 1);
            expectEquals(result.entriesRestored, 0);
            expectEquals(destination.get(destination.resolve(arrayID), 0), arrayDefault(0));
        }

        beginTest("tolerance: an entry in the tree but absent from the layout is ignored");
        {
            juce::ValueTree state("STATE");

            {
                // Written by a build that had an entry this one does not.
                auto source = makeArrayRegistry(arrayElements);
                source.writeInto(state);
            }

            auto node = state.getChildWithName(DomainStateConfigs::domainStateTreeID);
            juce::ValueTree stranger(DomainStateConfigs::entryNodeID);
            stranger.setProperty(DomainStateConfigs::entryIdProperty, "not_in_this_build", nullptr);
            stranger.setProperty(DomainStateConfigs::entryValueProperty, 0.5f, nullptr);
            node.appendChild(stranger, nullptr);

            auto destination = makeArrayRegistry(arrayElements);
            const auto result = destination.readFrom(state);

            expect(result.ok());
            expectEquals(result.entriesRestored, 1, "the stranger must not be counted at all");
            expectEquals(result.entriesDefaulted, 0);
            expectEquals(result.entriesMalformed, 0);
        }

        beginTest("tolerance: a count smaller than the layout's copies what arrived and defaults the rest");
        {
            // Written by a build whose array was shorter than this one's.
            auto source = makeArrayRegistry(arrayElements / 2);

            const auto shortArray = source.resolve(arrayID);

            for (int element = 0; element < arrayElements / 2; ++element)
                source.set(shortArray, element, 0.5f);

            juce::ValueTree state("STATE");
            source.writeInto(state);

            auto destination = makeArrayRegistry(arrayElements);
            const auto result = destination.readFrom(state);

            expect(result.ok(), "a length change is a partial restore, not a malformed one");
            expectEquals(result.entriesDefaulted, 1);
            expectEquals(result.entriesRestored, 0);

            const auto restored = destination.resolve(arrayID);

            for (int element = 0; element < arrayElements / 2; ++element)
                expectEquals(destination.get(restored, element), 0.5f, "the saved half must be kept");

            for (int element = arrayElements / 2; element < arrayElements; ++element)
                expectEquals(destination.get(restored, element), arrayDefault(element),
                             "the unsaved half must be at its default, not at whatever was there");
        }

        beginTest("tolerance: a count larger than the layout's keeps what fits and drops the rest");
        {
            auto source = makeArrayRegistry(arrayElements * 2);

            const auto longArray = source.resolve(arrayID);

            for (int element = 0; element < arrayElements * 2; ++element)
                source.set(longArray, element, 0.25f);

            juce::ValueTree state("STATE");
            source.writeInto(state);

            auto destination = makeArrayRegistry(arrayElements);
            const auto result = destination.readFrom(state);

            expect(result.ok());
            expectEquals(result.entriesDefaulted, 1);

            const auto restored = destination.resolve(arrayID);

            for (int element = 0; element < arrayElements; ++element)
                expectEquals(destination.get(restored, element), 0.25f);
        }

        beginTest("tolerance: a blob of the wrong length is malformed and resets");
        {
            auto source = makeArrayRegistry(arrayElements);

            const auto array = source.resolve(arrayID);
            source.set(array, 0, 0.9f);

            juce::ValueTree state("STATE");
            source.writeInto(state);

            // The count and the blob now disagree, which is the one thing a count change alone cannot
            // produce -- a truncated file, or a stride that changed under a layout that does not
            // record one.
            auto entryNode = entryNodeFor(state, arrayID);
            juce::MemoryBlock truncated(sizeof(float) * 2, true);
            entryNode.setProperty(DomainStateConfigs::entryDataProperty, juce::var(truncated), nullptr);

            auto destination = makeArrayRegistry(arrayElements);
            const auto result = destination.readFrom(state);

            expect(! result.ok());
            expectEquals(result.entriesMalformed, 1);
            expectEquals(destination.get(destination.resolve(arrayID), 0), arrayDefault(0));
        }

        beginTest("tolerance: a blob that is not binary at all is malformed and resets");
        {
            auto source = makeArrayRegistry(arrayElements);

            juce::ValueTree state("STATE");
            source.writeInto(state);

            auto entryNode = entryNodeFor(state, arrayID);
            entryNode.setProperty(DomainStateConfigs::entryDataProperty, "not base64 at all", nullptr);

            auto destination = makeArrayRegistry(arrayElements);
            const auto result = destination.readFrom(state);

            expect(! result.ok());
            expectEquals(result.entriesMalformed, 1);
        }

        beginTest("tolerance: an absent domain-state node defaults everything and says so");
        {
            DomainStateRegistry registry;

            const auto mute = registry.resolve(DomainStateConfigs::oscMuteID);
            registry.set(mute, 0, 1.0f);

            const juce::ValueTree empty("STATE");
            const auto result = registry.readFrom(empty);

            expect(result.ok(), "an absent node is a clean load of nothing, not a corrupt one");
            expectEquals(result.entriesDefaulted, declaredEntryCount());
            expectEquals(result.entriesRestored, 0);
            expectEquals(registry.get(mute, 0), 0.0f);
        }

        beginTest("tolerance: a scalar node carrying no value is malformed rather than absent");
        {
            DomainStateRegistry source;

            juce::ValueTree state("STATE");
            source.writeInto(state);

            auto entryNode = entryNodeFor(state, DomainStateConfigs::oscMuteID);
            entryNode.removeProperty(DomainStateConfigs::entryValueProperty, nullptr);

            DomainStateRegistry destination;
            const auto result = destination.readFrom(state);

            expect(! result.ok());
            expectEquals(result.entriesMalformed, 1);
            expectEquals(result.entriesRestored, declaredEntryCount() - 1,
                         "every other entry must still load");
        }

        beginTest("the three counts always account for every declared entry");
        {
            DomainStateRegistry registry;

            juce::ValueTree state("STATE");
            registry.writeInto(state);

            auto entryNode = entryNodeFor(state, DomainStateConfigs::oscMuteID);
            entryNode.removeProperty(DomainStateConfigs::entryValueProperty, nullptr);

            const auto result = registry.readFrom(state);

            expectEquals(result.entriesRestored + result.entriesDefaulted + result.entriesMalformed,
                         declaredEntryCount());
        }

        beginTest("a scoped subset read leaves every entry outside it as it was");
        {
            auto source = makeTwoScopeRegistry();
            source.set(source.resolve(arrayID), 2, 0.9f);

            juce::ValueTree state("STATE");
            source.writeEntriesInto(state, source.getHandles(ParameterScope::Oscillator1));

            auto destination = makeTwoScopeRegistry();
            const auto scalar = destination.resolve(scalarID);
            destination.set(scalar, 0, 0.4f);

            const auto handles = destination.getHandles(ParameterScope::Oscillator1);
            const auto result = destination.readEntriesFrom(state, handles);

            expectEquals(destination.get(destination.resolve(arrayID), 2), 0.9f, "the subset did not load");
            expectEquals(destination.get(scalar, 0), 0.4f, "an entry outside the subset was touched");
            expectEquals(result.entriesRestored + result.entriesDefaulted + result.entriesMalformed,
                         (int) handles.size());
        }

        beginTest("a scoped subset read with no domain-state node resets only the subset");
        {
            auto registry = makeTwoScopeRegistry();
            const auto array = registry.resolve(arrayID);
            const auto scalar = registry.resolve(scalarID);
            registry.set(array, 0, 0.1f);
            registry.set(scalar, 0, 0.4f);

            const juce::ValueTree empty("STATE");
            const auto result = registry.readEntriesFrom(empty, registry.getHandles(ParameterScope::Oscillator1));

            expectEquals(registry.get(array, 0), arrayDefault(0), "the subset was not reset");
            expectEquals(registry.get(scalar, 0), 0.4f, "an entry outside the subset was reset");
            expectEquals(result.entriesDefaulted, 1);
        }
    }

private:
    static constexpr int arrayElements = 8;
    static constexpr int curveElements = 4;
    static constexpr int curveStride = 3;

    static const inline juce::String arrayID = "test_array";
    static const inline juce::String curveID = "test_curve";
    static const inline juce::String scalarID = "test_scalar";

    /**
        How many entries the shipping layout declares.

        Asked rather than restated, because these counts are about the load accounting for EVERY
        entry, not about there being some particular number of them -- a literal here turned four
        cases red the day the harmonic volume array was declared, none of which were about it.
    */
    static int declaredEntryCount()
    {
        return (int) DomainStateConfigs::createEntryDeclarations().size();
    }

    /** The entry node carrying `id`, or an invalid tree. Mirrors the lookup a load performs. */
    static juce::ValueTree entryNodeFor(const juce::ValueTree& state, const juce::String& id)
    {
        const auto node = state.getChildWithName(DomainStateConfigs::domainStateTreeID);

        for (const auto child : node)
            if (child.getProperty(DomainStateConfigs::entryIdProperty).toString() == id)
                return child;

        return {};
    }

    /** A formula default, so a reset is distinguishable from a zero-fill in every assertion below. */
    static float arrayDefault(int element)
    {
        return DomainStateConfigs::standardSeriesGain / (float) (element + 1);
    }

    /** What a strided entry's (element, lane) holds in the round-trip tests. */
    static float laneValue(int element, int lane)
    {
        return (float) (element * curveStride + lane) / 100.0f;
    }

    /**
        A registry holding one formula-defaulted array of `elements` elements.

        The element count is a parameter so a "written by a build whose array was a different length"
        tree can be produced without a second ID -- which is what the count-mismatch rules need.
    */
    static DomainStateRegistry makeArrayRegistry(int elements)
    {
        return DomainStateRegistry {{
            { ParameterScope::Oscillator1, arrayID, DomainStateRegistry::Kind::Float, elements, 1,
              0.0f, 1.0f,
              [](int element, int) { return arrayDefault(element); } }
        }};
    }

    /** The formula array in Oscillator1 beside a zero-defaulted scalar in Global, for the scoped reads. */
    static DomainStateRegistry makeTwoScopeRegistry()
    {
        return DomainStateRegistry {{
            { ParameterScope::Oscillator1, arrayID, DomainStateRegistry::Kind::Float, arrayElements, 1,
              0.0f, 1.0f,
              [](int element, int) { return arrayDefault(element); } },
            { ParameterScope::Global, scalarID, DomainStateRegistry::Kind::Float, 1, 1,
              0.0f, 1.0f,
              [](int, int) { return 0.0f; } }
        }};
    }

    /** A registry holding one stride-3 entry, for the lane and active-count round trips. */
    static DomainStateRegistry makeCurveRegistry()
    {
        return DomainStateRegistry {{
            { ParameterScope::Oscillator1, curveID, DomainStateRegistry::Kind::Float, curveElements,
              curveStride, 0.0f, 1.0f,
              [](int, int) { return 0.0f; } }
        }};
    }
};

static DomainStateSerializationTests domainStateSerializationTests;
