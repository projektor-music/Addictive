/*
  ==============================================================================

    DomainStateRegistryTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include <algorithm>

#include "Core/MusicalScale/MusicalScale.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterScope.h"
#include "Core/Util/Constants.h"

//==============================================================================

/**
    Covers the registry's entry model: handles, shapes, clamping, defaults, reset and versions.

    Most of it runs against a synthetic layout rather than the shipping one, through the
    declaration-taking constructor. That is the point of that constructor existing: the real layout is
    two booleans, and the two shapes this class was designed around -- a formula-defaulted array and a
    strided entry -- have no representative there. Testing against the shipping layout only would leave
    the stride, which the storage design was specifically reworked to provide, entirely unexercised.

    Deliberately not covered: serialization, which has its own suite, and thread safety, which no
    single-threaded unit test can demonstrate. The memory ordering is stated at its implementation and
    is verified by reasoning, not by this file.
*/
class DomainStateRegistryTests : public juce::UnitTest
{
public:
    DomainStateRegistryTests() : juce::UnitTest("DomainStateRegistry", "Core") {}

    void runTest() override
    {
        beginTest("every ID the shipping layout declares resolves, and nothing else does");
        {
            DomainStateRegistry registry;

            expect(registry.resolve(DomainStateConfigs::oscMuteID).isValid());
            expect(registry.resolve(DomainStateConfigs::oscPolarityID).isValid());
            expect(registry.resolve(DomainStateConfigs::oscHardClipID).isValid());
            expect(registry.resolve(DomainStateConfigs::oscSoftClipID).isValid());
            expect(registry.resolve(DomainStateConfigs::harmonicVolumeID).isValid());
            expect(registry.resolve(DomainStateConfigs::harmonicPhaseID).isValid());
            expect(registry.resolve(DomainStateConfigs::harmonicRatioID).isValid());
            expect(registry.resolve(DomainStateConfigs::oscScaleKeyID).isValid());
            expect(registry.resolve(DomainStateConfigs::oscScaleTypeID).isValid());
            expect(registry.resolve(DomainStateConfigs::oscScaleModeID).isValid());
            expect(registry.resolve(DomainStateConfigs::oscScaleCoarseID).isValid());
            expect(registry.resolve(DomainStateConfigs::oscScaleFreqOffsetID).isValid());
            expect(registry.resolve(DomainStateConfigs::keyboardScaleKeyID).isValid());
            expect(registry.resolve(DomainStateConfigs::keyboardScaleTypeID).isValid());
            expect(registry.resolve(DomainStateConfigs::keyboardScaleModeID).isValid());
            expect(registry.resolve(DomainStateConfigs::keyboardBendUpID).isValid());
            expect(registry.resolve(DomainStateConfigs::keyboardBendDownID).isValid());
            expect(registry.resolve(DomainStateConfigs::voiceCountID).isValid());
            expect(registry.resolve(DomainStateConfigs::legatoID).isValid());
            expect(registry.resolve(DomainStateConfigs::glideOverlapID).isValid());
            expect(registry.resolve(DomainStateConfigs::glideScaledID).isValid());
            expect(registry.resolve(DomainStateConfigs::chainOccupantID).isValid());
            expect(registry.resolve(DomainStateConfigs::chainOrderID).isValid());
            expect(registry.resolve(DomainStateConfigs::chainTargetEnableID).isValid());
            expect(registry.resolve(DomainStateConfigs::chainPhaseCyclesID).isValid());
            expect(registry.resolve(DomainStateConfigs::modAssignmentID).isValid());
            expect(registry.resolve(DomainStateConfigs::modStripID).isValid());
            expect(registry.resolve(DomainStateConfigs::lfo1CurveID).isValid());
            expect(registry.resolve(DomainStateConfigs::lfo1TimebaseID).isValid());
            expect(registry.resolve(DomainStateConfigs::lfo1TriggerID).isValid());
            expect(registry.resolve(DomainStateConfigs::lfo1DivisionID).isValid());
            expect(registry.resolve(DomainStateConfigs::lfo1GridXID).isValid());
            expect(registry.resolve(DomainStateConfigs::lfo1GridYID).isValid());
            expect(registry.resolve(DomainStateConfigs::lfo1SnapID).isValid());
            expect(registry.resolve(DomainStateConfigs::modWheelCurveID(0)).isValid());
            expect(registry.resolve(DomainStateConfigs::modWheelCurveID(3)).isValid());
            expectEquals(DomainStateConfigs::modWheelCurveID(0), juce::String("modWheelCurve"));
            expect(registry.resolve(MixConfigs::unisonRangeID).isValid());

            // Looped rather than listed, because these five are declared in a loop -- a sixth block
            // would then be covered here by the same change that declared it.
            for (int block = 0; block < DomainStateConfigs::chainSlotCount; ++block)
                expect(registry.resolve(DomainStateConfigs::insertCurveID(block)).isValid(),
                       "block " + juce::String(block + 1) + " has no curve entry");

            // Asked of the declaration itself rather than restated, so an entry added without a
            // line here fails this case instead of going unnoticed.
            expectEquals((int) DomainStateConfigs::createEntryDeclarations().size(),
                         113 + DomainStateConfigs::chainSlotCount
                             + (Constants::generatorSlotCount - 1) * (14 + DomainStateConfigs::chainSlotCount),
                         "an entry was added or removed without this case being updated");

            expect(registry.resolve(DomainStateConfigs::generatorEntryID(2, DomainStateConfigs::oscMuteID)).isValid());
            expectEquals(DomainStateConfigs::generatorEntryID(2, DomainStateConfigs::chainOrderID), juce::String("osc3_chain_order"));
            expectEquals(registry.get(registry.resolve(DomainStateConfigs::generatorRosterID), 0), 1.0f);
            expectEquals(registry.get(registry.resolve(DomainStateConfigs::generatorRosterID), 1), 0.0f);
            expectEquals(registry.get(registry.resolve(DomainStateConfigs::generatorEntryID(7, DomainStateConfigs::oscAmpEnvID)), 0), 1.0f);

            expect(! registry.resolve("osc_mut").isValid(), "a near-miss ID must not resolve");
            expect(! registry.resolve("").isValid());
            expect(! DomainStateRegistry::Handle().isValid(), "a default handle is invalid");
        }

        beginTest("the default ratio array is the harmonic series, exactly");
        {
            DomainStateRegistry registry;

            const auto ratio = registry.resolve(DomainStateConfigs::harmonicRatioID);

            // Exact equality, not a tolerance, and that is the point of the case: every integer up
            // to 1024 is exactly representable as a float, so a voice reading these ratios must
            // compute the same frequencies the engine computed from `h + 1` before the array
            // existed. A tolerance here would pass on a series that is merely close, which would
            // move every null-test baseline.
            for (const int element : { 0, 1, 6, 63, 255, Constants::harmonicAmount - 1 })
                expectEquals(registry.get(ratio, element), (float) (element + 1),
                             "harmonic " + juce::String(element + 1) + " is not on its own number");

            // The claim the above exists to support, stated directly: the multiply is unchanged.
            const double fundamental = 261.6255653005986;

            for (const int element : { 0, 6, Constants::harmonicAmount - 1 })
                expect(fundamental * (double) registry.get(ratio, element)
                           == fundamental * (double) (element + 1),
                       "the ratio multiply is not bit-identical to the harmonic-number multiply");

            // The top of the range carries an octave of headroom above the top partial, so a
            // stretched series can place a partial above its own harmonic number.
            expectEquals(registry.getRange(ratio).getEnd(),
                         2.0f * (float) Constants::harmonicAmount);
        }

        beginTest("both shipping booleans default to false, so a new patch is audible");
        {
            DomainStateRegistry registry;

            const auto mute = registry.resolve(DomainStateConfigs::oscMuteID);
            const auto polarity = registry.resolve(DomainStateConfigs::oscPolarityID);

            expectEquals(registry.get(mute, 0), 0.0f);
            expectEquals(registry.get(polarity, 0), 0.0f);
            expect(registry.getKind(mute) == DomainStateRegistry::Kind::Bool);
        }

        beginTest("the four scale entries default to an inactive scale with coarse snapping armed");
        {
            DomainStateRegistry registry;

            const auto key    = registry.resolve(DomainStateConfigs::oscScaleKeyID);
            const auto scale  = registry.resolve(DomainStateConfigs::oscScaleTypeID);
            const auto mode   = registry.resolve(DomainStateConfigs::oscScaleModeID);
            const auto coarse = registry.resolve(DomainStateConfigs::oscScaleCoarseID);

            expectEquals(registry.get(key, 0), 0.0f, "the default key is C");
            expectEquals(registry.get(scale, 0), (float) MusicalScale::Off,
                         "a new patch corrects no pitch until the user picks a collection");
            expectEquals(registry.get(mode, 0), 0.0f, "the default rotation is the first");

            // The one a copy-pasted alwaysFalse would break in silence. Every other entry in the
            // shipping layout defaults to 0, so this is the only place the layout says "on".
            expectEquals(registry.get(coarse, 0), 1.0f,
                         "coarse pitch folds into the snap by default");

            // The second entry in the layout that defaults on, and it defaults on for a different
            // reason than the first: the coarse toggle decides how a control behaves, this one
            // decides whether the played note keeps the pitch the scale gave it.
            const auto freqOffset = registry.resolve(DomainStateConfigs::oscScaleFreqOffsetID);

            expectEquals(registry.get(freqOffset, 0), 1.0f,
                         "the fundamental is locked to the scale by default");
            expect(registry.getKind(freqOffset) == DomainStateRegistry::Kind::Bool);

            expect(registry.getKind(coarse) == DomainStateRegistry::Kind::Bool);
            expect(registry.getKind(scale) == DomainStateRegistry::Kind::Enum);
            expect(registry.getKind(key) == DomainStateRegistry::Kind::Enum);
            expect(registry.getKind(mode) == DomainStateRegistry::Kind::Enum);
        }

        beginTest("the scale entries' ranges are derived from the model, not restated beside it");
        {
            DomainStateRegistry registry;

            // A collection added later without widening this range would be storable but not
            // loadable -- clamped on the way in, so a user could select it and never get it back.
            // Asking the enum here is what turns that into a failing test instead.
            expectEquals(registry.getRange(registry.resolve(DomainStateConfigs::oscScaleTypeID)).getEnd(),
                         (float) MusicalScale::WholeTone,
                         "the scale entry's range no longer covers every collection");

            // One range for the mode index across every collection, wide enough for the widest --
            // which is what makes a stale index possible, and why it is interpreted where it is read.
            int widestRotationCount = 0;

            for (int scale = MusicalScale::Off; scale <= MusicalScale::WholeTone; ++scale)
                widestRotationCount = std::max(widestRotationCount,
                                               MusicalScale::modeCount((MusicalScale::Scale) scale));

            expectEquals(registry.getRange(registry.resolve(DomainStateConfigs::oscScaleModeID)).getEnd(),
                         (float) (widestRotationCount - 1),
                         "the mode entry's range no longer covers the widest collection");

            expectEquals(registry.getRange(registry.resolve(DomainStateConfigs::oscScaleKeyID)).getEnd(),
                         (float) Constants::semitonesPerOctave - 1.0f,
                         "the key entry's range is not the twelve pitch classes");
        }

        beginTest("an integer entry edited through the adapter stores a whole number");
        {
            // The reported bug: the LFO's grid labels dragged through fractional values, because the
            // adapter wrote whatever the drag computed into an entry declared Int.
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto handle = registry.resolve(DomainStateConfigs::lfo1GridXID);
            DomainStateEditableParameter editable(registry, watcher, handle, 0, "Grid X",
                                                  ParameterFormats::Unit::Normalised, 0);

            editable.setValueNotifyingHost(editable.convertTo0to1(16.4f));
            expectEquals(registry.get(handle, 0), 16.0f);
        }

        beginTest("a handle round-trips a value, and the shape it reports matches its declaration");
        {
            auto registry = makeTestRegistry();

            const auto saw = registry.resolve(sawID);

            expectEquals(registry.getElementCount(saw), sawElements);
            expectEquals(registry.getStride(saw), 1);
            expect(registry.getKind(saw) == DomainStateRegistry::Kind::Float);
            expectEquals(registry.getRange(saw).getStart(), 0.0f);
            expectEquals(registry.getRange(saw).getEnd(), 1.0f);

            registry.set(saw, 3, 0.25f);
            expectEquals(registry.get(saw, 3), 0.25f);
        }

        beginTest("an invalid handle answers benignly rather than asserting");
        {
            auto registry = makeTestRegistry();

            const DomainStateRegistry::Handle nowhere;

            expectEquals(registry.get(nowhere, 0), 0.0f);
            expectEquals(registry.getElementCount(nowhere), 0);
            expectEquals(registry.getStride(nowhere), 0);
            expectEquals(registry.getActiveCount(nowhere), 0);
            expectEquals((int) registry.getVersion(nowhere), 0);
            expect(registry.getRange(nowhere).isEmpty());

            // Must not throw, must not fault, must not change anything reachable.
            registry.set(nowhere, 0, 1.0f);
            registry.setActiveCount(nowhere, 4);
            registry.resetToDefault(nowhere);
        }

        beginTest("an out-of-range read returns zero and an out-of-range write does nothing");
        {
            auto registry = makeTestRegistry();

            const auto saw = registry.resolve(sawID);

            expectEquals(registry.get(saw, -1), 0.0f);
            expectEquals(registry.get(saw, sawElements), 0.0f);
            expectEquals(registry.get(saw, 0, 1), 0.0f, "lane 1 of a stride-1 entry does not exist");

            const auto before = registry.getVersion(saw);

            registry.set(saw, sawElements, 1.0f);
            registry.set(saw, 0, 1.0f, 1);

            expectEquals((int) registry.getVersion(saw), (int) before,
                         "a write that addressed nothing must not report a change");
        }

        beginTest("a write clamps to the entry's range instead of being refused");
        {
            auto registry = makeTestRegistry();

            const auto bipolar = registry.resolve(bipolarID);

            registry.set(bipolar, 0, 99.0f);
            expectEquals(registry.get(bipolar, 0), 1.0f);

            registry.set(bipolar, 0, -99.0f);
            expectEquals(registry.get(bipolar, 0), -1.0f);

            registry.set(bipolar, 0, 0.5f);
            expectEquals(registry.get(bipolar, 0), 0.5f);
        }

        beginTest("every write bumps the version exactly once, including one that changes nothing");
        {
            auto registry = makeTestRegistry();

            const auto saw = registry.resolve(sawID);
            const auto before = registry.getVersion(saw);

            registry.set(saw, 0, 0.5f);
            expectEquals((int) (registry.getVersion(saw) - before), 1);

            // Setting the value that is already there is still a write. Suppressing the bump would
            // make "nothing happened" and "it was set back" indistinguishable to a watcher.
            registry.set(saw, 0, 0.5f);
            expectEquals((int) (registry.getVersion(saw) - before), 2);

            registry.setActiveCount(saw, 4);
            expectEquals((int) (registry.getVersion(saw) - before), 3);

            registry.resetToDefault(saw);
            expectEquals((int) (registry.getVersion(saw) - before), 4,
                         "a reset is one bump for the whole entry, not one per element");
        }

        beginTest("one entry's version is untouched by another entry's writes");
        {
            auto registry = makeTestRegistry();

            const auto saw = registry.resolve(sawID);
            const auto curve = registry.resolve(curveID);
            const auto before = registry.getVersion(curve);

            registry.set(saw, 0, 0.5f);

            expectEquals((int) registry.getVersion(curve), (int) before);
        }

        beginTest("resetToDefault restores a formula default rather than a stored constant");
        {
            auto registry = makeTestRegistry();

            const auto saw = registry.resolve(sawID);

            for (int element = 0; element < sawElements; ++element)
                registry.set(saw, element, 0.0f);

            registry.resetToDefault(saw);

            for (int element = 0; element < sawElements; ++element)
                expectWithinAbsoluteError(registry.get(saw, element), sawDefault(element), 1.0e-6f,
                                          "element " + juce::String(element) + " did not come back");
        }

        beginTest("getDefault answers the declaration, whatever the entry currently holds");
        {
            auto registry = makeTestRegistry();

            const auto saw = registry.resolve(sawID);

            for (int element = 0; element < sawElements; ++element)
                registry.set(saw, element, 0.0f);

            // Asked while every element sits at zero, so an implementation reading the live value
            // back would fail here rather than pass on a fresh registry by coincidence.
            for (int element = 0; element < sawElements; ++element)
                expectWithinAbsoluteError(registry.getDefault(saw, element), sawDefault(element), 1.0e-6f,
                                          "element " + juce::String(element) + " reported the wrong default");

            expectEquals(registry.getDefault({}, 0), 0.0f, "an invalid handle has no default to report");
            expectEquals(registry.getDefault(saw, sawElements), 0.0f, "nor does an element past the end");
        }

        beginTest("resetAllToDefault restores every entry at once");
        {
            auto registry = makeTestRegistry();

            const auto saw = registry.resolve(sawID);
            const auto bipolar = registry.resolve(bipolarID);

            registry.set(saw, 0, 0.0f);
            registry.set(bipolar, 0, 1.0f);

            registry.resetAllToDefault();

            expectWithinAbsoluteError(registry.get(saw, 0), sawDefault(0), 1.0e-6f);
            expectEquals(registry.get(bipolar, 0), 0.0f);
        }

        beginTest("a default outside the declared range is clamped as a write would be");
        {
            // A generator is authored code, so this is a mistake worth surviving rather than trusting:
            // an unclamped default would put an entry at a value set() could never reach again.
            DomainStateRegistry registry {{
                { ParameterScope::Oscillator1, "overshoot", DomainStateRegistry::Kind::Float, 2, 1, 0.0f, 1.0f,
                  [](int, int) { return 5.0f; } }
            }};

            const auto overshoot = registry.resolve("overshoot");

            expectEquals(registry.get(overshoot, 0), 1.0f);
            expectEquals(registry.get(overshoot, 1), 1.0f);
        }

        beginTest("a strided entry addresses its lanes independently");
        {
            auto registry = makeTestRegistry();

            const auto curve = registry.resolve(curveID);

            expectEquals(registry.getElementCount(curve), curveElements);
            expectEquals(registry.getStride(curve), curveStride);

            registry.set(curve, 2, 0.1f, 0);
            registry.set(curve, 2, 0.2f, 1);
            registry.set(curve, 2, 0.3f, 2);

            expectEquals(registry.get(curve, 2, 0), 0.1f);
            expectEquals(registry.get(curve, 2, 1), 0.2f);
            expectEquals(registry.get(curve, 2, 2), 0.3f);

            // The failure this shape exists to prevent: a write to one point spilling into its
            // neighbour, which parallel arrays with a shared length would not surface either.
            expectEquals(registry.get(curve, 3, 0), 0.0f);
            expectEquals(registry.get(curve, 1, 2), 0.0f);
        }

        beginTest("a strided entry's defaults are generated per lane, not per element");
        {
            auto registry = makeTestRegistry();

            const auto curve = registry.resolve(curveID);

            // The test layout's curve generator returns lane * 0.25f, so agreement across lanes would
            // mean the lane argument never reached it.
            expectEquals(registry.get(curve, 0, 0), 0.0f);
            expectEquals(registry.get(curve, 0, 1), 0.25f);
            expectEquals(registry.get(curve, 0, 2), 0.5f);
        }

        beginTest("activeCount starts full, clamps, and survives a shrink without losing values");
        {
            auto registry = makeTestRegistry();

            const auto curve = registry.resolve(curveID);

            expectEquals(registry.getActiveCount(curve), curveElements,
                         "a fresh entry counts every element as meaningful");

            registry.set(curve, curveElements - 1, 0.75f);

            registry.setActiveCount(curve, 2);
            expectEquals(registry.getActiveCount(curve), 2);

            registry.setActiveCount(curve, 999);
            expectEquals(registry.getActiveCount(curve), curveElements, "clamped to the element count");

            registry.setActiveCount(curve, -5);
            expectEquals(registry.getActiveCount(curve), 0, "clamped to zero, not left negative");

            // Values outside the active count are still stored; the count says what is meaningful,
            // not what exists.
            expectEquals(registry.get(curve, curveElements - 1, 0), 0.75f);
        }

        beginTest("a declaration with a degenerate shape is clamped up to something usable");
        {
            DomainStateRegistry registry {{
                { ParameterScope::Oscillator1, "degenerate", DomainStateRegistry::Kind::Float, 0, 0,
                  0.0f, 1.0f, nullptr }
            }};

            const auto degenerate = registry.resolve("degenerate");

            expect(degenerate.isValid());
            expectEquals(registry.getElementCount(degenerate), 1);
            expectEquals(registry.getStride(degenerate), 1);

            registry.set(degenerate, 0, 1.0f);
            expectEquals(registry.get(degenerate, 0), 1.0f);
        }

        beginTest("a declaration with no generator starts at zero rather than at garbage");
        {
            DomainStateRegistry registry {{
                { ParameterScope::Oscillator1, "ungenerated", DomainStateRegistry::Kind::Float, 4, 1,
                  -1.0f, 1.0f, nullptr }
            }};

            const auto ungenerated = registry.resolve("ungenerated");

            for (int element = 0; element < 4; ++element)
                expectEquals(registry.get(ungenerated, element), 0.0f);
        }

        beginTest("resetting a scope leaves other scopes untouched");
        {
            auto registry = makeScopedRegistry();

            const auto global = registry.resolve(globalID);
            const auto oscillator = registry.resolve(oscillatorID);
            const auto modulation = registry.resolve(modulationID);

            // Every neutering value differs from the entry's own default, because a "nothing wrote
            // here" check that compares values cannot see a write of the value already present.
            registry.set(global, 0, 0.9f);
            registry.set(oscillator, 0, 0.9f);
            registry.set(oscillator, 1, 0.9f);
            registry.set(modulation, 0, 0.9f);

            registry.resetScopeToDefault(ParameterScope::Oscillator1);

            expectEquals(registry.get(oscillator, 0), scopedDefault, "the reset scope moved back");
            expectEquals(registry.get(oscillator, 1), scopedDefault);
            expectEquals(registry.get(global, 0), 0.9f, "Global was not this scope's to reset");
            expectEquals(registry.get(modulation, 0), 0.9f, "Modulation was not this scope's to reset");
        }

        beginTest("resetting a scope restores active counts");
        {
            DomainStateRegistry registry;

            const auto curve = registry.resolve(DomainStateConfigs::insertCurveID(0));

            registry.setActiveCount(curve, DomainStateConfigs::insertCurveMaxPoints);

            registry.resetScopeToDefault(ParameterScope::Oscillator1);

            // The half a value-only reset would miss: a curve's default active count is separate
            // from its values, so restoring sixteen live points' values leaves sixteen live points.
            expectEquals(registry.getActiveCount(curve), DomainStateConfigs::insertCurveDefaultPoints,
                         "a scoped reset restores the active count, not only the values");
        }

        beginTest("resetting every scope in turn equals resetAllToDefault");
        {
            DomainStateRegistry byScope;
            DomainStateRegistry byWhole;
            const DomainStateRegistry fresh;

            neuterEveryEntry(byScope);
            neuterEveryEntry(byWhole);

            for (const auto scope : allScopes)
                byScope.resetScopeToDefault(scope);

            byWhole.resetAllToDefault();

            // Asserted against the declarations rather than against a list of IDs, so an entry added
            // to a scope that is never reset fails here instead of going unnoticed.
            for (const auto& declaration : DomainStateConfigs::createEntryDeclarations())
            {
                const auto scoped = byScope.resolve(declaration.id);
                const auto whole = byWhole.resolve(declaration.id);
                const auto original = fresh.resolve(declaration.id);

                expectEquals(byScope.getActiveCount(scoped), byWhole.getActiveCount(whole),
                             declaration.id + " kept a different active count");
                expectEquals(byScope.getActiveCount(scoped), fresh.getActiveCount(original),
                             declaration.id + " is not at its fresh active count");

                for (int element = 0; element < byScope.getElementCount(scoped); ++element)
                    for (int lane = 0; lane < byScope.getStride(scoped); ++lane)
                    {
                        expectEquals(byScope.get(scoped, element, lane),
                                     byWhole.get(whole, element, lane),
                                     declaration.id + " element " + juce::String(element)
                                         + " was left outside every scope");
                        expectEquals(byScope.get(scoped, element, lane),
                                     fresh.get(original, element, lane),
                                     declaration.id + " element " + juce::String(element)
                                         + " is not at its fresh value");
                    }
            }
        }
    }

private:
    // A layout that covers the three shapes the shipping one cannot: a formula-defaulted array, a
    // strided entry, and a range that is not 0..1.
    static constexpr int sawElements = 8;
    static constexpr int curveElements = 4;
    static constexpr int curveStride = 3;

