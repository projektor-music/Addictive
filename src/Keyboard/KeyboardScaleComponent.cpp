/*
  ==============================================================================

    KeyboardScaleComponent.cpp
    Created: 3 Oct 2026 1:52:53pm
    Author:  Projektor

  ==============================================================================
*/

#include "KeyboardScaleComponent.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Graphics/Units/MusicalScaleComponent.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    // The oscillator scale unit's poll rate, so the two scale controls follow outside writes alike.
    constexpr int watchDivisor = 4;
}

//==============================================================================

KeyboardScaleComponent::KeyboardScaleComponent(ConfigKeys::MenuDropdownType menuKey,
                                               ConfigKeys::TextLabelStaticType captionKey,
                                               DomainStateRegistry& domainStateReference,
                                               DomainStateWatcher& watcherReference)
    : domainState(domainStateReference), watcher(watcherReference)
{
    ManualAnchor::set(*this, ManualAnchors::keyboardScale);

    keyHandle = domainState.resolve(DomainStateConfigs::keyboardScaleKeyID);
    scaleHandle = domainState.resolve(DomainStateConfigs::keyboardScaleTypeID);
    modeHandle = domainState.resolve(DomainStateConfigs::keyboardScaleModeID);

    jassert(keyHandle.isValid() && scaleHandle.isValid() && modeHandle.isValid());

    caption = std::make_unique<TextLabelStaticComponent>(captionKey, "Keyboard Highlight");
    keyMenu = std::make_unique<MenuDropdownComponent>(menuKey, MusicalScaleComponent::buildKeyNodes(), "0");
    ManualAnchor::set(*keyMenu, DomainStateConfigs::keyboardScaleKeyID);
    scaleMenu = std::make_unique<MenuDropdownComponent>(
        menuKey, MusicalScaleComponent::buildScaleNodes(juce::roundToInt(domainState.get(keyHandle, 0))),
        MusicalScaleComponent::scaleLeafId(MusicalScale::Off, 0));
    ManualAnchor::set(*scaleMenu, DomainStateConfigs::keyboardScaleTypeID);
    keyMenu->setTitle("Highlight Key");
    scaleMenu->setTitle("Highlight Scale");

    addAndMakeVisible(caption.get());
    addAndMakeVisible(keyMenu.get());
    addAndMakeVisible(scaleMenu.get());

    keyMenu->onSelect = [this](const juce::String& id)
    {
        domainState.set(keyHandle, 0, (float) id.getIntValue());

        if (onChoiceChanged)
            onChoiceChanged();
    };

    scaleMenu->onSelect = [this](const juce::String& id)
    {
        applyScaleSelection(id);

        if (onChoiceChanged)
            onChoiceChanged();
    };

    refreshFromState();

    watcher.watch(this, keyHandle, watchDivisor, [this] { refreshFromState(); });
    watcher.watch(this, scaleHandle, watchDivisor, [this] { refreshFromState(); });
    watcher.watch(this, modeHandle, watchDivisor, [this] { refreshFromState(); });
}

KeyboardScaleComponent::~KeyboardScaleComponent()
{
    watcher.unwatchAll(this);
}

void KeyboardScaleComponent::resized()
{
    auto bounds = getContentBounds();

    const int rowHeight = bounds.getHeight() / 3;

    caption->setBounds(bounds.removeFromTop(rowHeight));
    keyMenu->setBounds(bounds.removeFromTop(rowHeight));
    scaleMenu->setBounds(bounds);
}

MusicalScale::Choice KeyboardScaleComponent::getChoice() const
{
    MusicalScale::Choice choice;
    choice.key = juce::roundToInt(domainState.get(keyHandle, 0));
    choice.scale = (MusicalScale::Scale) juce::roundToInt(domainState.get(scaleHandle, 0));

    const int rotations = MusicalScale::modeCount(choice.scale);
    choice.mode = ((juce::roundToInt(domainState.get(modeHandle, 0)) % rotations) + rotations) % rotations;

    return choice;
}

void KeyboardScaleComponent::refreshFromState()
{
    const auto choice = getChoice();

    if (choice.key != labelledKey)
    {
        labelledKey = choice.key;
        scaleMenu->setNodes(MusicalScaleComponent::buildScaleNodes(choice.key));
    }

    keyMenu->setSelectedId(juce::String(choice.key));
    scaleMenu->setSelectedId(MusicalScaleComponent::scaleLeafId(choice.scale, choice.mode));

    if (onChoiceChanged)
        onChoiceChanged();
}

void KeyboardScaleComponent::applyScaleSelection(const juce::String& id)
{
    const int separator = id.indexOfChar(':');

    if (separator <= 0)
        return;

    domainState.set(scaleHandle, 0, (float) id.substring(0, separator).getIntValue());
    domainState.set(modeHandle, 0, (float) id.substring(separator + 1).getIntValue());
}
