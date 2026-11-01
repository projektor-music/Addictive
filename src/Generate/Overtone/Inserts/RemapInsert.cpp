/*
  ==============================================================================

    RemapInsert.cpp
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "RemapInsert.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Util/Constants.h"

// Reached for the preview's colour, thickness and fill opacity, so the compact picture and the
// expanded editor are styled from ONE registration rather than from two that merely ought to match.
// Only paintPreview() uses it, and it is a message-thread function -- nothing on the audio path here
// touches a config.
#include "Graphics/Configs/ConfigFactory.h"

// Reached for exactly one thing: wrappedPhaseCycles(). An effect otherwise knows nothing about the
// engine, and this include sits in the .cpp so the interface still does not. Duplicating four lines
// of phase arithmetic was the alternative, and it is the worse one -- that rule decides whether a
// patch renders the samples it always did, and every recorded null baseline was made with THIS
// implementation of it. Two copies that merely ought to agree is the shape of bug this codebase
// keeps a single implementation of shared arithmetic to avoid.
#include "Generate/Overtone/OvertoneEngine.h"

#include <cmath>

//==============================================================================

namespace
{
    /**
        One over the log of the harmonic count, so the axis mapping is a multiply rather than a
        second logarithm.

        A namespace-scope constant rather than a function-local static, because a function-local one
        carries a thread-safe-initialisation guard that would be tested on every one of the 512 calls
        a cook makes. Initialised before main; nothing reads it during static initialisation.
    */
    const float curveAxisScale = 1.0f / std::log2((float) Constants::harmonicAmount);

    /**
        `from` moved `amount` of the way towards `to`.

        Written out rather than taken from juce::jmap so the exactness at both ends is visible: at
        amount 0 the second term is a literal zero, so the result is `from` bit for bit -- which is
        what several of this effect's contracts rest on.
    */
    float lerp(const float from, const float to, const float amount) noexcept
    {
        return from + (to - from) * amount;
    }

}

//==============================================================================

RemapInsert::RemapInsert(const DomainStateRegistry& domainState, const int block, const int generator)
    : state(domainState),
      curveHandle(domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::insertCurveID(block))))
{
    jassert(curveHandle.isValid());
}

juce::String RemapInsert::displayName()
{
    return "Remap";
}

InsertDescription RemapInsert::describe()
{
    InsertDescription description;

    description.name = displayName();
    description.targets = { true, true, true };
    description.hasExpandedEditor = true;
    description.hasPhaseCycles = true;

    // Left empty on purpose. The curve IS this effect's control, so none of the block's five generic
    // parameters is claimed -- and a name here would put a depth-shaped control on the compact face
    // that drives nothing.
    description.parameters = {};

    description.paintPreview    = &paintPreview;
    description.previewWatchIds = &previewWatchIds;

    return description;
}

juce::StringArray RemapInsert::previewWatchIds(const int block, const int generator)
{
    return { DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::insertCurveID(block)) };
}

juce::Point<float> RemapInsert::previewPointFor(const juce::Rectangle<int> area,
                                                const DrawableCurve& curve, const int x) noexcept
{
    // Guarded rather than assumed. A band one pixel wide has no span to divide by, and the slot's own
    // minimum height does not protect this -- a mid-resize pass can hand over any rectangle at all.
    const float span = (float) juce::jmax(1, area.getWidth() - 1);
    const float rise = (float) juce::jmax(1, area.getHeight() - 1);

    const float position = juce::jlimit(0.0f, 1.0f, (float) (x - area.getX()) / span);

    return { (float) x, (float) area.getY() + (1.0f - curve.valueAt(position)) * rise };
}