    static const inline juce::String sawID = "test_saw";
    static const inline juce::String curveID = "test_curve";
    static const inline juce::String bipolarID = "test_bipolar";

    /** The saw amplitude series the plugin's real harmonic defaults use, at test scale. */
    static float sawDefault(int element)
    {
        return DomainStateConfigs::standardSeriesGain / (float) (element + 1);
    }

    // Every scope, listed because nothing in the enum enumerates itself. An enumerator added
    // without a line here makes the exhaustiveness case above test a partition it no longer covers,
    // which is why that case reads this list rather than resetting the scopes by name.
    static constexpr ParameterScope allScopes[] { ParameterScope::Global,
                                                  ParameterScope::Oscillator1, ParameterScope::Oscillator2,
                                                  ParameterScope::Oscillator3, ParameterScope::Oscillator4,
                                                  ParameterScope::Oscillator5, ParameterScope::Oscillator6,
                                                  ParameterScope::Oscillator7, ParameterScope::Oscillator8,
                                                  ParameterScope::Modulation,
                                                  ParameterScope::Effects,
                                                  ParameterScope::Mix };

    // A layout with one entry in each scope, which the shipping one cannot provide: every entry it
    // declares is the generator's, so a cross-scope case run against it would reset everything.
    static const inline juce::String globalID = "test_global";
    static const inline juce::String oscillatorID = "test_oscillator";
    static const inline juce::String modulationID = "test_modulation";

