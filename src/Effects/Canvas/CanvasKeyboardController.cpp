/*
  ==============================================================================

    CanvasKeyboardController.cpp
    Created: 17 Oct 2026 3:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "CanvasKeyboardController.h"

#include "Effects/Canvas/EffectsCanvasComponent.h"

#include <cmath>
#include <limits>

//==============================================================================

namespace
{
    /** Ctrl on Windows and Linux, Cmd on macOS, with nothing else held but Shift. */
    bool isCommand(const juce::KeyPress& key, const int keyCode)
    {
        const auto mods = key.getModifiers();
        return mods.isCommandDown() && ! mods.isAltDown()
               && juce::CharacterFunctions::toUpperCase((juce::juce_wchar) key.getKeyCode()) == (juce::juce_wchar) keyCode;
    }

    /** Ctrl+L or Enter: the key that confirms a choice in every node mode. */
    bool isConfirm(const juce::KeyPress& key)
    {
        return isCommand(key, 'L') || key == juce::KeyPress::returnKey;
    }
}

CanvasKeyboardController::CanvasKeyboardController(EffectsCanvasComponent& canvasToUse, EffectsPatch& patchToUse)
    : canvas(canvasToUse),
      patch(patchToUse)
{
}

std::vector<EffectFaceComponent::NodeHit> CanvasKeyboardController::nodesOf(const int slot) const
{
    const auto& info = EffectConfigs::info(EffectConfigs::typeOfSlot(slot));
    std::vector<EffectFaceComponent::NodeHit> nodes;

    for (int node = 0; node < info.inputNodes; ++node)
        nodes.push_back({ { slot, node }, false });

    for (int node = 0; node < info.outputNodes; ++node)
        nodes.push_back({ { slot, node }, true });

    return nodes;
}

std::vector<EffectFaceComponent::NodeHit> CanvasKeyboardController::validInputsOf(const int slot) const
{
    std::vector<EffectFaceComponent::NodeHit> inputs;

    if (! armedSource.has_value())
        return inputs;

    for (const auto& hit : nodesOf(slot))
        if (! hit.isOutput && patch.canConnect(*armedSource, hit.node) == EffectsPatch::ConnectResult::Connected)
            inputs.push_back(hit);

    return inputs;
}

void CanvasKeyboardController::setState(const State newState)
{
    state = newState;

    if (state == State::EffectSelect)
    {
        highlighted.reset();
        armedSource.reset();
        cycle.clear();
    }
    else if (state == State::Armed)
    {
        highlighted.reset();
        cycle.clear();
    }

    if (onChanged)
        onChanged();
}

void CanvasKeyboardController::cancel()
{
    canvas.closeNodePopup();
    setState(State::EffectSelect);
}

void CanvasKeyboardController::stepCycle(const int step)
{
    if (cycle.empty())
        return;

    const int count = (int) cycle.size();
    cycleIndex = ((cycleIndex + step) % count + count) % count;
    highlighted = cycle[(size_t) cycleIndex];

    if (onChanged)
        onChanged();
}

void CanvasKeyboardController::attach(const EffectsPatch::NodeRef input)
{
    const auto source = *armedSource;
    const auto result = patch.connect(source, input);

    if (result != EffectsPatch::ConnectResult::Connected)
        canvas.showToastOnFace(EffectsCanvasComponent::messageFor(result), input.slot);

    setState(State::EffectSelect);
}

void CanvasKeyboardController::chooseTarget(const int focusedSlot)
{
    if (focusedSlot < 0)
        return;

    const auto inputs = validInputsOf(focusedSlot);

    if (inputs.size() == 1)
    {
        attach(inputs.front().node);
        return;
    }

    if (inputs.size() > 1)
    {
        cycle = inputs;
        cycleIndex = 0;
        highlighted = cycle.front();
        setState(State::TargetNodeSelect);
        return;
    }

    // None valid: say why the first input refused, or that this face has none, and stay armed.
    const auto all = nodesOf(focusedSlot);
    auto reason = EffectsPatch::ConnectResult::InvalidNode;

    for (const auto& hit : all)
    {
        if (! hit.isOutput)
        {
            reason = patch.canConnect(*armedSource, hit.node);
            break;
        }
    }

    canvas.showToastOnFace(EffectsCanvasComponent::messageFor(reason), focusedSlot);
}

