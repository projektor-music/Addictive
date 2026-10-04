/*
  ==============================================================================

    KnobComponent.cpp
    Created: 23 Aug 2026 12:52:19pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "KnobComponent.h"

#include "Graphics/Navigation/NavigationStep.h"
#include "Graphics/Navigation/NavigationAccessibility.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Core/Util/Constants.h"

//==============================================================================

namespace
{
    // Translucent rather than solid, so the excursion band reads as a range the value can move
    // through rather than as a second value arc competing with the real one.
    constexpr float modulationArcOpacity = 0.45f;
}

//==============================================================================

KnobComponent::KnobComponent(ConfigKeys::KnobType key, juce::RangedAudioParameter& parameter,
                             const TempoSource* tempo)
    : config(ConfigFactory::getInstance().getKnobConfig(key)), parameter(parameter), editable(parameter),
      tempo(tempo)
{
    // Cosmetic only: the inherited juce::Slider is never asked for a value, so this suppresses the
    // parts of it that would otherwise draw themselves on top of paint().
    setSliderStyle(juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);

    // Stops juce::Slider jumping its own value on mouse-down and frees the modifier key from its
    // velocity-swap. Neither affects what is painted, since the inherited value is inert -- but a
    // jump would still fire the Slider's own callbacks, which is noise nothing needs.
    setSliderSnapsToMousePosition(false);
    setVelocityBasedMode(false);

    // paint() reads the parameter fresh every time, so following an external change is purely a
    // matter of being told to repaint. Listening on the parameter itself rather than on the APVTS
    // is what keeps this class free of any ParameterRegistry dependency -- it stays a Graphics/
    // widget that happens to be bound to a parameter, not a plugin-specific component.
    parameter.addListener(this);
}

KnobComponent::~KnobComponent()
{
    // Before `editable` goes, since the popup holds a reference to it -- see the destructor's doc.
    dismissParameterPopup();

    parameter.removeListener(this);
}

void KnobComponent::parameterValueChanged(int, float)
{
    // Called on whichever thread changed the parameter -- the audio thread for host automation --
    // so the repaint has to be handed to the message thread. The SafePointer matters because the
    // queued lambda can outlive this component: removeListener() in the destructor stops any
    // further calls, but cannot recall one already in the queue.
    juce::Component::SafePointer<KnobComponent> safeThis(this);
    juce::MessageManager::callAsync([safeThis]
    {
        if (safeThis != nullptr)
            safeThis->repaint();
    });
}

void KnobComponent::parameterGestureChanged(int, bool)
{
}

KnobComponent::TrackGeometry KnobComponent::trackGeometry() const
{
    const auto content = getContentBounds().toFloat();

    // Squared off the shorter side and centred, so a knob handed a non-square slot stays round
    // rather than becoming an ellipse.
    const float diameter = juce::jmin(content.getWidth(), content.getHeight());

    TrackGeometry geometry;

    geometry.centre = content.getCentre();
    geometry.thickness = config.getArcThickness();

    // Three radii, each derived from the one outside it so nothing overlaps: the arc's centre-line
    // sits half a stroke inside the outer edge, and the dial stops a stroke short of the arc.
    geometry.radius = diameter * 0.5f - geometry.thickness * 0.5f;
    geometry.dialRadius = geometry.radius - geometry.thickness;

    return geometry;
}

void KnobComponent::paintModulationOverlay(juce::Graphics& g, const juce::Colour accent,
                                            const float fromNorm, const float toNorm,
                                            const float liveNorm)
{
    const auto geometry = trackGeometry();

    const float fromAngle = angleForProportion(fromNorm);
    const float toAngle = angleForProportion(toNorm);

    // Skipped rather than stroked when the two coincide, for the reason the value arc is: a
    // zero-length path with a rounded cap still paints a dot, which would show an excursion at a
    // depth that has none.
    if (! juce::approximatelyEqual(fromAngle, toAngle))
    {
        juce::Path excursion;
        excursion.addCentredArc(geometry.centre.x, geometry.centre.y, geometry.radius, geometry.radius,
                                0.0f, juce::jmin(fromAngle, toAngle), juce::jmax(fromAngle, toAngle),
                                true);
        g.setColour(accent.withAlpha(modulationArcOpacity));
        g.strokePath(excursion, juce::PathStrokeType(geometry.thickness, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
    }

    // The live marker at full opacity over the translucent band, so where the modulation IS reads
    // ahead of how far it can go.
    const float liveAngle = angleForProportion(liveNorm);
    const juce::Point<float> direction(std::sin(liveAngle), -std::cos(liveAngle));
    const auto marker = geometry.centre + direction * geometry.radius;

    g.setColour(accent);
    g.fillEllipse(juce::Rectangle<float>(geometry.thickness, geometry.thickness).withCentre(marker));
}

float KnobComponent::angleForProportion(float proportion) const
{
    return config.getStartAngleRadians()
         + proportion * (config.getEndAngleRadians() - config.getStartAngleRadians());
}

void KnobComponent::mouseDown(const juce::MouseEvent& e)
{
    // First and returning early, so a right-click raises the popup and stops there rather than also
    // being tracked as the start of a drag.
    if (handleParameterPopupClick(e))
        return;

    // After the popup and before the base's press tracking. A press that begins a modulation gesture
    // still chains below, so the knob keeps its Select colour for the drag -- what it must not do is
    // reach mouseDrag()'s value arithmetic, which the drag handler is what prevents.
    handleModulationMouseDown(e);

    // Chain first: this reaches the base's press tracking, and through it juce::Slider. An override
    // that forgets to chain loses the Select colour for the whole drag.
    BaseInteractiveSliderComponent::mouseDown(e);
}

void KnobComponent::mouseUp(const juce::MouseEvent& e)
{
    BaseInteractiveSliderComponent::mouseUp(e);

    handleModulationMouseUp();

    // Guarded rather than unconditional: mouseUp fires after a plain click too, and ending a
    // gesture mouseDrag() never began is what JUCE asserts on in debug builds.
    if (!dragging)
        return;

    parameter.endChangeGesture();
    dragging = false;

    if (dragSource)
    {
        dragSource->enableUnboundedMouseMovement(false);
        dragSource.reset();
    }
}

void KnobComponent::mouseDrag(const juce::MouseEvent& e)
{
    // Deliberately does not chain to juce::Slider::mouseDrag. That call is the only thing that
    // would move the inherited value, and leaving it out is what keeps the parameter the single
    // source of truth rather than one of two copies.

    // A right-button drag belongs to the popup gesture, not to this one. mouseDown() returned
    // early for it, so nothing here would be balanced by a mouseUp either.
    if (e.mods.isPopupMenu())
        return;

    // Before anything that touches the parameter: an armed or Shift drag moves a DEPTH, and letting
    // the value move as well would edit two things from one gesture.
    if (handleModulationMouseDrag(e))
        return;

    // Lazily start the gesture on the first drag event rather than on mouse-down, so a plain click
    // never opens one. Unbinding the mouse here is what lets a long drag keep going past the knob's
    // edge or the edge of the screen.
    if (!dragging)
    {
        dragging = true;
        dragStartValue = parameter.getValue();
        parameter.beginChangeGesture();
        dragSource = e.source;
        dragSource->enableUnboundedMouseMovement(true);
    }

    // Read live rather than from e.mods, so pressing or releasing Ctrl part-way through a drag takes
    // effect immediately. Sensitivity is pixels per full range, so multiplying it slows the drag
    // down rather than speeding it up.
    const bool ctrlDown = juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();
    const float sensitivity = ctrlDown ? (float) (config.getDragSensitivity() * Constants::ctrlFineDragRatio)
                                       : (float) config.getDragSensitivity();

    // Screen Y grows downward, so this subtraction is what makes dragging up increase the value.
    // Measured against the mouse-down point rather than the previous event, so the value depends
    // only on where the pointer is now -- no accumulated drift, and no need to store a last
    // position.
    const float dy = (float) (e.getMouseDownPosition().y - e.getPosition().y);
    const float newValue = juce::jlimit(0.0f, 1.0f, dragStartValue + dy / sensitivity);
    parameter.setValueNotifyingHost(newValue);
    repaint();
}

bool KnobComponent::adjust(const int dx, const int dy, const bool fine)
{
    const int steps = dx + dy;

    if (steps == 0)
        return false;

    const auto range = editable.getNormalisableRange();
    const float current = editable.getValue();

    const float value = NavigationStep::isDiscrete(range)
                            ? NavigationStep::discreteStep(range, current, steps)
                            : juce::jlimit(0.0f, 1.0f, current + (float) steps * NavigationStep::pixels(fine)
                                                                 / (float) config.getDragSensitivity());

    const bool moved = NavigationStep::write(editable, value);
    repaint();
    return moved;
}

bool KnobComponent::adjustModulation(const int steps, const bool fine)
{
    return nudgeModulationDepth(steps, NavigationStep::pixels(fine));
}

void KnobComponent::mouseDoubleClick(const juce::MouseEvent&)
{
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(parameter.getDefaultValue());
    parameter.endChangeGesture();
    repaint();
}

void KnobComponent::paint (juce::Graphics& g)
{
    // getContentBounds() rather than getLocalBounds(): painting the full local bounds would flood
    // the margin band, which is the one thing that silently defeats the box model.
    const auto content = getContentBounds().toFloat();

    const auto geometry = trackGeometry();
    const auto centre = geometry.centre;

    const float arcThickness = geometry.thickness;
    const float outlineWidth = config.getOutlineWidth();

    const float arcRadius = geometry.radius;
    const float dialRadius = geometry.dialRadius;

    const auto dial = juce::Rectangle<float>(dialRadius * 2.0f, dialRadius * 2.0f).withCentre(centre);
    g.setColour(resolveColor(config.getBackgroundKey()));
    g.fillEllipse(dial);

    // drawEllipse strokes centred on the path, so the ellipse is inset by half the stroke to keep
    // all of it inside the dial rather than half of it bleeding into the arc's ring.
    g.setColour(resolveColor(config.getOutlineKey()));
    g.drawEllipse(dial.reduced(outlineWidth * 0.5f), outlineWidth);

    const float startAngle = config.getStartAngleRadians();
    const float endAngle = config.getEndAngleRadians();
    const float proportion = juce::jlimit(0.0f, 1.0f, parameter.getValue());
    const float valueAngle = angleForProportion(proportion);

    // The unfilled track, drawn full-sweep underneath so the filled part reads as a portion of a
    // whole rather than as a bar of arbitrary length.
    juce::Path track;
    track.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour(resolveColor(config.getOutlineKey()));
    g.strokePath(track, juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    // A bipolar knob fills outward from the track's midpoint, so its neutral position is visibly
    // the centre. A unipolar one fills from the start. Both end at the value.
    const float fillFrom = config.isBipolar() ? angleForProportion(0.5f) : startAngle;

    // Skipped rather than stroked when the two angles coincide: a zero-length path with a rounded
    // cap still paints a dot, which would show a filled arc at a value that has none.
    if (! juce::approximatelyEqual(fillFrom, valueAngle))
    {
        juce::Path value;
        value.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                            juce::jmin(fillFrom, valueAngle), juce::jmax(fillFrom, valueAngle), true);
        g.setColour(resolveColor(config.getValueDisplayKey()));
        g.strokePath(value, juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    }

    // The pointer. Angles run clockwise from twelve o'clock, which is why this is (sin, -cos)
    // rather than the (cos, sin) of the standard mathematical convention.
    const juce::Point<float> direction(std::sin(valueAngle), -std::cos(valueAngle));
    g.setColour(resolveColor(config.getValueDisplayKey()));
    g.drawLine(juce::Line<float>(centre + direction * (dialRadius * 0.35f),
                                 centre + direction * (dialRadius - outlineWidth)),
               arcThickness);

    // Last, so the excursion band and its marker sit over the value arc rather than under it.
    paintModulation(g);
}

std::unique_ptr<juce::AccessibilityHandler> KnobComponent::createAccessibilityHandler()
{
    return std::make_unique<ParameterAccessibilityHandler>(*this, editable);
}
