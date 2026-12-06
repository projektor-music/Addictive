/*
  ==============================================================================

    CopyPasteMenu.h
    Created: 4 Dec 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <vector>

#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/Interactive/MenuNode.h"

//==============================================================================
/**
    The Copy, Paste and Paste with modulation entries every copyable card offers, as a menu of their own
    or as rows merged into a card's existing menu.

    Paste keeps the destination's own modulation; Paste with modulation replaces it with the copied
    object's, mapped onto the destination's controls.

    Message thread only.
*/
class CopyPasteMenu
{
public:
    /** The three entries' ids, which an owner merging them into its own menu passes back to dispatch(). */
    static inline const juce::String copyId { "clipboard.copy" };
    static inline const juce::String pasteId { "clipboard.paste" };
    static inline const juce::String pasteWithModulationId { "clipboard.pasteModulation" };

    /** Copy, Paste and Paste with modulation, the two pastes enabled only when `canPaste`. */
    [[nodiscard]] static std::vector<MenuNode> nodes(bool canPaste);

    /** Runs onCopy or onPaste for one of the three ids, returning false for any other id. */
    bool dispatch(const juce::String& id) const;

    /** Copies the card's state to the plugin clipboard. */
    std::function<void()> onCopy;

    /** Pastes the clipboard onto the card, replacing its modulation when `withModulation`. */
    std::function<void(bool withModulation)> onPaste;

    /** Whether the clipboard holds something this card accepts; unset reads as false. */
    std::function<bool()> canPaste;

    /** Whether Copy, Paste and Paste with modulation lead the menu; a card with nothing to copy clears it to show only its extras. */
    bool showsClipboard = true;

    /** Entries after the three, rebuilt each time the menu opens; unset adds none. */
    std::function<std::vector<MenuNode>()> extraNodes;

    /** Called with a chosen extra leaf's id; a keep-open leaf leaves the menu open. */
    std::function<void(const juce::String& id)> onExtraChosen;

    /** Opens the menu right below `anchor`'s `area`, or closes it when it is already open. */
    void toggleFor(juce::Component& anchor, juce::Rectangle<int> area);

private:
    std::unique_ptr<MenuListComponent> menu;
};