void CanvasKeyboardController::removeFocused(const int focusedSlot)
{
    const auto& selection = canvas.getSelection();
    std::vector<int> doomed;

    if (selection.count(focusedSlot) != 0)
        doomed.assign(selection.begin(), selection.end());
    else
        doomed.push_back(focusedSlot);

    const auto from = patch.getPosition(focusedSlot);
    patch.removeAll(doomed);
    canvas.setSelection({});

    // The nearest remaining face takes focus, so the keyboard never drops out of the canvas.
    int nearest = -1;
    float nearestDistance = std::numeric_limits<float>::max();

    for (const int slot : patch.getOccupiedSlots())
    {
        const float distance = patch.getPosition(slot).getDistanceFrom(from);

        if (distance < nearestDistance)
        {
            nearestDistance = distance;
            nearest = slot;
        }
    }

    if (nearest >= 0)
        canvas.focusFace(nearest);
}

bool CanvasKeyboardController::keyPressed(const juce::KeyPress& key, const int focusedSlot)
{
    if (isCommand(key, 'N'))
    {
        cancel();
        canvas.showAddMenuAtCentre();
        return true;
    }

    if (isCommand(key, 'E'))
    {
        if (focusedSlot >= 0)
            canvas.openWindow(focusedSlot, true);

        return focusedSlot >= 0;
    }

    if (key == juce::KeyPress::escapeKey && state != State::EffectSelect)
    {
        cancel();
        return true;
    }

    switch (state)
    {
        case State::EffectSelect:
        {
            if (focusedSlot < 0)
                return false;

            const auto type = EffectConfigs::typeOfSlot(focusedSlot);

            if ((key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey) && EffectConfigs::info(type).userAddable)
            {
                removeFocused(focusedSlot);
                return true;
            }

            if (isCommand(key, 'L'))
            {
                cycle = nodesOf(focusedSlot);

                if (cycle.empty())
                    return true;

                cycleIndex = 0;
                highlighted = cycle.front();
                setState(State::NodeSelect);
                return true;
            }

            return false;
        }

        case State::NodeSelect:
        {
            if (key == juce::KeyPress::upKey || key == juce::KeyPress::downKey)
            {
                stepCycle(key == juce::KeyPress::upKey ? -1 : 1);
                return true;
            }

            if (! highlighted.has_value())
                return false;

            // The arrow pointing away from the face opens the node's popup.
            if ((key == juce::KeyPress::leftKey && ! highlighted->isOutput)
                || (key == juce::KeyPress::rightKey && highlighted->isOutput))
            {
                canvas.openKeyboardNodePopup(highlighted->node, highlighted->isOutput);
                return true;
            }

            if (isConfirm(key))
            {
                if (highlighted->isOutput)
                {
                    armedSource = highlighted->node;
                    setState(State::Armed);
                }
                else
                {
                    canvas.showToastOnFace("Pick an output to start a cable", highlighted->node.slot);
                }

                return true;
            }

            // Every other key, the arrows included, stays with node select rather than leaving the face.
            return key == juce::KeyPress::leftKey || key == juce::KeyPress::rightKey;
        }

        case State::Armed:
            if (isConfirm(key))
            {
                chooseTarget(focusedSlot);
                return true;
            }

            return false;

        case State::TargetNodeSelect:
            if (key == juce::KeyPress::upKey || key == juce::KeyPress::downKey)
            {
                stepCycle(key == juce::KeyPress::upKey ? -1 : 1);
                return true;
            }

            if (isConfirm(key) && highlighted.has_value())
            {
                attach(highlighted->node);
                return true;
            }

            return key == juce::KeyPress::leftKey || key == juce::KeyPress::rightKey;
    }

    return false;
}
