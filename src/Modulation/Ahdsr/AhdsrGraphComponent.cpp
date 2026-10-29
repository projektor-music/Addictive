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
#include "Graphics/Navigation/NavigationStep.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Modulation/EnvelopeCurve.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    // Phosphor (regular) private-use-area codepoint -- see res/Fonts/Icon.otf. Checked against the
    // font's own cmap and against the upstream name-to-codepoint mapping rather than guessed: a
    // wrong codepoint in this range renders a different icon instead of failing.
    constexpr juce::juce_wchar iconFrameCorners = 0xE626;

    // A level difference below which a stage is flat, so it has no visible bend to drag.
    constexpr float flatStageEpsilon = 1.0e-4f;

    // A drag anchor this close to an edge has no room on that side, so no gain there means anything.
    constexpr float noDragRoomEpsilon = 1.0e-4f;

    // Guards every division by a scale or a width. Small enough never to distort a real value.
    constexpr float tinyPositive = 1.0e-6f;
}

AhdsrGraphComponent::AhdsrGraphComponent(ConfigKeys::AhdsrGraphType key, ParameterRegistry& registry)
    : config(ConfigFactory::getInstance().getAhdsrGraphConfig(key)),
      visibleMs(config.getDefaultVisibleMs())
{
    // A navigation level: a bordered section the keyboard steps into.
    setNavigationRole(Role::Level);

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

    // One glyph, permanently: an action has one meaning, so there is nothing for a second glyph to
    // say. frame-corners reads as "fit this into view", which is the whole of what pressing it does.
    fitButton = std::make_unique<ButtonIconComponent>(config.getFitButtonKey(),
                                                      juce::String::charToString(iconFrameCorners));
    ManualAnchor::set(*fitButton, ManualAnchors::ampEnvFit);
    fitButton->onClick = [this] { fitToEnvelope(); };
    fitButton->setTitle("Fit Envelope");
    addAndMakeVisible(*fitButton);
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
        {
            // The view itself has not moved, but the envelope's total has -- and that IS the
            // extent, so anything mirroring the view is now out of date even though nothing here
            // scrolled.
            safeThis->notifyViewChanged();
            safeThis->repaint();
        }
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

float AhdsrGraphComponent::msPerPixelFor(float visibleMs, float timeWidthPx)
{
    return juce::jmax(visibleMs, tinyPositive) / juce::jmax(timeWidthPx, tinyPositive);
}

float AhdsrGraphComponent::maxVisibleMsFor(const float envelopeMs, const float minWidthFraction)
{
    // Clamped rather than trusted: a zero fraction would divide, and one above 1 would demand an
    // envelope wider than the axis it is drawn on.
    const float fraction = juce::jlimit(0.01f, 1.0f, minWidthFraction);

    return juce::jmax(envelopeMs, tinyPositive) / fraction;
}

float AhdsrGraphComponent::fitVisibleMs(const StageTimes& times)
{
    return juce::jmax(times.attackMs + times.holdMs + times.decayMs + times.releaseMs, tinyPositive);
}

AhdsrGraphComponent::ViewRange AhdsrGraphComponent::getViewRange() const
{
    ViewRange range;
    range.startMs = viewStartMs;
    range.visibleMs = visibleMs;

    // Stretching the extent to cover wherever the view actually is, rather than clamping the view
    // into a fixed extent. Both keep a scrollbar consistent; only this one leaves the picture alone
    // when a stage is shortened out from under a scrolled-away view.
    range.extentMs = juce::jmax(fitVisibleMs(currentTimes()), viewStartMs + visibleMs);
    return range;
}

void AhdsrGraphComponent::setViewStart(float startMs)
{
    viewStartMs = juce::jmax(0.0f, startMs);
    repaint();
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

float AhdsrGraphComponent::timeWidthPx(juce::Rectangle<float> plot) const
{
    return plot.getWidth() - (float) config.getSustainPlateauWidth();
}

float AhdsrGraphComponent::effectiveMsPerPixel(juce::Rectangle<float> plot) const
{
    // Derived from the span rather than stored, so a resize changes how much fits on screen instead
    // of silently changing what the stored number means.
    return msPerPixelFor(visibleMs, timeWidthPx(plot));
}

void AhdsrGraphComponent::fitToEnvelope()
{
    visibleMs = fitVisibleMs(currentTimes());
    viewStartMs = 0.0f;

    notifyViewChanged();
    repaint();
}

void AhdsrGraphComponent::notifyViewChanged()
{
    if (onViewChanged != nullptr)
        onViewChanged();
}

AhdsrGraphComponent::SegmentWidths AhdsrGraphComponent::currentWidths(juce::Rectangle<float> plot) const
{
    return absoluteWidths(currentTimes(), effectiveMsPerPixel(plot),
                          (float) config.getSustainPlateauWidth());
}

float AhdsrGraphComponent::timeOriginX(juce::Rectangle<float> plot) const
{
    // Only a zoom that anchored somewhere other than the start moves this off the left edge.
    return plot.getX() - viewStartMs / effectiveMsPerPixel(plot);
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

    std::array<juce::Point<float>, 7> positions { {
        { boundaryX(origin, widths, 1), top },
        { boundaryX(origin, widths, 2), top },
        { boundaryX(origin, widths, 3), levelToY(plot, times.sustainLevel) },
        { boundaryX(origin, widths, 5), bottom },
        { origin + widths.attack * 0.5f, levelToY(plot, attackMid) },
        { boundaryX(origin, widths, 2) + widths.decay * 0.5f, levelToY(plot, decayMid) },
        { boundaryX(origin, widths, 4) + widths.release * 0.5f, levelToY(plot, releaseMid) }
    } };

    return positions;
}

bool AhdsrGraphComponent::isHandleShown(Handle handle, juce::Point<float> position, const SegmentWidths& widths) const
{
    const auto border = getBorderBounds().toFloat();

    if (position.x < border.getX() || position.x > border.getRight())
        return false;

    // On a steep stage the bend handle sits on top of the boundary handles and only gets in their way.
    const float minWidth = config.getMinTensionStageWidth();

    switch (handle)
    {
        case Handle::AttackTension:  return widths.attack >= minWidth;
        case Handle::DecayTension:   return widths.decay >= minWidth;
        case Handle::ReleaseTension: return widths.release >= minWidth;
        default:                     return true;
    }
}

AhdsrGraphComponent::Handle AhdsrGraphComponent::handleAt(juce::Point<float> point) const
{
    const auto plot = getContentBounds().toFloat();
    const auto widths = currentWidths(plot);
    const auto positions = handlePositions(plot, widths, currentTimes());

    Handle best = Handle::None;
    float bestDistance = config.getGrabRadius();

    // Strictly nearer rather than nearer-or-equal, so an exact tie goes to the earlier entry -- the
    // boundary handles, which come first and are the likelier intent where the two overlap on a
    // very short stage.
    for (int i = 0; i < (int) positions.size(); ++i)
    {
        if (!isHandleShown(static_cast<Handle>(i + 1), positions[(size_t) i], widths))
            continue;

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
    // getContentBounds() rather than getLocalBounds(): the padding keeps the curve's full level off the
    // frame, and the bottom has none, so the floor meets the scrollbar.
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
        // Clipped to the border box, so a zoomed-out stage cannot spill over the frame and into the
        // margin.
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
    }

    g.setColour(outlineColour);
    g.drawRect(border, (int) config.getOutlineWidth());

    // After the frame and outside its clip, so a handle on the frame's edge sits on the line it marks
    // and is cut only by the component's own bounds.
    const auto positions = handlePositions(plot, widths, times);
    const float nodeRadius = config.getHandleRadius();
    const float bendRadius = config.getTensionHandleRadius();

    g.setColour(colour(config.getHandleKey()));
    for (int i = 0; i < 4; ++i)
        if (isHandleShown(static_cast<Handle>(i + 1), positions[(size_t) i], widths))
            g.fillEllipse(juce::Rectangle<float>(nodeRadius * 2.0f, nodeRadius * 2.0f)
                              .withCentre(positions[(size_t) i]));

    // Bend handles are drawn hollow as well as smaller: they sit on the line itself, so a
    // filled dot would read as part of the curve rather than as a control.
    g.setColour(colour(config.getTensionHandleKey()));
    for (int i = 4; i < 7; ++i)
        if (isHandleShown(static_cast<Handle>(i + 1), positions[(size_t) i], widths))
            g.drawEllipse(juce::Rectangle<float>(bendRadius * 2.0f, bendRadius * 2.0f)
                              .withCentre(positions[(size_t) i]), config.getOutlineWidth() + 1.0f);
}

void AhdsrGraphComponent::resized()
{
    const auto border = getBorderBounds();
    const int size = config.getFitButtonSize();

    // Top-right, and against the BORDER box rather than the plotting area -- so it sits inside the
    // padding band, held off the frame only by its own margin. That buys back the corner the curve
    // never reaches anyway: by the top right, an AHDSR has already fallen to sustain.
    fitButton->setBounds(border.getRight() - size, border.getY(), size, size);
}

//==============================================================================

void AhdsrGraphComponent::mouseDown(const juce::MouseEvent& e)
{
    grabbed = handleAt(e.position);

    if (grabbed != Handle::None)
        lastGrabbedHandle = (int) grabbed - 1;

    // Cleared rather than set: the anchor needs the stage's own start and end levels to mean
    // anything, and the switch that resolves those lives in dragVertically(). So the first drag
    // frame captures it, and this only says that the last gesture's anchor is stale.
    tensionDragAnchored = false;

    if (grabbed == Handle::None)
        return;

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

juce::Rectangle<int> AhdsrGraphComponent::getNavigationSubItemBounds(const int index) const
{
    const auto plot = getContentBounds().toFloat();
    const auto positions = handlePositions(plot, currentWidths(plot), currentTimes());
    const float side = 2.0f * config.getGrabRadius();

    return juce::Rectangle<float>(side, side).withCentre(positions[(size_t) index]).toNearestInt();
}

bool AhdsrGraphComponent::adjustNavigationSubItem(const int index, const int dx, const int dy, const bool fine)
{
    const auto handle = (Handle) (index + 1);
    const auto plot = getContentBounds().toFloat();
    const float pixels = NavigationStep::pixels(fine);
    bool moved = false;

    // One complete host gesture per write, so automation records every press.
    const auto write = [this, &moved](const int param, const float value)
    {
        parameters[(size_t) param]->beginChangeGesture();
        setRangedParameter(param, value);
        parameters[(size_t) param]->endChangeGesture();
        moved = true;
    };

    if (dx != 0)
    {
        int stage = -1;

        switch (handle)
        {
            case Handle::AttackEnd:  stage = Attack;  break;
            case Handle::HoldEnd:    stage = Hold;    break;
            case Handle::DecayEnd:   stage = Decay;   break;
            case Handle::ReleaseEnd: stage = Release; break;
            default:                 break;
        }

        if (stage >= 0)
            write(stage, parameterValue(stage) + (float) dx * pixels * effectiveMsPerPixel(plot));
    }

    if (dy != 0)
    {
        const auto times = currentTimes();

        if (handle == Handle::DecayEnd)
        {
            const float level = juce::jlimit(0.0f, 1.0f, times.sustainLevel + (float) dy * pixels / plot.getHeight());
            write(Sustain, juce::Decibels::gainToDecibels(level, ParameterConfigs::ampEnvSustainMinDb));
        }

        int param = -1;
        float startLevel = 0.0f;
        float endLevel = 1.0f;

        switch (handle)
        {
            case Handle::AttackTension:
                param = AttackTensionParam;  startLevel = 0.0f;               endLevel = 1.0f;               break;
            case Handle::DecayTension:
                param = DecayTensionParam;   startLevel = 1.0f;               endLevel = times.sustainLevel; break;
            case Handle::ReleaseTension:
                param = ReleaseTensionParam; startLevel = times.sustainLevel; endLevel = 0.0f;               break;
            default:
                break;
        }

        // A flat stage has no bend to move, exactly as dragVertically() refuses it.
        if (param >= 0 && std::abs(endLevel - startLevel) >= flatStageEpsilon)
        {
            const float progression = shapeDragProgression(1.0f - parameterValue(param))
                                    + (float) dy * pixels / (plot.getHeight() * (endLevel - startLevel));

            write(param, EnvelopeCurve::shapeForMidpointHeight(shapeDragResponse(juce::jlimit(0.0f, 1.0f, progression))));
        }
    }

    if (moved)
        repaint();

    return moved;
}

void AhdsrGraphComponent::setRangedParameter(int index, float value)
{
    auto* parameter = parameters[(size_t) index];
    const auto& range = parameter->getNormalisableRange();
    parameter->setValueNotifyingHost(range.convertTo0to1(juce::jlimit(range.start, range.end, value)));
}

float AhdsrGraphComponent::shapeDragResponse(const float progression)
{
    // Measured from the middle outward, so the bend is symmetric by construction rather than by two
    // branches that have to be kept in agreement. Doubling puts the half-range on 0..1, where an
    // exponent above 1 pulls a value toward zero -- which is toward 0.5 once it is halved back.
    const float offset = juce::jlimit(0.0f, 1.0f, progression) - 0.5f;
    const float bent = std::pow(std::abs(offset) * 2.0f, Constants::tensionDragExponent) * 0.5f;

    // copysign rather than a sign multiply: it carries the sign of a zero offset through unchanged,
    // so an exactly-central drag returns exactly 0.5 rather than something a hair off it.
    return 0.5f + std::copysign(bent, offset);
}

float AhdsrGraphComponent::shapeDragProgression(const float response)
{
    // The exact inverse of the above, reciprocal exponent and all. std::pow is on the drag path
    // only -- once per mouse-move rather than per sample -- so its cost is irrelevant here.
    const float offset = juce::jlimit(0.0f, 1.0f, response) - 0.5f;
    const float straightened = std::pow(std::abs(offset) * 2.0f, 1.0f / Constants::tensionDragExponent) * 0.5f;

    return 0.5f + std::copysign(straightened, offset);
}

float AhdsrGraphComponent::tensionDragProgression(const float cursor, const float anchorCursor,
                                                  const float anchorValue)
{
    const float delta = cursor - anchorCursor;
    const bool upward = delta >= 0.0f;

    // Each side scaled on its own, so the parameter's remaining travel on that side is spread across
    // the pointer's remaining room on that side. A shared gain cannot do both at once, because the
    // cursor and the progression are only equal at 0, 0.5 and 1.
    const float room = upward ? 1.0f - anchorCursor : anchorCursor;
    const float travel = upward ? 1.0f - anchorValue : anchorValue;

    // No room means the anchor is already against that edge, so nothing on this side is reachable
    // and the gain stands for nothing. 1 keeps the arithmetic finite rather than expressing a
    // behaviour -- the jlimit below is what actually holds the result.
    const float gain = room > noDragRoomEpsilon ? travel / room : 1.0f;

    return juce::jlimit(0.0f, 1.0f, anchorValue + delta * gain);
}

void AhdsrGraphComponent::dragBoundaryHorizontally(const juce::MouseEvent& e, juce::Rectangle<float> plot,
                                                   const SegmentWidths& widths)
{
    // Which parameter this handle writes, and how many segments sit to its left.
    int index = Attack;
    int segmentsBefore = 0;

    switch (grabbed)
    {
        case Handle::AttackEnd:  index = Attack;  segmentsBefore = 0; break;
        case Handle::HoldEnd:    index = Hold;    segmentsBefore = 1; break;
        case Handle::DecayEnd:   index = Decay;   segmentsBefore = 2; break;
        case Handle::ReleaseEnd: index = Release; segmentsBefore = 4; break;
        default:
            return;
    }

    // Positional: the boundary goes to the time under the pointer. Nothing needs measuring from the
    // drag's start, because the scale is authored rather than derived from the durations -- so
    // widening a stage cannot move the axis out from under the pointer and make the handle chase it.
    const float stageStartX = boundaryX(timeOriginX(plot), widths, segmentsBefore);
    setRangedParameter(index, (e.position.x - stageStartX) * effectiveMsPerPixel(plot));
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
    const float cursor = juce::jlimit(0.0f, 1.0f, (level - startLevel) / span);

    // Read live rather than from e.mods, matching the wheel handler and every other draggable
    // control in the plugin, so Ctrl engages and disengages mid-drag.
    const bool fine = juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();

    // Re-anchored on the Ctrl transition as well as at the start of the gesture. Without the
    // transition case the handle would jump the instant the modifier moved, in both directions --
    // which is worse than either mode's feel, and is what makes this a pair of anchors rather than
    // one captured in mouseDown.
    if (! tensionDragAnchored || fine != tensionDragFine)
    {
        tensionAnchorCursor = cursor;
        tensionAnchorValue = shapeDragProgression(1.0f - parameterValue(index));
        tensionDragAnchored = true;
        tensionDragFine = fine;
    }

    // RELATIVE, where every other handle on this graph is positional, and that is a consequence
    // rather than a preference: reshaping the response means the handle cannot sit under the cursor
    // by definition -- a bent map is only the identity at 0, 0.5 and 1 -- so the positional promise
    // is already gone the moment the middle is made finer. Measuring from an anchor instead buys
    // back what that costs: no snap when a handle is grabbed slightly off-centre, and no jump when
    // Ctrl is pressed or released mid-drag.
    //
    // The coarse drag rescales each side of the anchor separately, so both extremes stay reachable
    // from any grab point. The fine drag deliberately does not: it exists to move the handle LESS
    // than the pointer, so reaching the ends is not something it is for, and rescaling it would
    // contradict the ratio. The two agree exactly at cursor == anchorCursor, which is what keeps the
    // Ctrl transition jump-free even before the re-anchor above runs.
    const float progression =
        fine ? juce::jlimit(0.0f, 1.0f,
                            tensionAnchorValue
                                + (cursor - tensionAnchorCursor) / (float) Constants::ctrlFineDragRatio)
             : tensionDragProgression(cursor, tensionAnchorCursor, tensionAnchorValue);

    setRangedParameter(index, EnvelopeCurve::shapeForMidpointHeight(shapeDragResponse(progression)));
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
        dragBoundaryHorizontally(e, plot, widths);

    // The sustain corner falls through to both: it is the only handle with a vertical axis of its
    // own, and the three bend handles are vertical only.
    if (grabbed == Handle::DecayEnd || grabbed == Handle::AttackTension
        || grabbed == Handle::DecayTension || grabbed == Handle::ReleaseTension)
        dragVertically(e, plot, times);

    repaint();
}

void AhdsrGraphComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const auto plot = getContentBounds().toFloat();
    const float currentScale = effectiveMsPerPixel(plot);

    // Both read live rather than from e.mods, so either engages and disengages mid-gesture -- the
    // plugin-wide rule for Ctrl, applied to Shift here for the same reason.
    const auto modifiers = juce::ModifierKeys::getCurrentModifiersRealtime();
    const bool ctrlDown = modifiers.isCtrlDown();
    const float fineDivisor = ctrlDown ? (float) Constants::ctrlFineDragRatio : 1.0f;

    // deltaY even under Shift, which is verified rather than assumed: JUCE's Windows peer maps
    // WM_MOUSEWHEEL to deltaY and only the separate WM_MOUSEHWHEEL to deltaX, so a shifted wheel on
    // an ordinary mouse still arrives here as a vertical delta. Shift is a mode flag, not an axis.
    if (modifiers.isShiftDown())
    {
        // A fraction of the visible span rather than a fixed millisecond count, so one notch moves
        // the same visible distance however far in the user is zoomed.
        const float step = visibleMs * config.getPanStepFraction() / fineDivisor;

        // Wheel up scrolls toward earlier times, matching the shifted-wheel direction of ordinary
        // horizontal scrolling. Clamped at zero: there is no envelope before time zero to show.
        viewStartMs = juce::jmax(0.0f, viewStartMs - (wheel.deltaY > 0.0f ? step : -step));

        notifyViewChanged();
        repaint();
        return;
    }

    // Finer means a ratio nearer 1, which is why this divides the step's excess above 1 rather than
    // the ratio.
    const float excess = (config.getZoomStepRatio() - 1.0f) / fineDivisor;

    // Wheel up zooms in, which means showing less time across the same width -- a shorter visible
    // span, so the ratio is the reciprocal.
    const float ratio = (wheel.deltaY > 0.0f) ? 1.0f / (1.0f + excess) : (1.0f + excess);

    // Anchoring at time zero while the view already starts there is what keeps the attack stage
    // visible: it is the first thing drawn, so a pointer-anchored zoom near the right of the graph
    // would push it off the left edge, and the stage a user most often wants to see is the one the
    // gesture would hide. Once they have scrolled away from the start there is no start to hold on
    // to, so the pointer becomes the anchor and the time under the cursor stays put.
    //
    // The predicate is "the view begins at zero" rather than "some of the attack is on screen"
    // deliberately. The latter reads closer to the intent but has to *move* viewStartMs back to
    // zero to honour it, so a zoom after a partial scroll would jump the view sideways. This way a
    // zoom never moves the view unexpectedly -- it either holds the origin or holds the pointer.
    const bool anchorAtOrigin = viewStartMs <= 0.0f;

    // Zooming OUT is bounded and zooming in is not: past this the envelope is a sliver in the corner
    // and every further notch changes nothing visible, which is what made the view seem stuck.
    visibleMs = juce::jlimit(tinyPositive,
                             maxVisibleMsFor(fitVisibleMs(currentTimes()),
                                             config.getMinEnvelopeWidthFraction()),
                             visibleMs * ratio);

    if (anchorAtOrigin)
    {
        viewStartMs = 0.0f;

        notifyViewChanged();
        repaint();
        return;
    }

    // Whatever time sits under the pointer has to still be under it afterwards -- that is what
    // zooming about the cursor means. Solving for the new left edge is what keeps it there.
    const float pointerOffsetPx = e.position.x - plot.getX();
    const float timeUnderPointer = viewStartMs + pointerOffsetPx * currentScale;

    viewStartMs = juce::jmax(0.0f, timeUnderPointer - pointerOffsetPx * effectiveMsPerPixel(plot));

    notifyViewChanged();
    repaint();
}