void RemapInsert::paintPreview(juce::Graphics& g, const juce::Rectangle<int> area,
                               const DomainStateRegistry& state, const InsertParams&, const int block, const int generator)
{
    if (area.isEmpty())
        return;

    // Read on every paint rather than cached, for the same reason apply() reads on every cook: the
    // curve is live state an editor and a preset load both rewrite underneath this.
    DrawableCurve curve;
    curve.readFrom(state, state.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::insertCurveID(block))));

    const auto& config = ConfigFactory::getInstance().getCurveEditorConfig(ConfigKeys::RemapCurveEditor);

    // Inset inside the outline, so a curve at either extreme stays inside the frame rather than on it.
    const auto plot = area.withTrimmedTop(2).withTrimmedBottom(1);

    juce::Path line;

    for (int x = area.getX(); x < area.getRight(); ++x)
    {
        const auto point = previewPointFor(plot, curve, x);

        if (x == area.getX())
            line.startNewSubPath(point);
        else
            line.lineTo(point);
    }

    // Filled down to the band's floor before the line is stroked, the way the expanded editor reads.
    // At 30px a hairline alone is hard to follow, and the fill is what makes the shape legible at the
    // generator's minimum height without a second, smaller style to tune.
    juce::Path fill(line);
    fill.lineTo((float) (plot.getRight() - 1), (float) plot.getBottom());
    fill.lineTo((float) plot.getX(), (float) plot.getBottom());
    fill.closeSubPath();

    const auto& role = ConfigFactory::getInstance().getStateColorConfig(config.getCurveKey());
    const auto curveColour = ColorManager::getInstance().get(role.getBase());

    g.setColour(curveColour.withAlpha(config.getCurveFillOpacity()));
    g.fillPath(fill);

    g.setColour(curveColour);
    g.strokePath(line, juce::PathStrokeType(config.getCurveThickness()));

    // The curve editor's own outline, so the preview reads as the same graph the expanded editor shows.
    const auto& outline = ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey());
    g.setColour(ColorManager::getInstance().get(outline.getBase()));
    g.drawRect(area, (int) config.getOutlineWidth());
}

float RemapInsert::harmonicToCurvePosition(const int element) noexcept
{
    return std::log2(1.0f + (float) element) * curveAxisScale;
}

float RemapInsert::ratioMultiplier(const float curveValue) noexcept
{
    // exp2 rather than pow, because exp2(0) is exactly 1 and a curve drawn flat through the middle of
    // the editor has to leave the harmonic series bit-identical.
    return std::exp2(2.0f * juce::jlimit(0.0f, 1.0f, curveValue) - 1.0f);
}

float RemapInsert::remappedVolume(const float volume, const float curveValue,
                                  const float depth) noexcept
{
    return lerp(volume, volume * curveValue, depth);
}

float RemapInsert::remappedPhase(const float phase, const float curveValue,
                                 const float depth) noexcept
{
    return OvertoneEngine::wrappedPhaseCycles(lerp(phase, phase + curveValue, depth));
}

float RemapInsert::delayedPhase(const float phase, const float curveValue, const float depth) noexcept
{
    // Moved back rather than forward: a harmonic shifted later in time is the earlier phase, started late.
    return OvertoneEngine::wrappedPhaseCycles(phase - curveValue * depth);
}

float RemapInsert::remappedRatio(const float ratio, const float curveValue,
                                 const float depth) noexcept
{
    return lerp(ratio, ratio * ratioMultiplier(curveValue), depth);
}

void RemapInsert::apply(CookedArrays& arrays, const InsertDepths& depths,
                        const InsertParams& params) const noexcept
{
    juce::ignoreUnused(params);

    // Read once per call rather than held as a member, because the curve is live state an editor and
    // a preset load both rewrite. It is 48 relaxed atomic loads and a repair pass -- no allocation,
    // and the cook runs at most once per block.
    DrawableCurve curve;
    curve.readFrom(state, curveHandle);

    // Hoisted out of the loop, and not merely for speed: a target at exactly zero depth is SKIPPED
    // rather than lerped by zero, which is what makes its array come back bit-identical. The walk
    // only skips a block when all three are zero, so an effect driving one target still runs over the
    // other two arrays and must leave them untouched to the bit.
    const bool drivesVolume = depths.volume != 0.0f;
    const bool drivesPhase  = depths.phase != 0.0f;
    const bool drivesRatio  = depths.ratio != 0.0f;

    if (! (drivesVolume || drivesPhase || drivesRatio))
        return;

    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        const auto index = (size_t) h;

        // One curve read per harmonic, shared by all three targets. They read the same position by
        // definition -- it is one curve over one axis, not three.
        const float curveValue = curve.valueAt(harmonicToCurvePosition(h));

        if (drivesVolume)
            arrays.volumes[index] = remappedVolume(arrays.volumes[index], curveValue, depths.volume);

        if (drivesPhase && depths.phaseCycles)
        {
            arrays.onsetCycles[index] += curveValue * depths.phase;
            arrays.phases[index] = delayedPhase(arrays.phases[index], curveValue, depths.phase);
        }
        else if (drivesPhase)
        {
            arrays.phases[index] = remappedPhase(arrays.phases[index], curveValue, depths.phase);
        }

        if (drivesRatio)
            arrays.ratios[index] = remappedRatio(arrays.ratios[index], curveValue, depths.ratio);
    }
}
