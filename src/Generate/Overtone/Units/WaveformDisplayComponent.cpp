/*
  ==============================================================================

    WaveformDisplayComponent.cpp
    Created: 28 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "WaveformDisplayComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    // Phosphor (regular) private-use-area codepoint: a downward caret, the same family the preset
    // browser's back/forward arrows come from (see res/Fonts/Icon.otf).
    constexpr juce::juce_wchar iconCaretDown = 0xE136;

    // Leaf ids for the options menu. Stable strings rather than positional indices, because an index
    // means nothing once a second group is added above this one and every row moves.
    const juce::String scaleNormalisedId = "scale.normalised";
    const juce::String scaleAbsoluteId   = "scale.absolute";
}

//==============================================================================

// The base class is constructed before any member of this one, so the panel key has to come from
// its own factory lookup rather than from `config` -- that reference does not exist yet at the
// point PanelComponent's constructor runs. Both lookups resolve the same entry.
WaveformDisplayComponent::WaveformDisplayComponent(const ConfigKeys::WaveformDisplayType key,
                                                   DomainStateRegistry& domainStateReference,
                                                   DomainStateWatcher& watcherReference,
                                                   const AudioTap& tapReference)
    : PanelComponent(ConfigFactory::getInstance().getWaveformDisplayConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getWaveformDisplayConfig(key)),
      domainState(domainStateReference),
      watcher(watcherReference),
      tap(tapReference)
{
    // Added first, so everything below paints over it. The button in particular sits in the padding
    // band, which overlaps the content box this view fills, and JUCE paints children in the order
    // they were added.
    currentView = std::make_unique<WaveformComputedViewComponent>(config.getComputedViewKey(),
                                                                  domainState, watcher);
    addAndMakeVisible(*currentView);

    optionsButton = std::make_unique<ButtonIconComponent>(config.getOptionsButtonKey(),
                                                          juce::String::charToString(iconCaretDown));
    optionsButton->onClick = [this] { toggleOptionsMenu(); };
    addAndMakeVisible(*optionsButton);

    optionsMenu = std::make_unique<MenuListComponent>(
        ConfigFactory::getInstance().getMenuDropdownConfig(config.getMenuKey()));

    optionsMenu->setNodes(buildMenuNodes(), [this](const juce::String& id, bool)
    {
        // Ids rather than row positions, so adding a group above Scale cannot silently reassign
        // what a row does. An unrecognised id is ignored rather than defaulted to a mode: a menu
        // gaining an entry nobody wired up should do nothing, not change the picture.
        if (id == scaleNormalisedId)
            setScaleMode(ScaleMode::Normalised);
        else if (id == scaleAbsoluteId)
            setScaleMode(ScaleMode::Absolute);

        optionsMenu->hide();
    });
}

WaveformDisplayComponent::ScaleMode WaveformDisplayComponent::getScaleMode() const
{
    if (const auto* computed = dynamic_cast<const WaveformComputedViewComponent*>(currentView.get()))
        return computed->getScaleMode();

    return ScaleMode::Normalised;
}

void WaveformDisplayComponent::setScaleMode(const ScaleMode mode)
{
    // Cast rather than a typed member kept alongside `currentView`: a selector added later then has
    // no second pointer to keep in step, and a scale mode arriving while a measured view is up is
    // dropped instead of being applied to a view that has no such mode.
    if (auto* computed = dynamic_cast<WaveformComputedViewComponent*>(currentView.get()))
        computed->setScaleMode(mode);
}

std::vector<MenuNode> WaveformDisplayComponent::buildMenuNodes() const
{
    MenuNode scale;
    scale.label = "Scale";
    scale.children = {
        { "Normalised", scaleNormalisedId },
        { "Absolute",   scaleAbsoluteId   }
    };

    return { scale };
}

void WaveformDisplayComponent::toggleOptionsMenu()
{
    if (optionsMenu->isShowing())
    {
        optionsMenu->hide();
        return;
    }

    // Pushed on every open rather than kept in sync from every writer: this is the one moment the
    // list needs it, so no path can change the mode without the next opening showing the tick
    // against the right row.
    optionsMenu->setSelectedId(getScaleMode() == ScaleMode::Absolute ? scaleAbsoluteId : scaleNormalisedId);

    // Anchored on the BUTTON rather than on this block, so the list opens beneath the thing that was
    // clicked. showFor() handles reparenting onto the top-level component, positioning and
    // outside-click dismissal -- and refuses outright when the anchor has no parent, which is the
    // state during construction and in the headless screenshot harness.
    optionsMenu->showFor(*optionsButton, optionsButton->getLocalBounds());
}

void WaveformDisplayComponent::resized()
{
    // Top-right, and against the BORDER box rather than the content box -- so it sits inside the
    // padding band, held off the frame only by its own margin. The padding is there to keep a
    // full-amplitude peak from being clipped, and the button is not part of the trace, so there is
    // nothing for it to be held clear of.
    const auto border = getBorderBounds();
    const int size = config.getOptionsButtonSize();
    optionsButton->setBounds(border.getRight() - size, border.getY(), size, size);

    // The view gets the content box, which is what makes the padding band keep a full-amplitude peak
    // stroked whole instead of sliced in half by the border. Starting below getContentTop() is a
    // no-op while this panel is headerless -- it is here so giving it a header later cannot quietly
    // put the view behind one.
    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop()));
    currentView->setBounds(content);

    // Chained last, as PanelComponent requires: its child-visibility pass reads the positions this
    // method has just set, and running it first would hide children still sitting at y = 0.
    PanelComponent::resized();
}
