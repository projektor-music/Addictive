/*
  ==============================================================================

    InsertSlotConfig.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================
/**
    Layout data for an InsertSlotComponent: the panel it is drawn as, the widget keys its face is
    built from, the picker its empty state opens, and the sizes both states are drawn with.

    Lives beside its component in Generate/Overtone/Units/ for the same reason HarmonicGlobalsConfig
    does: an insert slot belongs to the Overtone chain and no other oscillator type can hold one.

    Holds the panel key as a CHILD KEY, so the component takes one key rather than two.

    **No fixed-size fields, and that is a contract rather than an omission** -- exactly as the locked
    slot's config states. Every slot in the chain is sized by the strip, which divides what is left of
    the bar after its gutters, so a slot declaring its own width would put two owners on one number.

    The row heights and the gap are authored in pixels, like the locked slot's, because type does not
    scale with a ratio. Together they imply the slot's minimum comfortable height:
    header + padding * 2 + previewMinHeight + depthHeight.

    dummySquareSize and dummyPlusSize are the empty state's two authored dimensions. Both are drawn
    rather than built, which is the same call the strip made for its painted placeholders -- an empty
    slot with no children has nothing to destroy when an effect is placed in it.
*/
class InsertSlotConfig
{
public:
    /**
        @param panelKey      Key for the PanelConfig this slot is drawn as, passed up to
                             PanelComponent. Its header key is what draws the effect's name, its
                             remove button.
        @param pickerKey     Key for the menu an EMPTY slot opens to choose an effect. A
                             MenuDropdownType because that is the config MenuListComponent reads;
                             only its list half is used, since the slot itself is the trigger.
        @param toggleKey     Key SHARED by all three target toggles. One key, because the three
                             differ only in which target each is bound to, which is content.
        @param depthKey      Key SHARED by all three depth fields, for the same reason.
        @param disabledKey   Colour for a target this effect cannot reach. That column is PAINTED
                             rather than built, so this is a colour the slot draws with rather than a
                             widget style -- there is no disabled state anywhere in the widget
                             library, and adding one for three labels would be a cross-cutting change.
        @param dummyKey      Colour of the empty state's "+" glyph.
        @param toggleWidth   Pixel side of each square target toggle at the left of its depth column.
        @param depthHeight   Pixel height of the depth row across the bottom of the face.
        @param previewMinHeight Shortest the preview band may be before the depth row gives way.
        @param columnGap     Pixel gap between neighbouring columns of the depth row, taken from the
                             inside of their shared edges, exactly as the locked slot's is.
        @param previewGap    Pixel gap between the preview and the depth row, matching the padding above it.
        @param dummyPlusSize Pixel length of each arm of the empty state's "+".
        @param dummySquareSize Side of the square an empty slot draws, in pixels.
        @param popOutButtonKey Key for the pop-out button in the header strip.
        @param menuButtonKey Key for the slot-menu button in the header strip.
        @param paddingKey    Key for the slot's padding -- the band inside its own border that the
                             columns are laid out within -- or std::nullopt for none.
    */
    InsertSlotConfig(ConfigKeys::PanelType panelKey,
                     ConfigKeys::MenuDropdownType pickerKey,
                     ConfigKeys::ButtonTextType toggleKey,
                     ConfigKeys::TextLabelDraggableType depthKey,
                     ConfigKeys::StateColorType disabledKey,
                     ConfigKeys::StateColorType dummyKey,
                     int toggleWidth, int depthHeight, int previewMinHeight, int columnGap, int previewGap,
                     int dummyPlusSize, int dummySquareSize,
                     ConfigKeys::ButtonIconType popOutButtonKey, ConfigKeys::ButtonIconType menuButtonKey,
                     std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : panelKey(panelKey), pickerKey(pickerKey), toggleKey(toggleKey), depthKey(depthKey),
          disabledKey(disabledKey), dummyKey(dummyKey),
          toggleWidth(toggleWidth), depthHeight(depthHeight),
          previewMinHeight(previewMinHeight), columnGap(columnGap), previewGap(previewGap),
          dummyPlusSize(dummyPlusSize), dummySquareSize(dummySquareSize),
          popOutButtonKey(popOutButtonKey), menuButtonKey(menuButtonKey), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType                getPanelKey()    const { return panelKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType         getPickerKey()   const { return pickerKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType           getToggleKey()   const { return toggleKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType   getDepthKey()    const { return depthKey; }
    [[nodiscard]] ConfigKeys::StateColorType           getDisabledKey() const { return disabledKey; }
    [[nodiscard]] ConfigKeys::StateColorType           getDummyKey()    const { return dummyKey; }
    [[nodiscard]] int getDepthHeight()   const { return depthHeight; }
    [[nodiscard]] int getColumnGap()     const { return columnGap; }
    [[nodiscard]] int getPreviewGap()    const { return previewGap; }
    [[nodiscard]] int getDummyPlusSize() const { return dummyPlusSize; }

    /** The side of each square target toggle, which carries a single letter. */
    [[nodiscard]] int getToggleWidth() const { return toggleWidth; }

    /**
        The shortest the preview band is allowed to be before the depth row gives way.

        A floor rather than a height: the band takes whatever is left between the header and the
        depth row, and this is the point below which showing a squashed picture is worse than
        showing none. At the generator's minimum height the band is 30px, so this sits below that
        and does not bind at any size the layout permits.

        A feel constant, not a derived one. Retune it by eye; nothing computes from it.
    */
    [[nodiscard]] int getPreviewMinHeight() const { return previewMinHeight; }

    /**
        The side of the square an empty slot draws, in pixels.

        FIXED, which is the whole point: the slot's own rectangle is whatever the strip's division
        hands it and therefore changes aspect ratio with the window, so a dummy drawn to fill it
        changes shape. Drawing a fixed square inside that rectangle turns the rectangle into an
        invisible positioning box.

        A feel constant, not a derived one. 24 comes from wanting the square inside the middle cell
        of a 3x3 division of the slot at the SMALLEST slot the layout permits -- 76px tall, so a
        middle cell about 25px tall. Retune it by eye; nothing computes from it.
    */
    [[nodiscard]] int getDummySquareSize() const { return dummySquareSize; }
    [[nodiscard]] ConfigKeys::ButtonIconType getPopOutButtonKey() const { return popOutButtonKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType getMenuButtonKey()   const { return menuButtonKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked.
    */
    bool operator==(const InsertSlotConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<InsertSlotConfig>& describeFields()
    {
        static const FieldTable<InsertSlotConfig> table {
            Fields::member("panelKey", &InsertSlotConfig::panelKey),
            Fields::member("pickerKey", &InsertSlotConfig::pickerKey),
            Fields::member("toggleKey", &InsertSlotConfig::toggleKey),
            Fields::member("depthKey", &InsertSlotConfig::depthKey),
            Fields::member("disabledKey", &InsertSlotConfig::disabledKey),
            Fields::member("dummyKey", &InsertSlotConfig::dummyKey),
            Fields::member("toggleWidth", &InsertSlotConfig::toggleWidth, FieldBounds::nonNegative()),
            Fields::member("depthHeight", &InsertSlotConfig::depthHeight, FieldBounds::nonNegative()),
            Fields::member("previewMinHeight", &InsertSlotConfig::previewMinHeight, FieldBounds::nonNegative()),
            Fields::member("columnGap", &InsertSlotConfig::columnGap, FieldBounds::nonNegative()),
            Fields::member("previewGap", &InsertSlotConfig::previewGap, FieldBounds::nonNegative()),
            Fields::member("dummyPlusSize", &InsertSlotConfig::dummyPlusSize, FieldBounds::nonNegative()),
            Fields::member("dummySquareSize", &InsertSlotConfig::dummySquareSize, FieldBounds::nonNegative()),
            Fields::member("popOutButtonKey", &InsertSlotConfig::popOutButtonKey),
            Fields::member("menuButtonKey", &InsertSlotConfig::menuButtonKey),
            Fields::member("paddingKey", &InsertSlotConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::PanelType              panelKey;
    ConfigKeys::MenuDropdownType       pickerKey;
    ConfigKeys::ButtonTextType         toggleKey;
    ConfigKeys::TextLabelDraggableType depthKey;
    ConfigKeys::StateColorType         disabledKey;
    ConfigKeys::StateColorType         dummyKey;
    int toggleWidth;
    int depthHeight;
    int previewMinHeight;
    int columnGap;
    int previewGap;
    int dummyPlusSize;
    int dummySquareSize;
    ConfigKeys::ButtonIconType popOutButtonKey;
    ConfigKeys::ButtonIconType menuButtonKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
