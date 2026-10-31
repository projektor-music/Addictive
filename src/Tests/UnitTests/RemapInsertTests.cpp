/*
  ==============================================================================

    RemapInsertTests.cpp
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/Inserts/HarmonicInsert.h"
#include "Core/Curve/DrawableCurve.h"
#include "Generate/Overtone/Inserts/RemapInsert.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers the three target operations, the depth lerp that fades each of them, and the axis mapping
    that decides which harmonic reads which part of the curve.

    Three claims here are asserted as EXACT rather than within a tolerance, and each is exact for a
    structural reason rather than by luck. A depth of zero must be a bit-identical no-op, because the
    chain walk only skips a block when ALL THREE depths are zero -- so a remap driving phase alone
    still runs over the volume array, and anything but a bit-identical pass-through there would move
    every null-test baseline. A flat curve at a target's neutral value must be exact for the same
    reason. And mid-curve on the ratio target must be exactly one, because that is what makes a curve
    drawn through the middle of the editor leave the harmonic series alone.

    The neutral value is DIFFERENT for each target and that is deliberate, not an inconsistency:
    volume multiplies (neutral at 1), phase offsets (neutral at 0) and ratio maps exponentially
    (neutral at its middle, 0.5). Depth is what makes that safe -- at depth zero every target is
    untouched whatever the curve says.

    Deliberately not covered: whether the chain walk actually calls this, and in what order. That is
    OvertoneEngine's cook, which has its own suite and its own stub effect.
*/
class RemapInsertTests : public juce::UnitTest
{
public:
    RemapInsertTests() : juce::UnitTest("RemapInsert", "Generate") {}