    static constexpr float scopedDefault = 0.25f;

    /** A registry holding one entry per scope, all at the same default so a move is unambiguous. */
    static DomainStateRegistry makeScopedRegistry()
    {
        const DomainStateRegistry::DefaultGenerator flat = [](int, int) { return scopedDefault; };

        return DomainStateRegistry {{
            { ParameterScope::Global,      globalID,     DomainStateRegistry::Kind::Float, 1, 1, 0.0f, 1.0f, flat },
            { ParameterScope::Oscillator1, oscillatorID, DomainStateRegistry::Kind::Float, 2, 1, 0.0f, 1.0f, flat },
            { ParameterScope::Modulation,  modulationID, DomainStateRegistry::Kind::Float, 1, 1, 0.0f, 1.0f, flat }
        }};
    }

    /**
        Writes a value that differs from what is there into every element of every shipping entry,
        and grows every active count to its element count.

        Both halves matter: a reset check that neutered only the values could not see an active count
        left behind, and one that wrote the value already present could not see a missed reset at all.
    */
    static void neuterEveryEntry(DomainStateRegistry& registry)
    {
        for (const auto& declaration : DomainStateConfigs::createEntryDeclarations())
        {
            const auto handle = registry.resolve(declaration.id);
            const auto range = registry.getRange(handle);

            for (int element = 0; element < registry.getElementCount(handle); ++element)
                for (int lane = 0; lane < registry.getStride(handle); ++lane)
                {
                    const float current = registry.get(handle, element, lane);
                    const float away = juce::approximatelyEqual(current, range.getEnd()) ? range.getStart()
                                                                                        : range.getEnd();
                    registry.set(handle, element, away, lane);
                }

            registry.setActiveCount(handle, registry.getElementCount(handle));
        }
    }

    /**
        A registry over the synthetic layout described above.

        Returned by value, which is why DomainStateRegistry's non-copyable macro matters here: this
        compiles only because the return is a prvalue the caller constructs in place.
    */
    static DomainStateRegistry makeTestRegistry()
    {
        return DomainStateRegistry {{
            { ParameterScope::Oscillator1, sawID, DomainStateRegistry::Kind::Float, sawElements, 1, 0.0f, 1.0f,
              [](int element, int) { return sawDefault(element); } },

            { ParameterScope::Oscillator1, curveID, DomainStateRegistry::Kind::Float, curveElements,
              curveStride, 0.0f, 1.0f,
              [](int element, int lane) { return element == 0 ? (float) lane * 0.25f : 0.0f; } },

            { ParameterScope::Oscillator1, bipolarID, DomainStateRegistry::Kind::Float, 1, 1, -1.0f, 1.0f,
              [](int, int) { return 0.0f; } }
        }};
    }
};

static DomainStateRegistryTests domainStateRegistryTests;
