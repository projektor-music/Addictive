/*
  ==============================================================================

    AhdsrGraphComponent.cpp
    Created: 23 Aug 2026 2:31:05pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "AhdsrGraphComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Modulation/EnvelopeCurve.h"

//==============================================================================

namespace
{
    // Phosphor (regular) private-use-area codepoints -- see res/Fonts/Icon.otf. Checked against the
    // font's own cmap and against the upstream name-to-codepoint mapping rather than guessed: a
    // wrong codepoint in this range renders a different icon instead of failing.
    constexpr juce::juce_wchar iconFrameCorners = 0xE626;
    constexpr juce::juce_wchar iconCornersOut   = 0xE1D0;

    // A level difference below which a stage is flat, so it has no visible bend to drag.
    constexpr float flatStageEpsilon = 1.0e-4f;

    // Guards every division by a scale or a width. Small enough never to distort a real value.
    constexpr float tinyPositive = 1.0e-6f;
}

AhdsrGraphComponent::AhdsrGraphComponent(ConfigKeys::AhdsrGraphType key, ParameterRegistry& registry)
    : config(ConfigFactory::getInstance().getAhdsrGraphConfig(key))
{
    auto& apvts = registry.getAudioProcessorValueTreeState();

    const std::array<juce::String, ParamCount> ids {
        ParameterConfigs::ampEnvAttackID,
        ParameterConfigs::ampEnvHoldID,
        ParameterConfigs::ampEnvDecayID,
        ParameterConfigs::ampEnvSustainID,
        ParameterConfigs::ampEnvReleaseID,
        ParameterConfigs::ampEnvAttackTensionID,
        ParameterConfigs::ampEnvDecayTensionID,
        ParameterConfigs::ampEnvReleaseTensionID
    };

    for (int i = 0; i < ParamCount; ++i)
    {
        parameters[(size_t) i] = apvts.getParameter(ids[(size_t) i]);

        // A null here means the parameter was never registered, which is a build-time mistake rather
        // than a runtime condition -- so it fails loudly instead of painting a wrong envelope.
        jassert(parameters[(size_t) i] != nullptr);
        parameters[(size_t) i]->addListener(this);
    }

    viewModeButton = std::make_unique<ButtonIconComponent>(config.getToggleButtonKey(),
                                                           juce::String::charToString(iconFrameCorners));
    viewModeButton->onClick = [this]
    {
        viewMode = (viewMode == ViewMode::Absolute) ? ViewMode::Fit : ViewMode::Absolute;

        // Two glyphs, one per mode, each naming what the *next* click does: frame-corners offers to
        // fit the envelope into view, corners-out offers to go back to true relative durations.
        viewModeButton->setIcon(juce::String::charToString(viewMode == ViewMode::Absolute ? iconFrameCorners
                                                                                          : iconCornersOut));
        repaint();
    };
    addAndMakeVisible(*viewModeButton);
}

AhdsrGraphComponent::~AhdsrGraphComponent()
{
    for (auto* parameter : parameters)
        if (parameter != nullptr)
            parameter->removeListener(this);
}

void AhdsrGraphComponent::parameterValueChanged(int, float)
{
    // Called on whichever thread changed the parameter -- the audio thread for host automation --
    // so the repaint has to be handed to the message thread. The SafePointer matters because the
    // queued lambda can outlive this component: removeListener() in the destructor stops any
    // further calls, but cannot recall one already in the queue.
    juce::Component::SafePointer<AhdsrGraphComponent> safeThis(this);
    juce::MessageManager::callAsync([safeThis]
    {
        if (safeThis != nullptr)
            safeThis->repaint();
    });
}

void AhdsrGraphComponent::parameterGestureChanged(int, bool)
{
}

//==============================================================================

AhdsrGraphComponent::SegmentWidths AhdsrGraphComponent::absoluteWidths(const StageTimes& times,
                                                                       float msPerPixel, float plateauPx)
{
    const float scale = juce::jmax(msPerPixel, tinyPositive);

    SegmentWidths widths;
    widths.attack = times.attackMs / scale;
    widths.hold = times.holdMs / scale;
    widths.decay = times.decayMs / scale;
    widths.release = times.releaseMs / scale;
    widths.plateau = plateauPx;
    return widths;
}

AhdsrGraphComponent::SegmentWidths AhdsrGraphComponent::fitWidths(const StageTimes& times, float availablePx,
                                                                  float plateauPx, float minStagePx)
{
    SegmentWidths widths;
    widths.plateau = plateauPx;

    const float timeSpace = juce::jmax(0.0f, availablePx - plateauPx);

    // Not enough room for four floors means the graph is too small to edit in either mode, so the
    // floor is abandoned rather than allowed to overflow the area it exists to fit inside.
    if (timeSpace < minStagePx * 4.0f)
    {
        widths.attack = widths.hold = widths.decay = widths.release = timeSpace * 0.25f;
        return widths;
    }

    // Floor first, then share out only what is left. The other order -- proportional first, then
    // clamping short stages up to the floor -- overflows the available space by whatever the
    // clamping added, which is exactly the space the floor was supposed to come out of.
    const float shareable = timeSpace - minStagePx * 4.0f;
    const float total = times.attackMs + times.holdMs + times.decayMs + times.releaseMs;

    if (total <= 0.0f)
    {
        widths.attack = widths.hold = widths.decay = widths.release = minStagePx + shareable * 0.25f;
        return widths;
    }

    widths.attack = minStagePx + shareable * (times.attackMs / total);
    widths.hold = minStagePx + shareable * (times.holdMs / total);
    widths.decay = minStagePx + shareable * (times.decayMs / total);
    widths.release = minStagePx + shareable * (times.releaseMs / total);
    return widths;
}

//==============================================================================

juce::Colour AhdsrGraphComponent::colour(ConfigKeys::StateColorType key)
{
    const auto& role = ConfigFactory::getInstance().getStateColorConfig(key);
    return ColorManager::getInstance().get(role.getBase());
}

float AhdsrGraphComponent::parameterValue(int index) const
{
    auto* parameter = parameters[(size_t) index];
    return parameter->convertFrom0to1(parameter->getValue());
}

AhdsrGraphComponent::StageTimes AhdsrGraphComponent::currentTimes() const
{
    StageTimes times;
    times.attackMs = parameterValue(Attack);
    times.holdMs = parameterValue(Hold);
    times.decayMs = parameterValue(Decay);
    times.releaseMs = parameterValue(Release);

    // The parameter is decibels; the axis is linear amplitude. The floor converts to exactly zero,
    // so a silent sustain needs no special case here.
    times.sustainLevel = juce::Decibels::decibelsToGain(parameterValue(Sustain),
                                                        ParameterConfigs::ampEnvSustainMinDb);
    return times;
}

float AhdsrGraphComponent::effectiveMsPerPixel(juce::Rectangle<float> plot, const StageTimes& times) const
{
    if (msPerPixel.has_value())
        return juce::jmax(*msPerPixel, tinyPositive);

    // The auto-fit state: derived fresh rather than stored, so the whole envelope stays in view as
    // its durations change. Storing it is what the first zoom does, and that is what pins it.
    const float total = times.attackMs + times.holdMs + times.decayMs + times.releaseMs;
    const float timeSpace = juce::jmax(1.0f, plot.getWidth() - (float) config.getSustainPlateauWidth());
    return juce::jmax(total, 1.0e-3f) / timeSpace;
}

AhdsrGraphComponent::SegmentWidths AhdsrGraphComponent::currentWidths(juce::Rectangle<float> plot) const
{
    const auto times = currentTimes();
    const float plateauPx = (float) config.getSustainPlateauWidth();

    if (viewMode == ViewMode::Fit)
        return fitWidths(times, plot.getWidth(), plateauPx, (float) config.getMinStageWidth());

    return absoluteWidths(times, effectiveMsPerPixel(plot, times), plateauPx);
}

float AhdsrGraphComponent::timeOriginX(juce::Rectangle<float> plot) const
{
    // Fit mode has no pan, and neither does the auto-fit state -- both always start at time zero.
    // Only a zoom that anchored somewhere other than the start moves this.
    if (viewMode == ViewMode::Fit || ! msPerPixel.has_value())
        return plot.getX();

    return plot.getX() - viewStartMs / juce::jmax(*msPerPixel, tinyPositive);
}

float AhdsrGraphComponent::boundaryX(float originX, const SegmentWidths& widths, int segmentsBefore)
{
    const std::array<float, 5> ordered { widths.attack, widths.hold, widths.decay, widths.plateau, widths.release };

    float x = originX;
    for (int i = 0; i < segmentsBefore && i < (int) ordered.size(); ++i)
        x += ordered[(size_t) i];

    return x;
}

float AhdsrGraphComponent::levelToY(juce::Rectangle<float> plot, float level)
{
    return plot.getBottom() - juce::jlimit(0.0f, 1.0f, level) * plot.getHeight();
}

float AhdsrGraphComponent::yToLevel(juce::Rectangle<float> plot, float y)
{
    if (plot.getHeight() <= 0.0f)
        return 0.0f;

    return juce::jlimit(0.0f, 1.0f, (plot.getBottom() - y) / plot.getHeight());
}

std::array<juce::Point<float>, 7> AhdsrGraphComponent::handlePositions(juce::Rectangle<float> plot,
                                                                       const SegmentWidths& widths,
                                                                       const StageTimes& times) const
{
    const float origin = timeOriginX(plot);
    const float top = levelToY(plot, 1.0f);
    const float bottom = levelToY(plot, 0.0f);

    // A bend handle sits at its stage's midpoint, and the curve's height there IS the shape,
    // inverted -- the property that makes dragging one exact rather than solved for.
    const float attackMid = EnvelopeCurve::apply(0.5f, parameterValue(AttackTensionParam));
    const float decayMid = 1.0f + (times.sustainLevel - 1.0f)
                                * EnvelopeCurve::apply(0.5f, parameterValue(DecayTensionParam));
    const float releaseMid = times.sustainLevel
                           * (1.0f - EnvelopeCurve::apply(0.5f, parameterValue(ReleaseTensionParam)));

    return { {
        { boundaryX(origin, widths, 1), top },
        { boundaryX(origin, widths, 2), top },
        { boundaryX(origin, widths, 3), levelToY(plot, times.sustainLevel) },
        { boundaryX(origin, widths, 5), bottom },
        { origin + widths.attack * 0.5f, levelToY(plot, attackMid) },
        { boundaryX(origin, widths, 2) + widths.decay * 0.5f, levelToY(plot, decayMid) },
        { boundaryX(origin, widths, 4) + widths.release * 0.5f, levelToY(plot, releaseMid) }
    } };
}

AhdsrGraphComponent::Handle AhdsrGraphComponent::handleAt(juce::Point<float> point) const
{
    const auto plot = getContentBounds().toFloat();
    const auto positions = handlePositions(plot, currentWidths(plot), currentTimes());

    Handle best = Handle::None;
    float bestDistance = config.getGrabRadius();

    // Strictly nearer rather than nearer-or-equal, so an exact tie goes to the earlier entry -- the
    // boundary handles, which come first and are the likelier intent where the two overlap on a
    // very short stage.
    for (int i = 0; i < (int) positions.size(); ++i)
    {
        const float distance = positions[(size_t) i].getDistanceFrom(point);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = static_cast<Handle>(i + 1);
        }
    }

    return best;
}

void AhdsrGraphComponent::appendStageCurve(juce::Path& path, juce::Rectangle<float> plot, float startX,
                                           float width, float startLevel, float endLevel, float shape)
{
    // One sample per pixel. Finer buys nothing a display can show; coarser makes a steep stage
    // visibly faceted.
    const int steps = juce::jmax(1, (int) std::ceil(width));

    for (int i = 1; i <= steps; ++i)
    {
        const float phase = (float) i / (float) steps;
        const float level = startLevel + (endLevel - startLevel) * EnvelopeCurve::apply(phase, shape);
        path.lineTo(startX + width * phase, levelToY(plot, level));
    }
}

void AhdsrGraphComponent::paint (juce::Graphics& g)
{
    // getContentBounds() rather than getLocalBounds(): the padding band is what keeps a handle at
    // time zero or at full level drawn whole instead of clipped in half by the frame.
    const auto plot = getContentBounds().toFloat();
    const auto border = getBorderBounds();

    g.setColour(colour(config.getBackgroundKey()));
    g.fillRect(border);

    const auto times = currentTimes();
    const auto widths = currentWidths(plot);
    const float origin = timeOriginX(plot);

    const auto outlineColour = colour(config.getOutlineKey());
    const auto curveColour = colour(config.getCurveKey());

    {
        // Clipped to the border box, NOT to the plotting area, and the difference is the whole
        // reason the padding band exists. A handle at full level or at time zero is centred exactly
        // on the plotting area's edge, so clipping there would slice every one of them in half. The
        // border box gives them the padding to be drawn whole in, while still keeping a zoomed-out
        // stage from spilling over the frame and into the margin.
        juce::Graphics::ScopedSaveState saved(g);
        g.reduceClipRegion(border);

        // The two dividers mark where the time axis stops and restarts. Without them the plateau
        // reads as a stage with a duration, which is exactly the misreading a piecewise axis
        // invites.
        g.setColour(outlineColour.withMultipliedAlpha(0.5f));
        g.drawVerticalLine((int) boundaryX(origin, widths, 3), plot.getY(), plot.getBottom());
        g.drawVerticalLine((int) boundaryX(origin, widths, 4), plot.getY(), plot.getBottom());

        juce::Path curve;
        curve.startNewSubPath(origin, levelToY(plot, 0.0f));
        appendStageCurve(curve, plot, origin, widths.attack, 0.0f, 1.0f, parameterValue(AttackTensionParam));
        curve.lineTo(boundaryX(origin, widths, 2), levelToY(plot, 1.0f));
        appendStageCurve(curve, plot, boundaryX(origin, widths, 2), widths.decay,
                         1.0f, times.sustainLevel, parameterValue(DecayTensionParam));
        curve.lineTo(boundaryX(origin, widths, 4), levelToY(plot, times.sustainLevel));
        appendStageCurve(curve, plot, boundaryX(origin, widths, 4), widths.release,
                         times.sustainLevel, 0.0f, parameterValue(ReleaseTensionParam));

        // Closed down to the baseline and filled before the stroke, so the fill sits under the line
        // rather than over it.
        juce::Path filled(curve);
        filled.lineTo(boundaryX(origin, widths, 5), levelToY(plot, 0.0f));
        filled.lineTo(origin, levelToY(plot, 0.0f));
        filled.closeSubPath();

        g.setColour(curveColour.withAlpha(config.getCurveFillOpacity()));
        g.fillPath(filled);

        g.setColour(curveColour);
        g.strokePath(curve, juce::PathStrokeType(config.getCurveThickness(), juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

        const auto positions = handlePositions(plot, widths, times);
        const float nodeRadius = config.getHandleRadius();
        const float bendRadius = config.getTensionHandleRadius();

        g.setColour(colour(config.getHandleKey()));
        for (int i = 0; i < 4; ++i)
            g.fillEllipse(juce::Rectangle<float>(nodeRadius * 2.0f, nodeRadius * 2.0f)
                              .withCentre(positions[(size_t) i]));

        // Bend handles are drawn hollow as well as smaller: they sit on the line itself, so a
        // filled dot would read as part of the curve rather than as a control.
        g.setColour(colour(config.getTensionHandleKey()));
        for (int i = 4; i < 7; ++i)
            g.drawEllipse(juce::Rectangle<float>(bendRadius * 2.0f, bendRadius * 2.0f)
                              .withCentre(positions[(size_t) i]), config.getOutlineWidth() + 1.0f);
    }

    g.setColour(outlineColour);
    g.drawRect(border, (int) config.getOutlineWidth());
}

void AhdsrGraphComponent::resized()
{
    const auto plot = getContentBounds();
    const int size = config.getToggleButtonSize();

    // Top-right, over the plotting area. That corner is the emptiest part of almost any AHDSR
    // shape, since the curve has already fallen to sustain by the time it gets there.
    viewModeButton->setBounds(plot.getRight() - size, plot.getY(), size, size);
}

//==============================================================================

void AhdsrGraphComponent::mouseDown(const juce::MouseEvent& e)
{
    grabbed = handleAt(e.position);

    if (grabbed == Handle::None)
        return;

    const auto plot = getContentBounds().toFloat();
    const auto widths = currentWidths(plot);
    dragStartTimes = currentTimes();

    switch (grabbed)
    {
        case Handle::AttackEnd:  dragStartStageWidth = widths.attack;  break;
        case Handle::HoldEnd:    dragStartStageWidth = widths.hold;    break;
        case Handle::DecayEnd:   dragStartStageWidth = widths.decay;   break;
        case Handle::ReleaseEnd: dragStartStageWidth = widths.release; break;
        default:                 dragStartStageWidth = 0.0f;           break;
    }

    // The sustain corner is the one handle that moves on both axes, so it is the one that opens two
    // gestures. Every other handle opens exactly one.
    switch (grabbed)
    {
        case Handle::AttackEnd:      parameters[Attack]->beginChangeGesture(); break;
        case Handle::HoldEnd:        parameters[Hold]->beginChangeGesture(); break;
        case Handle::DecayEnd:       parameters[Decay]->beginChangeGesture();
                                     parameters[Sustain]->beginChangeGesture(); break;
        case Handle::ReleaseEnd:     parameters[Release]->beginChangeGesture(); break;
        case Handle::AttackTension:  parameters[AttackTensionParam]->beginChangeGesture(); break;
        case Handle::DecayTension:   parameters[DecayTensionParam]->beginChangeGesture(); break;
        case Handle::ReleaseTension: parameters[ReleaseTensionParam]->beginChangeGesture(); break;
        case Handle::None:           break;
    }
}

void AhdsrGraphComponent::mouseUp(const juce::MouseEvent&)
{
    switch (grabbed)
    {
        case Handle::AttackEnd:      parameters[Attack]->endChangeGesture(); break;
        case Handle::HoldEnd:        parameters[Hold]->endChangeGesture(); break;
        case Handle::DecayEnd:       parameters[Decay]->endChangeGesture();
                                     parameters[Sustain]->endChangeGesture(); break;
        case Handle::ReleaseEnd:     parameters[Release]->endChangeGesture(); break;
        case Handle::AttackTension:  parameters[AttackTensionParam]->endChangeGesture(); break;
        case Handle::DecayTension:   parameters[DecayTensionParam]->endChangeGesture(); break;
        case Handle::ReleaseTension: parameters[ReleaseTensionParam]->endChangeGesture(); break;
        case Handle::None:           break;
    }

    grabbed = Handle::None;
}

void AhdsrGraphComponent::setRangedParameter(int index, float value)
{
    auto* parameter = parameters[(size_t) index];
    const auto& range = parameter->getNormalisableRange();
    parameter->setValueNotifyingHost(range.convertTo0to1(juce::jlimit(range.start, range.end, value)));
}

void AhdsrGraphComponent::dragBoundaryHorizontally(const juce::MouseEvent& e, juce::Rectangle<float> plot,
                                                   const SegmentWidths& widths, const StageTimes& times)
{
    // Which parameter this handle writes, how many segments sit to its left, and what its stage
    // measured when the drag began.
    int index = Attack;
    int segmentsBefore = 0;
    float startMs = 0.0f;

    switch (grabbed)
    {
        case Handle::AttackEnd:
            index = Attack;  segmentsBefore = 0; startMs = dragStartTimes.attackMs;  break;
        case Handle::HoldEnd:
            index = Hold;    segmentsBefore = 1; startMs = dragStartTimes.holdMs;    break;
        case Handle::DecayEnd:
            index = Decay;   segmentsBefore = 2; startMs = dragStartTimes.decayMs;   break;
        case Handle::ReleaseEnd:
            index = Release; segmentsBefore = 4; startMs = dragStartTimes.releaseMs; break;
        default:
            return;
    }

    const float origin = timeOriginX(plot);

    if (viewMode == ViewMode::Absolute)
    {
        // Positional: the boundary goes to the time under the pointer. Absolute mode's scale does
        // not depend on the durations, so the handle can sit exactly where the pointer is without
        // moving the axis out from under itself.
        const float stageStartX = boundaryX(origin, widths, segmentsBefore);
        setRangedParameter(index, (e.position.x - stageStartX) * effectiveMsPerPixel(plot, times));
        return;
    }

    // Rate-based, because fit mode's axis rescales the moment a duration changes: a positional
    // handle would widen its own stage, push itself further from the pointer, and chase outward.
    // Measured from the drag's start so the rescale a drag causes cannot feed back into the drag.
    //
    // A stage sitting at zero has no scale of its own to convert with, so it borrows the whole
    // axis's -- otherwise its rate would be zero and the one stage fit mode exists to make
    // reachable could never be grown.
    const float totalMs = times.attackMs + times.holdMs + times.decayMs + times.releaseMs;
    const float msPerPx = (startMs > 0.0f && dragStartStageWidth > 0.0f)
                        ? startMs / dragStartStageWidth
                        : juce::jmax(totalMs, 1.0e-3f) / juce::jmax(widths.timeWidth(), 1.0f);

    const float dx = (float) (e.getPosition().x - e.getMouseDownPosition().x);
    setRangedParameter(index, startMs + dx * msPerPx);
}

void AhdsrGraphComponent::dragVertically(const juce::MouseEvent& e, juce::Rectangle<float> plot,
                                         const StageTimes& times)
{
    const float level = yToLevel(plot, e.position.y);

    if (grabbed == Handle::DecayEnd)
    {
        // Back to decibels the way it came. The floor maps a level of exactly zero to -60 dB rather
        // than to negative infinity, which is why no zero check is needed here.
        setRangedParameter(Sustain, juce::Decibels::gainToDecibels(level, ParameterConfigs::ampEnvSustainMinDb));
        return;
    }

    int index = AttackTensionParam;
    float startLevel = 0.0f;
    float endLevel = 1.0f;

    switch (grabbed)
    {
        case Handle::AttackTension:
            index = AttackTensionParam;  startLevel = 0.0f;               endLevel = 1.0f;               break;
        case Handle::DecayTension:
            index = DecayTensionParam;   startLevel = 1.0f;               endLevel = times.sustainLevel; break;
        case Handle::ReleaseTension:
            index = ReleaseTensionParam; startLevel = times.sustainLevel; endLevel = 0.0f;               break;
        default:
            return;
    }

    // A stage between two equal levels is a flat line with no bend to see, so there is nothing a
    // drag there could mean. Leaving the parameter alone is the honest answer; the alternative is a
    // division by a vanishing denominator that would fling the shape to an extreme.
    const float span = endLevel - startLevel;
    if (std::abs(span) < flatStageEpsilon)
        return;

    // Undoing the stage's own mapping recovers the curve's 0..1 progression, which is what a shape
    // is defined against. This is the falling-stage normalisation the curve model requires of every
    // caller -- without it, dragging a decay's bend upward would bend it the wrong way.
    const float progression = juce::jlimit(0.0f, 1.0f, (level - startLevel) / span);
    setRangedParameter(index, EnvelopeCurve::shapeForMidpointHeight(progression));
}

void AhdsrGraphComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (grabbed == Handle::None)
        return;

    const auto plot = getContentBounds().toFloat();
    const auto times = currentTimes();
    const auto widths = currentWidths(plot);

    if (grabbed == Handle::AttackEnd || grabbed == Handle::HoldEnd
        || grabbed == Handle::DecayEnd || grabbed == Handle::ReleaseEnd)
        dragBoundaryHorizontally(e, plot, widths, times);

    // The sustain corner falls through to both: it is the only handle with a vertical axis of its
    // own, and the three bend handles are vertical only.
    if (grabbed == Handle::DecayEnd || grabbed == Handle::AttackTension
        || grabbed == Handle::DecayTension || grabbed == Handle::ReleaseTension)
        dragVertically(e, plot, times);

    repaint();
}

void AhdsrGraphComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    // Fit mode's widths come from the durations rather than from a zoom, so it has no scale of its
    // own for a wheel to change.
    if (viewMode == ViewMode::Fit)
        return;

    const auto plot = getContentBounds().toFloat();
    const auto times = currentTimes();
    const float currentScale = effectiveMsPerPixel(plot, times);

    // Read live rather than from e.mods, so Ctrl engages and disengages mid-gesture. Finer means a
    // ratio nearer 1, which is why this divides the step's excess above 1 rather than the ratio.
    const bool ctrlDown = juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();
    const float excess = (config.getZoomStepRatio() - 1.0f)
                       / (ctrlDown ? (float) Constants::ctrlFineDragRatio : 1.0f);

    // Wheel up zooms in, which means showing less time across the same width -- fewer milliseconds
    // per pixel, so the ratio is the reciprocal.
    const float ratio = (wheel.deltaY > 0.0f) ? 1.0f / (1.0f + excess) : (1.0f + excess);

    // Whatever time sits under the pointer has to still be under it afterwards -- that is what
    // zooming about the cursor means. Solving for the new left edge is what keeps it there.
    const float pointerOffsetPx = e.position.x - plot.getX();
    const float timeUnderPointer = viewStartMs + pointerOffsetPx * currentScale;
    const float newScale = juce::jmax(currentScale * ratio, tinyPositive);

    msPerPixel = newScale;
    viewStartMs = juce::jmax(0.0f, timeUnderPointer - pointerOffsetPx * newScale);

    repaint();
}
