/*
  ==============================================================================

    MenuFolderComponent.h
    Created: 8 Aug 2026 5:48:02pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/FontManager.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/MenuItemConfig.h"
#include "Graphics/Components/BaseInteractiveComponent.h"

//==============================================================================
/**
    A row that opens a submenu rather than being selectable: a menu item plus a trailing caret.

    Styled from `MenuItemConfig`, the same config its sibling rows use, because a folder row and an
    item row are permanently co-located in one list -- they must agree on background, divider, font
    and row height or the list looks broken. Sharing the config makes that agreement structural
    rather than something two key sets have to be kept matching by hand.

    Like `MenuItemComponent`, a row is ignorant of the list it belongs to: it reports clicks through
    the inherited onClick and exposes getIndex(), and the list decides what opening means.
*/
class MenuFolderComponent  : public BaseInteractiveComponent
{
public:
    /**
        Resolves `key`'s style config and takes this row's own `label` and `index`.

        `index` is the row's position in the node list its list was given, and is what the list maps
        back to a folder -- so it must match that list's ordering. One config styles every row built
        from the same key, folders and items alike.

        Holds the config by reference for this object's lifetime. Throws if `key` was never
        registered.
    */
    MenuFolderComponent(ConfigKeys::MenuItemType key, const juce::String& label, int index);

    /** This row's position in its list's node list, as passed to the constructor. */
    [[nodiscard]] int getIndex() const { return index; }


    /**
        Marks this row as belonging to the innermost open submenu, changing which fill it draws.

        A depth cue, not a state: it says where this row's list sits in the open chain, and is set by
        that list rather than by any interaction. Hover and press still resolve normally on top of it.
    */
    void setDeepest(bool isDeepest);

    /** Whether this row is currently drawing with the innermost-submenu fill. */
    [[nodiscard]] bool isDeepest() const { return deepest; }

    /** Marks this row as the one the arrow keys have reached, which paints it in its hover colour. */
    void setKeyboardHighlighted(bool isHighlighted);

    /** Whether the arrow keys have reached this row. */
    [[nodiscard]] bool isKeyboardHighlighted() const { return keyboardHighlighted; }

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Forwards the config's padding key, which is what insets the label and the caret. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    /** Hover while the arrow keys have reached this row and the pointer is not pressing it. */
    [[nodiscard]] std::optional<StateColorConfig::State> currentState() const override;

    const MenuItemConfig& config;
    bool deepest = false;
    bool keyboardHighlighted = false;
    juce::String label;
    int index;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenuFolderComponent)
};