    void runTest() override
    {
        beginTest("the harmonic axis is logarithmic, pinned at both ends");
        {
            // Harmonic 1 is element 0 and sits at the very left; the topmost partial sits at the very
            // right. Both are exact: 512 is a power of two, so its log is a whole number.
            expectEquals(RemapInsert::harmonicToCurvePosition(0), 0.0f);
            expectEquals(RemapInsert::harmonicToCurvePosition(Constants::harmonicAmount - 1), 1.0f);

            // The property the mapping was chosen for: an octave of harmonics is a constant slice of
            // the width, so the low partials that carry the timbre get room to draw in.
            const float octave = 1.0f / 9.0f;

            expectWithinAbsoluteError(RemapInsert::harmonicToCurvePosition(1), octave, 1.0e-6f);
            expectWithinAbsoluteError(RemapInsert::harmonicToCurvePosition(3), 2.0f * octave, 1.0e-6f);
            expectWithinAbsoluteError(RemapInsert::harmonicToCurvePosition(15), 4.0f * octave, 1.0e-6f);

            // Half the width covers harmonics 1..22, which is the whole argument against a linear
            // axis -- there, harmonic 1 would get 0.2 % of the editor.
            expect(RemapInsert::harmonicToCurvePosition(21) <= 0.5f);
            expect(RemapInsert::harmonicToCurvePosition(22) > 0.5f);

            // Monotonic, so the axis never folds back on itself.
            for (int element = 1; element < Constants::harmonicAmount; ++element)
                expect(RemapInsert::harmonicToCurvePosition(element)
                           > RemapInsert::harmonicToCurvePosition(element - 1));
        }

        beginTest("the ratio map is an octave either way, and its middle is exactly unity");
        {
            // Exact, and the whole reason the map is centred this way: a flat curve drawn through the
            // middle of the editor has to leave the harmonic series precisely where it was.
            expectEquals(RemapInsert::ratioMultiplier(0.5f), 1.0f);

            expectWithinAbsoluteError(RemapInsert::ratioMultiplier(0.0f), 0.5f, 1.0e-6f);
            expectWithinAbsoluteError(RemapInsert::ratioMultiplier(1.0f), 2.0f, 1.0e-6f);
        }

        beginTest("depth zero is a bit-exact no-op on all three targets");
        {
            // A curve that is as far from neutral as it gets on every target at once, so nothing here
            // passes by accident.
            DomainStateRegistry registry;
            const auto handle = registry.resolve(DomainStateConfigs::insertCurveID(0));

            DrawableCurve curve;
            curve.movePoint(0, 0.0f, 0.0f);
            curve.movePoint(1, 1.0f, 1.0f);
            curve.writeTo(registry, handle);

            const RemapInsert insert(registry, 0);

            Arrays before;
            fillWithDefaults(before);

            Arrays after = before;
            auto cooked = viewOf(after);

            insert.apply(cooked, {}, {});

            expectBitIdentical(after, before);

            // And one target at a time, because the walk only skips a block when all three are zero.
            // A remap driving phase alone still runs over the volume and ratio arrays.
            for (const auto& depths : { InsertDepths { 1.0f, 0.0f, 0.0f },
                                        InsertDepths { 0.0f, 1.0f, 0.0f },
                                        InsertDepths { 0.0f, 0.0f, 1.0f } })
            {
                Arrays driven = before;
                auto drivenView = viewOf(driven);

                insert.apply(drivenView, depths, {});

                if (depths.volume == 0.0f)
                    expect(driven.volumes == before.volumes, "an undriven volume array must not move");

                if (depths.phase == 0.0f)
                    expect(driven.phases == before.phases, "an undriven phase array must not move");

                if (depths.ratio == 0.0f)
                    expect(driven.ratios == before.ratios, "an undriven ratio array must not move");
            }
        }

        beginTest("a flat curve at a target's neutral value is exact at every depth");
        {
            DomainStateRegistry registry;

            /** One target, the curve value that leaves it alone, and why that value is the neutral one. */
            struct NeutralCase
            {
                float value;
                InsertDepths depths;
                const char* what;
            };

            const NeutralCase cases[] = {
                { 1.0f, { 1.0f, 0.0f, 0.0f }, "volume multiplies, so one is its neutral" },
                { 0.0f, { 0.0f, 1.0f, 0.0f }, "phase offsets, so zero is its neutral" },
                { 0.5f, { 0.0f, 0.0f, 1.0f }, "ratio maps exponentially, so its middle is its neutral" }
            };

            for (const auto& testCase : cases)
            {
                const auto handle = registry.resolve(DomainStateConfigs::insertCurveID(1));

                DrawableCurve curve;
                curve.movePoint(0, 0.0f, testCase.value);
                curve.movePoint(1, 1.0f, testCase.value);
                curve.writeTo(registry, handle);

                const RemapInsert insert(registry, 1);

                Arrays before;
                fillWithDefaults(before);

                for (const float depth : { 0.25f, 0.5f, 1.0f })
                {
                    Arrays after = before;
                    auto cooked = viewOf(after);

                    InsertDepths depths;
                    depths.volume = testCase.depths.volume * depth;
                    depths.phase  = testCase.depths.phase * depth;
                    depths.ratio  = testCase.depths.ratio * depth;

                    insert.apply(cooked, depths, {});

                    expectBitIdentical(after, before, testCase.what);
                }
            }
        }

        beginTest("volume: a curve falling to zero silences the top and leaves the bottom alone");
        {
            DomainStateRegistry registry;
            const auto handle = registry.resolve(DomainStateConfigs::insertCurveID(2));

            // One at the left, zero at the right: neutral where the fundamental reads, silence where
            // the topmost partial does.
            DrawableCurve curve;
            curve.movePoint(0, 0.0f, 1.0f);
            curve.movePoint(1, 1.0f, 0.0f);
            curve.writeTo(registry, handle);

            const RemapInsert insert(registry, 2);

            Arrays before;
            fillWithDefaults(before);

            Arrays after = before;
            auto cooked = viewOf(after);

            insert.apply(cooked, { 1.0f, 0.0f, 0.0f }, {});

            expectEquals(after.volumes[0], before.volumes[0], "the fundamental reads the curve at one");
            expectWithinAbsoluteError(after.volumes[Constants::harmonicAmount - 1], 0.0f, 1.0e-7f);

            // Monotonically quieter across the whole array, which is what a falling curve means and
            // what a single spot check would not catch.
            for (int element = 1; element < Constants::harmonicAmount; ++element)
                expect(after.volumes[(size_t) element] <= before.volumes[(size_t) element],
                       "harmonic " + juce::String(element + 1) + " got louder under a falling curve");
        }

        beginTest("phase: the curve is added per harmonic and wraps into 0..1");
        {
            DomainStateRegistry registry;
            const auto handle = registry.resolve(DomainStateConfigs::insertCurveID(3));

            // Three quarters of a cycle everywhere. The default phases alternate 0.5 and 0.0, so the
            // even elements land at 1.25 before wrapping -- which is the case that proves the wrap
            // happens at all rather than the array simply holding a legal-looking number.
            DrawableCurve curve;
            curve.movePoint(0, 0.0f, 0.75f);
            curve.movePoint(1, 1.0f, 0.75f);
            curve.writeTo(registry, handle);

            const RemapInsert insert(registry, 3);

            Arrays before;
            fillWithDefaults(before);

            Arrays after = before;
            auto cooked = viewOf(after);

            insert.apply(cooked, { 0.0f, 1.0f, 0.0f }, {});

            expectWithinAbsoluteError(after.phases[0], 0.25f, 1.0e-6f);
            expectWithinAbsoluteError(after.phases[1], 0.75f, 1.0e-6f);

            for (const float phase : after.phases)
                expect(phase >= 0.0f && phase < 1.0f, "a phase left the 0..1 cycle fraction");
        }

        beginTest("ratio: a non-unity curve produces the non-integer ratios nothing else could");
        {
            DomainStateRegistry registry;
            const auto handle = registry.resolve(DomainStateConfigs::insertCurveID(4));

            // A rising curve: the low partials are pulled down towards the fundamental and the high
            // ones are pushed up, which is a stretched, inharmonic series.
            DrawableCurve curve;
            curve.movePoint(0, 0.0f, 0.25f);
            curve.movePoint(1, 1.0f, 0.75f);
            curve.writeTo(registry, handle);

            const RemapInsert insert(registry, 4);

            Arrays before;
            fillWithDefaults(before);

            Arrays after = before;
            auto cooked = viewOf(after);

            insert.apply(cooked, { 0.0f, 0.0f, 1.0f }, {});

            // The fundamental is 1.0 and the curve reads 0.25 there, so it moves off its own number:
            // the played note itself is detuned, which is exactly what "the ratio array is not the
            // harmonic series any more" means.
            expect(after.ratios[0] != before.ratios[0]);
            expect(std::abs(after.ratios[0] - std::round(after.ratios[0])) > 1.0e-3f,
                   "the fundamental itself must land off a whole number");

            int nonIntegerCount = 0;

            for (int element = 0; element < Constants::harmonicAmount; ++element)
            {
                const float ratio = after.ratios[(size_t) element];

                expect(std::isfinite(ratio), "a remapped ratio must stay finite");

                if (std::abs(ratio - std::round(ratio)) > 1.0e-3f)
                    ++nonIntegerCount;
            }

            // A quarter is a deliberately loose floor. The claim being made is that the array is no
            // longer the harmonic series -- where the default has exactly zero non-integer entries --
            // not that some precise fraction of it lands between the integers.
            expect(nonIntegerCount > Constants::harmonicAmount / 4,
                   "a stretched series should be largely off the integers");
        }

        beginTest("depth one half lands halfway between untouched and fully applied");
        {
            DomainStateRegistry registry;
            const auto handle = registry.resolve(DomainStateConfigs::insertCurveID(0));

            DrawableCurve curve;
            curve.movePoint(0, 0.0f, 0.2f);
            curve.movePoint(1, 1.0f, 0.9f);
            curve.writeTo(registry, handle);

            const RemapInsert insert(registry, 0);

            Arrays original;
            fillWithDefaults(original);

            for (const auto& full : { InsertDepths { 1.0f, 0.0f, 0.0f },
                                      InsertDepths { 0.0f, 1.0f, 0.0f },
                                      InsertDepths { 0.0f, 0.0f, 1.0f } })
            {
                Arrays applied = original;
                auto appliedView = viewOf(applied);
                insert.apply(appliedView, full, {});

                InsertDepths half;
                half.volume = full.volume * 0.5f;
                half.phase  = full.phase * 0.5f;
                half.ratio  = full.ratio * 0.5f;

                Arrays halfway = original;
                auto halfwayView = viewOf(halfway);
                insert.apply(halfwayView, half, {});

                // Phase is deliberately absent from this check. Its operation wraps, so half of a
                // full offset is not the midpoint of the wrapped result -- a full offset landing at
                // 0.25 after wrapping past 1.0 sits nowhere near halfway between 0.5 and 0.25. The
                // lerp is still exactly the same arithmetic; it is the assertion that does not hold.
                for (const int element : { 0, 1, 7, 63, 255, Constants::harmonicAmount - 1 })
                {
                    const auto index = (size_t) element;

                    if (full.volume > 0.0f)
                        expectWithinAbsoluteError(halfway.volumes[index],
                                                  midpoint(original.volumes[index],
                                                           applied.volumes[index]), 1.0e-6f);

                    if (full.ratio > 0.0f)
                        expectWithinAbsoluteError(halfway.ratios[index],
                                                  midpoint(original.ratios[index],
                                                           applied.ratios[index]), 1.0e-4f);
                }
            }
        }

        beginTest("phase depth above 100 % keeps wrapping");
        {
            // At 100 % depth a curve value of 1 is a WHOLE CYCLE, i.e. a no-op, so only the middle
            // of the axis did anything and the maximum effect sat at 0.5. That is why the phase
            // target read as soft. Ten cycles is enough for the curve to wrap repeatedly across the
            // harmonic axis, so neighbouring harmonics land far apart.
            expectWithinAbsoluteError(RemapInsert::remappedPhase(0.0f, 0.1f, 5.0f), 0.5f, 1.0e-5f);
            expectWithinAbsoluteError(RemapInsert::remappedPhase(0.0f, 0.2f, 5.0f), 0.0f, 1.0e-5f);
            expectWithinAbsoluteError(RemapInsert::remappedPhase(0.0f, 0.25f, 5.0f), 0.25f, 1.0e-5f);
            expectWithinAbsoluteError(RemapInsert::remappedPhase(0.5f, 0.15f, 5.0f), 0.25f, 1.0e-5f);

            // Still a phase, and still not a constant -- a rule that clamped instead of wrapping
            // would satisfy the range and destroy the effect.
            float lowest = 1.0f, highest = 0.0f;

            for (int step = 0; step <= 100; ++step)
            {
                const float wrapped = RemapInsert::remappedPhase(0.0f, (float) step / 100.0f, 5.0f);

                expect(wrapped >= 0.0f && wrapped < 1.0f,
                       "a curve value of " + juce::String(step) + "/100 left the 0..1 range");

                lowest  = juce::jmin(lowest, wrapped);
                highest = juce::jmax(highest, wrapped);
            }

            expect(highest - lowest > 0.9f, "the phase target collapsed to a constant at high depth");
        }

        beginTest("Phase Cycles turns the phase offset into an onset in whole cycles");
        {
            DomainStateRegistry registry;
            const auto handle = registry.resolve(DomainStateConfigs::insertCurveID(3));

            const auto flatAt = [&registry, &handle](const float level)
            {
                DrawableCurve curve;
                curve.movePoint(0, 0.0f, level);
                curve.movePoint(1, 1.0f, level);
                curve.writeTo(registry, handle);
            };

            const RemapInsert insert(registry, 3);

            InsertDepths cycles { 0.0f, 10.0f, 0.0f };
            cycles.phaseCycles = true;

            // A whole number of cycles late is the same start phase, delayed.
            flatAt(1.0f);

            Arrays whole;
            fillWithDefaults(whole);
            const auto drawn = whole.phases;
            auto wholeView = viewOf(whole);
            insert.apply(wholeView, cycles, {});

            for (int h = 0; h < Constants::harmonicAmount; ++h)
            {
                expectWithinAbsoluteError(whole.onsetCycles[(size_t) h], 10.0f, 1.0e-5f);
                expectWithinAbsoluteError(whole.phases[(size_t) h], drawn[(size_t) h], 1.0e-4f);
            }

            // Two and a half cycles late moves the start phase back by a half.
            flatAt(0.25f);

            Arrays half;
            fillWithDefaults(half);
            half.phases.fill(0.1f);
            auto halfView = viewOf(half);
            insert.apply(halfView, cycles, {});

            expectWithinAbsoluteError(half.onsetCycles[0], 2.5f, 1.0e-5f);
            expectWithinAbsoluteError(half.phases[0], 0.6f, 1.0e-4f);

            // Off, the phase wraps exactly as before and nothing is delayed.
            Arrays wrapped;
            fillWithDefaults(wrapped);
            wrapped.phases.fill(0.1f);
            auto wrappedView = viewOf(wrapped);
            insert.apply(wrappedView, { 0.0f, 10.0f, 0.0f }, {});

            for (int h = 0; h < Constants::harmonicAmount; ++h)
            {
                expectEquals(wrapped.onsetCycles[(size_t) h], 0.0f);
                expectEquals(wrapped.phases[(size_t) h], RemapInsert::remappedPhase(0.1f, 0.25f, 10.0f));
            }
        }

        beginTest("ratio depth above 200 % silences the lower half of the curve");
        {
            // ACCEPTED BEHAVIOUR, pinned here so nobody rediscovers it as a bug. The depth is a
            // linear blend, so past 100 % it extrapolates: r * (1 + d(m - 1)) crosses zero at
            // d = 1/(1 - m), which is worst at m = 0.5 and therefore at depth 200 %. A negative
            // frequency is silenced outright rather than folded back, so more depth buys dropout
            // downward where it buys pitch upward. Exponential depth would be symmetric and was
            // costed and rejected -- the dropout is wanted as an effect.
            //
            // At depth 3 the crossing sits at m = 2/3, i.e. a curve value of about 0.2075.
            expectWithinAbsoluteError(RemapInsert::remappedRatio(1.0f, 0.0f, 3.0f), -0.5f, 1.0e-5f);

            expect(RemapInsert::remappedRatio(1.0f, 0.1f, 3.0f) <= 0.0f);
            expect(RemapInsert::remappedRatio(1.0f, 0.2f, 3.0f) <= 0.0f);

            // And the crossing is where the arithmetic says, not merely somewhere: just above it the
            // ratio is positive again.
            expect(RemapInsert::remappedRatio(1.0f, 0.25f, 3.0f) > 0.0f,
                   "the whole lower half went silent, which is not what the blend does");

            // The midline is untouched at every depth, because m is exactly 1 there. That is what
            // stops the asymmetry from being a bias.
            expectEquals(RemapInsert::remappedRatio(3.0f, 0.5f, 3.0f), 3.0f);
        }

        beginTest("ratio depth above 100 % keeps rising above the midline");
        {
            // The other half of the asymmetry. Upward there is no crossing to hit: the top of the
            // curve doubles the ratio at 100 %, and depth simply keeps multiplying -- 1000 % is
            // about three and a half octaves, until Nyquist silences it.
            expectWithinAbsoluteError(RemapInsert::remappedRatio(1.0f, 1.0f, 10.0f), 11.0f, 1.0e-4f);
            expectWithinAbsoluteError(RemapInsert::remappedRatio(2.0f, 1.0f, 10.0f), 22.0f, 1.0e-4f);
            expectWithinAbsoluteError(RemapInsert::remappedRatio(1.0f, 1.0f, 3.0f), 4.0f, 1.0e-4f);
        }

        beginTest("each target reports its own depth range");
        {
            // Guards against one range object being reused for all three, which is what the code did
            // until 2026-09-06 and is the mistake this splits. Volume keeps its ceiling because a
            // curve value cannot exceed 1, so depth past 100 % buys no boost and instead drives the
            // volume negative below 0.9 -- a polarity flip rather than a level.
            AddictiveAudioProcessor processor;

            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

            for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
            {
                auto* volume = apvts.getParameter(ParameterConfigs::insertDepthVolumeID(block));
                auto* phase  = apvts.getParameter(ParameterConfigs::insertDepthPhaseID(block));
                auto* ratio  = apvts.getParameter(ParameterConfigs::insertDepthRatioID(block));

                expect(volume != nullptr && phase != nullptr && ratio != nullptr,
                       "block " + juce::String(block) + " is missing a depth parameter");

                expectEquals(volume->getNormalisableRange().end,
                             ParameterConfigs::insertDepthVolumeMax,
                             "block " + juce::String(block) + "'s volume depth has the wrong ceiling");
                expectEquals(phase->getNormalisableRange().end,
                             ParameterConfigs::insertDepthPhaseMax,
                             "block " + juce::String(block) + "'s phase depth has the wrong ceiling");
                expectEquals(ratio->getNormalisableRange().end,
                             ParameterConfigs::insertDepthRatioMax,
                             "block " + juce::String(block) + "'s ratio depth has the wrong ceiling");

                // The three cannot all be the same number, or this case would pass against the one
                // shared range it exists to rule out.
                expect(ParameterConfigs::insertDepthVolumeMax != ParameterConfigs::insertDepthPhaseMax,
                       "the three ceilings are identical, so this case proves nothing");
            }
        }

        beginTest("the type describes itself as reaching all three targets, with an editor");
        {
            const auto description = RemapInsert::describe();

            expect(description.name.isNotEmpty());
            expect(description.targets.volume && description.targets.phase && description.targets.ratio,
                   "no face toggle should be greyed on a remap");
            expect(description.hasExpandedEditor, "a curve cannot be drawn on the compact face");
            expect(description.parameterNames.isEmpty(),
                   "the curve is the control; none of the five generic parameters is used");
        }

        beginTest("the type supplies a preview painter and names the entries it depends on");
        {
            const auto description = RemapInsert::describe();

            expect(description.paintPreview != nullptr,
                   "the compact face has nothing to draw without a painter");
            expect(description.previewWatchIds != nullptr,
                   "a preview nothing watches is a snapshot of whatever the curve held when it was built");

            // Per block, because describe() is type-level while the entry a preview reads is not.
            for (const int block : { 0, 3 })
            {
                const auto ids = description.previewWatchIds(block, 0);

                expectEquals(ids.size(), 1);
                expectEquals(ids[0], DomainStateConfigs::insertCurveID(block));
            }
        }

        beginTest("the preview samples the same curve the effect applies");
        {
            DomainStateRegistry registry;
            const auto handle = registry.resolve(DomainStateConfigs::insertCurveID(0));

            // A shape with a corner in it, so a painter that ignored the interior point would differ
            // from valueAt() somewhere rather than nowhere.
            DrawableCurve curve;
            curve.movePoint(0, 0.0f, 0.2f);
            curve.movePoint(1, 1.0f, 0.9f);
            curve.addPoint(0.5f, 0.05f);
            curve.writeTo(registry, handle);

            DrawableCurve stored;
            stored.readFrom(registry, handle);

            // The band an occupied slot gives the preview at the default window, so this runs on the
            // size the face actually produces.
            const juce::Rectangle<int> band { 8, 4, 176, 75 };

            expectEquals(RemapInsert::previewPointFor(band, stored, band.getX()).x, (float) band.getX());
            expectEquals(RemapInsert::previewPointFor(band, stored, band.getRight() - 1).x,
                         (float) (band.getRight() - 1));

            // The first and last pixel column read the curve's two ends exactly, so the drawn shape
            // spans the band rather than stopping short of it.
            expectWithinAbsoluteError(curveValueOf(band, RemapInsert::previewPointFor(band, stored, band.getX())),
                                      stored.valueAt(0.0f), 1.0e-5f);
            expectWithinAbsoluteError(curveValueOf(band, RemapInsert::previewPointFor(band, stored, band.getRight() - 1)),
                                      stored.valueAt(1.0f), 1.0e-5f);

            // Every column in between: what the picture places is what the cook would apply.
            for (int x = band.getX(); x < band.getRight(); ++x)
            {
                const float position = (float) (x - band.getX()) / (float) (band.getWidth() - 1);

                expectWithinAbsoluteError(curveValueOf(band, RemapInsert::previewPointFor(band, stored, x)),
                                          stored.valueAt(position), 1.0e-5f);
            }
        }

        beginTest("the preview is flipped, and a flat curve fills the band's own rows");
        {
            const juce::Rectangle<int> band { 0, 0, 40, 30 };

            DrawableCurve top;
            top.movePoint(0, 0.0f, 1.0f);
            top.movePoint(1, 1.0f, 1.0f);

            DrawableCurve bottom;
            bottom.movePoint(0, 0.0f, 0.0f);
            bottom.movePoint(1, 1.0f, 0.0f);

            // A value of 1 is drawn on the band's first row and a value of 0 on its last, rather than
            // on its geometric edges -- a stroke centred on the edge would be half outside the slot.
            expectEquals(RemapInsert::previewPointFor(band, top, 10).y, (float) band.getY());
            expectEquals(RemapInsert::previewPointFor(band, bottom, 10).y, (float) (band.getBottom() - 1));
        }
    }

private:
    /** The three harmonic arrays, owned by value so a case can keep a before and an after. */
    struct Arrays
    {
        std::array<float, Constants::harmonicAmount> volumes {};
        std::array<float, Constants::harmonicAmount> phases {};
        std::array<float, Constants::harmonicAmount> ratios {};
        std::array<float, Constants::harmonicAmount> onsetCycles {};
    };

