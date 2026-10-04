/*
  ==============================================================================

    MenuItemComponent.h
    Created: 1 Jul 2026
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
    One row inside an opened dropdown.

    It carries the same three-state colour model as a text button but draws a bottom divider line
    instead of a rounded outline, because rows tile edge-to-edge in a list.

    Rows do not handle their own selection: the owning dropdown reads getIndex() from whichever row
    was clicked. That keeps a row ignorant of the list it belongs to.
*/
class MenuItemComponent  : public BaseInteractiveComponent
{
public:
    /**
        Resolves `key`'s style config and takes this row's own `label` and `index`.

        `index` is the row's position in the item list its dropdown was given, and is what the
        dropdown maps back to a selection -- so it must match that list's ordering. One config
        styles every row built from the same key.

        `checked` draws a checkbox in that state in front of the label; std::nullopt draws none.

        Holds the config by reference for this object's lifetime. Throws if `key` was never
        registered.
    */
    MenuItemComponent(ConfigKeys::MenuItemType key, const juce::String& label, int index,
                      bool keepOpenOnSelect = false, std::optional<bool> checked = std::nullopt);

    /** This row's position in its dropdown's item list, as passed to the constructor. */
    [[nodiscard]] int getIndex() const { return index; }

    /**
        Whether choosing this row should leave the menu open.

        The row does not act on this itself -- it owns no menu to close. It reports the flag, and
        whatever owns the closing decides.
    */
    [[nodiscard]] bool shouldKeepOpenOnSelect() const { return keepOpenOnSelect; }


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

    /** Ticks or clears this row's checkbox; does nothing on a row built without one. */
    void setChecked(bool isChecked);

    /** This row's checkbox state, or std::nullopt when it has none. */
    [[nodiscard]] std::optional<bool> getChecked() const { return checked; }

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Forwards the config's padding key, which is what insets the row's label from its left edge. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    /** Hover while the arrow keys have reached this row and the pointer is not pressing it. */
    [[nodiscard]] std::optional<StateColorConfig::State> currentState() const override;

    const MenuItemConfig& config;
    bool deepest = false;
    bool keyboardHighlighted = false;
    juce::String label;
    int index;
    bool keepOpenOnSelect;
    std::optional<bool> checked;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenuItemComponent)
};
