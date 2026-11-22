/*
  ==============================================================================

    NodePopupComponent.cpp
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "NodePopupComponent.h"

#include "Core/Parameters/EffectParameterSpecs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

namespace
{
    constexpr int watchDivisor = 4;
    constexpr juce::juce_wchar iconCross = 0x0058;
    constexpr int toggleWidth = 30, removeWidth = 22, knobWidth = 30;
}

//==============================================================================
// PressWatcher

NodePopupComponent::PressWatcher::PressWatcher(NodePopupComponent& ownerToReport)
    : owner(ownerToReport)
{
}

NodePopupComponent::PressWatcher::~PressWatcher()
{
    if (listeningGlobally)
        juce::Desktop::getInstance().removeGlobalMouseListener(this);
}

void NodePopupComponent::PressWatcher::watchKnob(juce::Component& knob)
{
    knob.addMouseListener(this, true);
}

void NodePopupComponent::PressWatcher::startGlobal()
{
    if (listeningGlobally) return;
    juce::Desktop::getInstance().addGlobalMouseListener(this);
    listeningGlobally = true;
}

void NodePopupComponent::PressWatcher::mouseDown(const juce::MouseEvent& event)
{
    const auto* pressed = event.originalComponent;
    const bool inside = pressed == &owner || (pressed != nullptr && owner.isParentOf(pressed));

    if (inside)
    {
        // Only gain knobs and the desktop feed this listener, so an inside press is a gain press.
        if (! owner.pinned)
            owner.pin();

        return;
    }

    if (owner.pinned && ! ParameterPopupComponent::isInsideAnyPopup(pressed) && owner.onOutsideClick)
        owner.onOutsideClick();
}

//==============================================================================
// NodePopupComponent

NodePopupComponent::NodePopupComponent(const ConfigKeys::NodePopupType key, const EffectsPatch::NodeRef nodeToShow,
                                       const bool showsOutput, EffectUiContext& contextToUse)
    : PanelComponent(ConfigFactory::getInstance().getNodePopupConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getNodePopupConfig(key)),
      node(nodeToShow),
      isOutput(showsOutput),
      context(contextToUse)
{
    setNavigationLevel(true);
    setTitle(EffectConfigs::instanceName(node.slot) + (isOutput ? " Output" : " Input"));
    ManualAnchor::set(*this, ManualAnchors::nodePopup);

    rebuildRows();

    for (const auto& id : { EffectConfigs::cablesID, EffectConfigs::cableMuteID, EffectConfigs::cableSoloID })
        context.watcher.watch(this, context.domainState.resolve(id), watchDivisor, [this] { rebuildRows(); });
}

NodePopupComponent::~NodePopupComponent()
{
    context.watcher.unwatchAll(this);
}

void NodePopupComponent::rebuildRows()
{
    const auto indices = context.patch.getCablesAt(node, isOutput);

    // Only the toggle states move when the same cables are still here, so a row being dragged is never rebuilt under the pointer.
    bool sameCables = indices.size() == rows.size();

    for (size_t index = 0; sameCables && index < indices.size(); ++index)
        sameCables = rows[index].cableIndex == indices[index];

    if (sameCables)
    {
        for (auto& row : rows)
        {
            row.mute->setToggleState(context.patch.isMuted(row.cableIndex), juce::dontSendNotification);
            row.solo->setToggleState(context.patch.isSoloed(row.cableIndex), juce::dontSendNotification);
        }

        return;
    }

    rows.clear();
    auto& apvts = context.parameters.getAudioProcessorValueTreeState();

    for (const int cableIndex : indices)
    {
        const auto cable = context.patch.getCable(cableIndex);
        const auto otherEnd = isOutput ? cable.destination : cable.source;
        const int thisEndCable = isOutput ? cable.sourceCable : cable.destinationCable;

        Row row;
        row.cableIndex = cableIndex;

        row.label = std::make_unique<TextLabelStaticComponent>(config.getLabelKey(), EffectConfigs::instanceName(otherEnd.slot));
        addAndMakeVisible(row.label.get());

        if (auto* parameter = apvts.getParameter(EffectParameterSpecs::cableGainId(node.slot, isOutput, node.node, thisEndCable)))
        {
            row.gain = std::make_unique<KnobComponent>(config.getKnobKey(), *parameter, &context.tempo);

            if (context.modulation != nullptr)
                row.gain->wireModulation(*context.modulation,
                                         ModulationTargets::effectCableGainTarget(node.slot, isOutput, node.node, thisEndCable));

            ManualAnchor::set(*row.gain, ManualAnchors::nodePopupGain);
            addAndMakeVisible(row.gain.get());
            pressWatcher.watchKnob(*row.gain);
        }

        row.mute = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "M");
        row.mute->onToggle = [this, cableIndex](const bool on) { context.patch.setMuted(cableIndex, on); };
        row.mute->setToggleState(context.patch.isMuted(cableIndex), juce::dontSendNotification);
        ManualAnchor::set(*row.mute, ManualAnchors::nodePopupMute);

        row.solo = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "S");
        row.solo->onToggle = [this, cableIndex](const bool on) { context.patch.setSoloed(cableIndex, on); };
        row.solo->setToggleState(context.patch.isSoloed(cableIndex), juce::dontSendNotification);
        ManualAnchor::set(*row.solo, ManualAnchors::nodePopupSolo);

        if (context.modulation != nullptr)
        {
            row.mute->wireModulation(*context.modulation, ModulationTargets::effectCableMuteTarget(cable.source.slot, cable.sourceCable));
            row.solo->wireModulation(*context.modulation, ModulationTargets::effectCableSoloTarget(cable.source.slot, cable.sourceCable));
        }

        addAndMakeVisible(row.mute.get());
        addAndMakeVisible(row.solo.get());

        row.remove = std::make_unique<ButtonIconComponent>(config.getDeleteKey(), juce::String::charToString(iconCross));
        row.remove->onClick = [this, cableIndex] { context.patch.disconnect(cableIndex); };
        row.remove->setTitle("Delete Cable");
        ManualAnchor::set(*row.remove, ManualAnchors::nodePopupDelete);
        addAndMakeVisible(row.remove.get());

        rows.push_back(std::move(row));
    }

    setSize(getPreferredWidth(), getPreferredHeight());
    resized();

    // Through a copy, since the owner's handler may destroy this popup.
    if (rows.empty() && onEmptied)
    {
        const auto emptied = onEmptied;
        emptied();
    }
}

void NodePopupComponent::pin()
{
    pinned = true;

    // A turn later, so the press that pinned the popup is not taken for an outside one.
    juce::MessageManager::callAsync([safe = juce::Component::SafePointer<NodePopupComponent>(this)]
    {
        if (safe != nullptr)
            safe->pressWatcher.startGlobal();
    });
}

bool NodePopupComponent::keyPressed(const juce::KeyPress& key)
{
    if (! onBackToFace)
        return false;

    if (key == juce::KeyPress::escapeKey)
    {
        onBackToFace();
        return true;
    }

    // An output's popup sits right of its face, so Left leads back; an input's sits left, so Right does.
    const auto back = isOutput ? juce::KeyPress::leftKey : juce::KeyPress::rightKey;

    if (key != back)
        return false;

    auto* focused = juce::Component::getCurrentlyFocusedComponent();
    bool atFaceSide = focused == this;

    for (const auto& row : rows)
        atFaceSide = atFaceSide || (isOutput ? focused == row.gain.get() : focused == row.remove.get());

    if (! atFaceSide)
        return false;

    onBackToFace();
    return true;
}

int NodePopupComponent::getPreferredWidth() const
{
    return config.getWidth();
}

int NodePopupComponent::getPreferredHeight() const
{
    return getContentTop() + (int) rows.size() * config.getRowHeight() + getContentTop();
}

void NodePopupComponent::resized()
{
    PanelComponent::resized();

    auto area = getLocalBounds();
    area.setTop(getContentTop());

    for (auto& row : rows)
    {
        auto line = area.removeFromTop(config.getRowHeight());
        row.remove->setBounds(line.removeFromRight(removeWidth).reduced(2));
        row.solo->setBounds(line.removeFromRight(toggleWidth).reduced(2));
        row.mute->setBounds(line.removeFromRight(toggleWidth).reduced(2));

        if (row.gain != nullptr)
            row.gain->setBounds(line.removeFromRight(knobWidth).withSizeKeepingCentre(knobWidth - 2, knobWidth - 2));

        row.label->setBounds(line);
    }
}
