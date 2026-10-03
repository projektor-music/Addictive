/*
  ==============================================================================

    KeyboardScaleComponent.h
    Created: 3 Oct 2026 1:52:53pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>

#include "Core/MusicalScale/MusicalScale.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    The keyboard strip's scale section: a "Keyboard Highlight" caption over a Key dropdown over a Scale
    dropdown whose multi-rotation scales open their modes.

    Writes the keyboard's own three entries the moment a choice is made, and follows them when anything
    else writes them. Narrower than MusicalScaleComponent because it carries one caption and no snap toggles.
*/
class KeyboardScaleComponent  : public BaseComponent
{
public:
    /** `domainStateReference` and `watcherReference` must outlive this. */
    KeyboardScaleComponent(ConfigKeys::MenuDropdownType menuKey, ConfigKeys::TextLabelStaticType captionKey,
                           DomainStateRegistry& domainStateReference, DomainStateWatcher& watcherReference);

    /** Drops this component's watches. */
    ~KeyboardScaleComponent() override;

    /** Three equal rows, top to bottom: the caption, Key, Scale. */
    void resized() override;

    /** The choice the three entries currently hold, with the mode wrapped into the scale's rotations. */
    [[nodiscard]] MusicalScale::Choice getChoice() const;

    /** Fired after the choice changes, from either a menu or a watch. */
    std::function<void()> onChoiceChanged;

private:
    /** Pushes both menus back to the entries; writes nothing, so it cannot loop. */
    void refreshFromState();

    /** Writes the scale and mode a "<scale>:<mode>" leaf id names; a malformed id writes nothing. */
    void applyScaleSelection(const juce::String& id);

    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    DomainStateRegistry::Handle keyHandle;
    DomainStateRegistry::Handle scaleHandle;
    DomainStateRegistry::Handle modeHandle;

    std::unique_ptr<TextLabelStaticComponent> caption;
    std::unique_ptr<MenuDropdownComponent> keyMenu;
    std::unique_ptr<MenuDropdownComponent> scaleMenu;

    // The key the scale menu's mode names were built for, so the tree is rebuilt only when it moves.
    int labelledKey = -1;
};