    /** The cook's own view onto one Arrays, which is what an insert is actually handed. */
    static CookedArrays viewOf(Arrays& arrays)
    {
        return { arrays.volumes, arrays.phases, arrays.ratios, arrays.onsetCycles };
    }

    /** The three declared defaults: the saw series, the alternating phases and the harmonic series. */
    static void fillWithDefaults(Arrays& arrays)
    {
        for (int element = 0; element < Constants::harmonicAmount; ++element)
        {
            arrays.volumes[(size_t) element] = DomainStateConfigs::harmonicVolumeDefault(element);
            arrays.phases[(size_t) element]  = DomainStateConfigs::harmonicPhaseDefault(element);
            arrays.ratios[(size_t) element]  = DomainStateConfigs::harmonicRatioDefault(element);
        }
    }

    /** The curve value a preview point stands for, recovered from where the painter placed it. */
    static float curveValueOf(const juce::Rectangle<int> band, const juce::Point<float> point)
    {
        return 1.0f - (point.y - (float) band.getY()) / (float) (band.getHeight() - 1);
    }

    /** Exactly halfway, written the way the lerp is so the two round the same way. */
    static float midpoint(const float from, const float to)
    {
        return from + (to - from) * 0.5f;
    }

    /** Asserts all three arrays came back bit for bit, which several cases depend on rather than nearly. */
    void expectBitIdentical(const Arrays& actual, const Arrays& expected, const juce::String& what = {})
    {
        expect(actual.volumes == expected.volumes, "volumes moved: " + what);
        expect(actual.phases == expected.phases, "phases moved: " + what);
        expect(actual.ratios == expected.ratios, "ratios moved: " + what);
    }
};

static RemapInsertTests remapInsertTests;
