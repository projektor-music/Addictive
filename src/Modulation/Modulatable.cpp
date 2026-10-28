/*
  ==============================================================================

    Modulatable.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "Modulatable.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Util/Constants.h"

//==============================================================================

Modulatable::Modulatable() = default;

Modulatable::~Modulatable()
{
    // Both are required and neither is conditional on the other: the state holds a bare listener
    // pointer and the watcher holds a bare owner pointer, so either left behind calls into freed
    // memory on the next tick.
    if (state != nullptr)
    {
        state->removeListener(this);
        state->getWatcher().unwatchAll(this);
        state->unregisterControl(this);
    }
}

//==============================================================================

void Modulatable::wireModulation(ModulationUiState& stateToUse, const ModTarget targetToEdit)
{
    // Registered once even across a rewire, so a caller rebuilding a face may call this
    // unconditionally without stacking a second listener and a second tick.
    if (state == nullptr)
    {
        state = &stateToUse;
        state->addListener(this);

        // A divisor of 1, because what this follows is a modulated value moving at audio rate: the
        // marker is the one display in the plugin whose whole job is to be current.
        state->getWatcher().watchTick(this, 1, [this] { refreshLiveMarker(); });
    }

    jassert(state == &stateToUse);

    target = targetToEdit;
    state->registerControl(this, target);

    if (auto* component = asModulatableComponent())
        component->repaint();
}

//==============================================================================

bool Modulatable::handleModulationMouseDown(const juce::MouseEvent& e)
{
    gesture = Gesture::None;

    if (state == nullptr || target == ModTarget::None)
        return false;

    // The right button belongs to the parameter popup, which the caller has already offered the
    // event to. Nothing here ever claims it.
    if (e.mods.isPopupMenu())
        return false;

    const auto armed = state->getArmed();

    if (armed != ModulationSourceId::None)
    {
        gesture = Gesture::Assign;
        gestureSource = armed;

        // An armed drag onto a control the armed modulator ALREADY drives adjusts that entry rather
        // than stacking a second one -- the router refuses a duplicate pair, so starting from the
        // existing depth is what stops the drag snapping the entry back to zero first.
        const int existing = state->getRouter().findAssignment(armed, target);
        gestureStartDepth = existing >= 0 ? state->getRouter().getAssignment(existing).depth : 0.0f;

        return true;
    }

    if (! e.mods.isShiftDown())
        return false;

    const auto assignment = state->focusedAssignmentFor(target);

    // Consumed either way. Shift belongs to modulation on a parameter control, so falling through to
    // a value drag when the focused modulator happens to have no entry here would make the modifier
    // mean two different things depending on state the user cannot see.
    if (! assignment.has_value())
    {
        gesture = Gesture::Inert;

        return true;
    }

    gesture = Gesture::Adjust;
    gestureSource = state->getFocused();
    gestureStartDepth = assignment->depth;

    return true;
}

bool Modulatable::handleModulationMouseDrag(const juce::MouseEvent& e)
{
    if (gesture == Gesture::None)
        return false;

    if (gesture != Gesture::Inert)
        applyDrag(e);

    return true;
}

bool Modulatable::nudgeModulationDepth(const int steps, const float pixelsPerStep)
{
    if (state == nullptr || target == ModTarget::None)
        return false;

    auto& router = state->getRouter();
    const auto armed = state->getArmed();

    ModulationSourceId source = ModulationSourceId::None;
    float startDepth = 0.0f;
    bool bipolar = false;

    if (armed != ModulationSourceId::None)
    {
        source = armed;

        if (const int existing = router.findAssignment(armed, target); existing >= 0)
        {
            startDepth = router.getAssignment(existing).depth;
            bipolar = router.getAssignment(existing).bipolar;
        }
    }
    else
    {
        const auto assignment = state->focusedAssignmentFor(target);

        if (! assignment.has_value())
            return true;

        source = state->getFocused();
        startDepth = assignment->depth;
        bipolar = assignment->bipolar;
    }

    const float depth = juce::jlimit(-1.0f, 1.0f,
                                     startDepth + (float) steps * pixelsPerStep / (float) Constants::modulationDragPixels);

    router.assign(source, target, depth, bipolar);

    if (auto* component = asModulatableComponent())
        component->repaint();

    return true;
}

void Modulatable::handleModulationMouseUp()
{
    gesture = Gesture::None;
    gestureSource = ModulationSourceId::None;
}

void Modulatable::applyDrag(const juce::MouseEvent& e)
{
    // Read live rather than from e.mods, so pressing or releasing either modifier part-way through a
    // drag takes effect immediately -- the same rule every value drag in the plugin follows.
    const auto modifiers = juce::ModifierKeys::getCurrentModifiersRealtime();

    // One number for every control, not the family's own value sensitivity: a depth assignment is a
    // gesture in its own right, and matching each control's value feel made the wide-range fields
    // unassignable in one sweep.
    const float pixels = (float) Constants::modulationDragPixels
                       * (modifiers.isCtrlDown() ? (float) Constants::ctrlFineDragRatio : 1.0f);

    // Screen Y grows downward, so this subtraction is what makes dragging up raise the depth.
    // Measured against the mouse-down point rather than accumulated, so returning the pointer to
    // where it started returns the depth there too.
    const float dy = (float) (e.getMouseDownPosition().y - e.getPosition().y);
    const float depth = juce::jlimit(-1.0f, 1.0f, gestureStartDepth + dy / pixels);

    state->getRouter().assign(gestureSource, target, depth, modifiers.isAltDown());

    if (auto* component = asModulatableComponent())
        component->repaint();
}

//==============================================================================

void Modulatable::modulationFocusChanged()
{
    if (auto* component = asModulatableComponent())
        component->repaint();
}

void Modulatable::refreshLiveMarker()
{
    if (state == nullptr)
        return;

    const bool visible = state->focusedAssignmentFor(target).has_value();

    // A control nothing drives costs one lookup per tick and no repaint. The trailing edge still
    // repaints once, so removing an assignment clears the overlay rather than leaving it painted.
    if (! visible && ! markerWasVisible)
        return;

    markerWasVisible = visible;

    if (auto* component = asModulatableComponent())
        component->repaint();
}

void Modulatable::paintModulation(juce::Graphics& g)
{
    if (state == nullptr || target == ModTarget::None)
        return;

    const auto assignment = state->focusedAssignmentFor(target);

    if (! assignment.has_value() || ! assignment->enabled)
        return;

    auto& router = state->getRouter();

    const float baseNorm = router.baseNormalised(target);
    const float liveNorm = router.publishedNormalised(target);

    // Either side of the base for a bipolar assignment, because that is where the value actually
    // goes: a bipolar source reads -0.5 .. +0.5, so the band is centred on the base rather than
    // starting at it.
    const float span = assignment->bipolar ? assignment->depth * 0.5f : assignment->depth;
    const float fromNorm = juce::jlimit(0.0f, 1.0f, assignment->bipolar ? baseNorm - span : baseNorm);
    const float toNorm = juce::jlimit(0.0f, 1.0f, baseNorm + span);

    paintModulationOverlay(g, state->getAccent(state->getFocused()), ColorManager::getInstance().get(ColorManager::White),
                           fromNorm, toNorm, liveNorm);
}
