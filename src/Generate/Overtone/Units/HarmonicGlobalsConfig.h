/*
  ==============================================================================

    HarmonicGlobalsConfig.h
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
    Layout data for a HarmonicGlobalsComponent: the panel it is drawn as, the three widget keys its
    three columns are built from, and the pixel heights and gap those columns are arranged with.

    Lives beside its component in Generate/Overtone/Units/ rather than in Graphics/Configs/Units/,
    which is the rule for a config whose component is specific to one generator: the locked slot
    belongs to the Overtone chain and no other oscillator type can hold one. OutputSectionConfig
    moved the other way in 2026-09-03 for the mirror-image reason -- its module stopped being
    generator-specific -- so the two sit in different folders on purpose.

    Holds the panel key as a CHILD KEY, the way OutputSectionConfig and OvertoneConfig do, so the
    component takes one key rather than two: HarmonicGlobalsComponent derives PanelComponent and
    passes getPanelKey() straight up to its base.

    **The WIDTH is fixed and the height is not, which reverses half of an earlier contract.** Until
    2026-09-06 no slot in the chain declared a size at all: the strip divided the bar evenly, so a
    slot declaring its own width would have put two owners on one number. The locked slot is now the
    exception, because its width has a job the strip cannot do -- lining up with the tuning column
    directly above it. It lives on the PanelConfig this key resolves rather than here, so the strip
    can read it back through the getFixedWidth() every panel already forwards. The height is still
    the strip's: the bar is one row and every slot fills it.

    Two column heights and one gap, all in pixels. Type does not scale with a ratio -- a label and a
    readout need the height their font needs -- and together they imply the slot's MINIMUM
    COMFORTABLE HEIGHT: labelHeight + valueHeight. Below that the columns have no slack left and the
    group stops being centred; above it, the extra goes evenly above and below.

    **There is no reserved band and no padding key, as of 2026-09-06**, and the two went for the same
    reason. The band existed only so the generator's exit arrow had a corridor at every window
    height; the arrow now lives entirely in the tuning column's slack above the divider, so a
    reservation whose recorded reason is no longer true would be worse than none -- the next reader
    trusts it. Removing it also re-centres the three columns, which is the point: with the band and
    no padding they sat 9px below centre in a 76px slot.

    columnGap is separation taken from the INSIDE of the columns' shared edges, so the three still
    tile the content exactly and the slot's outer edges stay flush with its own border. It sits on
    top of the two widget margins already meeting between neighbours, exactly as the output module's
    toggleSpacing does.
*/
class HarmonicGlobalsConfig
{
public:
    /**
        @param panelKey      Key for the PanelConfig this slot is drawn as, passed up to
                             PanelComponent. It declares no header and carries the slot's fixed
                             width.
        @param valueKey      Key SHARED by the phase and randomization fields. One key, because the
                             two differ only in which parameter each is handed, which is per-instance
                             content rather than style.
        @param countValueKey The count field's own key, because its range is 512 wide and needs a
                             skewed drag the other two must not have.
        @param descriptorKey Key SHARED by all three descriptor labels, for the same reason.
        @param labelHeight   Pixel height of a column's descriptor row.
        @param valueHeight   Pixel height of a column's value row.
        @param columnGap     Pixel gap between neighbouring columns, taken from the inside of their
                             shared edges and on top of the two widget margins already meeting there.
        @param paddingKey    Key for the slot's padding -- the band inside its own border that the
                             columns are laid out within -- or std::nullopt for none, which is what
                             the shipping slot passes.
    */
    HarmonicGlobalsConfig(ConfigKeys::PanelType panelKey,
                          ConfigKeys::TextLabelDraggableType valueKey,
                          ConfigKeys::TextLabelDraggableType countValueKey,
                          ConfigKeys::TextLabelStaticType descriptorKey,
                          int labelHeight, int valueHeight, int columnGap,
                          std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : panelKey(panelKey), valueKey(valueKey), countValueKey(countValueKey),
          descriptorKey(descriptorKey),
          labelHeight(labelHeight), valueHeight(valueHeight), columnGap(columnGap),
          paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType              getPanelKey()      const { return panelKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getValueKey()      const { return valueKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getCountValueKey() const { return countValueKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType    getDescriptorKey() const { return descriptorKey; }
    [[nodiscard]] int getLabelHeight() const { return labelHeight; }
    [[nodiscard]] int getValueHeight() const { return valueHeight; }
    [[nodiscard]] int getColumnGap()   const { return columnGap; }

    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked.
    */
    bool operator==(const HarmonicGlobalsConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<HarmonicGlobalsConfig>& describeFields()
    {
        static const FieldTable<HarmonicGlobalsConfig> table {
            Fields::member("panelKey", &HarmonicGlobalsConfig::panelKey),
            Fields::member("valueKey", &HarmonicGlobalsConfig::valueKey),
            Fields::member("countValueKey", &HarmonicGlobalsConfig::countValueKey),
            Fields::member("descriptorKey", &HarmonicGlobalsConfig::descriptorKey),
            Fields::member("labelHeight", &HarmonicGlobalsConfig::labelHeight, FieldBounds::nonNegative()),
            Fields::member("valueHeight", &HarmonicGlobalsConfig::valueHeight, FieldBounds::nonNegative()),
            Fields::member("columnGap", &HarmonicGlobalsConfig::columnGap, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &HarmonicGlobalsConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::PanelType              panelKey;
    ConfigKeys::TextLabelDraggableType valueKey;
    ConfigKeys::TextLabelDraggableType countValueKey;
    ConfigKeys::TextLabelStaticType    descriptorKey;
    int labelHeight;
    int valueHeight;
    int columnGap;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
