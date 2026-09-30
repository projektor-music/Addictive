/*
  ==============================================================================

    OutputSectionConfig.h
    Created: 27 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Layout data for an OutputSectionComponent: the panel it is drawn as, the keys of the four
    widgets it builds, and the pixel heights of the rows they sit in.

    Lives in Graphics/Configs/Units/ because its component lives in Graphics/Units/: the module is
    shared by every oscillator type rather than owned by one, so it is part of the reusable library
    and its config follows the library's own rule. It sat beside the component in
    Generate/Overtone/Units/ until 2026-09-03, under the opposite rule -- a config for a
    generator-specific Unit stays out of Graphics/ -- which stopped applying the moment the component
    stopped being generator-specific. HarmonicEditorConfig and WaveformDisplayConfig are still
    co-located for the original reason.

    Holds the panel key as a CHILD KEY, the way OvertoneConfig does, so the component takes one key
    rather than two: OutputSectionComponent derives PanelComponent and passes getPanelKey() straight
    up to its base. That indirection is also what keeps module-specific numbers out of PanelConfig,
    which every panel in the plugin shares.

    No fixed-size fields. The module's fixed width and flexing height come from the PanelConfig that
    panelKey resolves, which PanelComponent already forwards -- so there is deliberately nothing here
    for a getFixedWidth()/getFixedHeight() override to read, and adding one would introduce a second
    place the row's shape could be decided from.

    Every row height is in pixels rather than a ratio, the knob's included. Type does not scale with
    a ratio -- a label and a readout need the height their font needs -- and giving the knob a ratio
    or the leftover instead would leave it floating at the top of a tall module with the readout
    stranded at the bottom, which is exactly what the first draft did. With all four authored, the
    three level rows stay one group and the module's slack goes between that group and the toggles.

    The row heights and toggleSpacing together imply a MINIMUM COMFORTABLE HEIGHT for the module:
    padding + labelHeight + knobHeight + valueHeight + toggleHeight + toggleSpacing + clipToggleHeight
    + the clip panel's own vertical padding. Below that the level group has no slack left and the
    readout's row is what gives way, since the clip panel and then the toggles are taken off the bottom first and
    keep their authored height at any height. That degradation order is deliberate.
*/
class OutputSectionConfig
{
public:
    /**
        @param panelKey       Key for the PanelConfig this component is drawn as, passed up to
                              PanelComponent. Its fixedWidth is what the module claims in the row.
        @param knobKey        Key for the level knob.
        @param valueKey       Key for the level readout beneath the knob.
        @param descriptorKey  Key for the static label naming the knob.
        @param toggleKey      Key SHARED by all four toggles. One key, because they differ only in
                              their label text, which is per-instance content.
        @param labelHeight    Pixel height of the descriptor label's row.
        @param knobHeight     Pixel height of the knob's row. Authored rather than read off the
                              knob's own config, so the three stacked rows are decided in one
                              place -- the knob is centred inside whatever this gives it.
        @param valueHeight    Pixel height of the readout's row.
        @param toggleHeight   Pixel height of the mute and invert row.
        @param controlWidth   Pixel width of the centred band the readout is laid out in, and of
                              each toggle in the two switch rows. The horizontal counterpart of the row heights: those decide
                              how much height a control gets, this decides how much width. Authored
                              rather than read off the knob's config for the same reason knobHeight
                              is -- the module decides the band, the child decides its own size --
                              and must be at least the knob's own width, or the knob would stick out
                              of the column the band forms.
        @param toggleSpacing  Pixel gap between the switch row and the clip panel below it, on top
                              of the margins already meeting between them.
        @param paddingKey     Key for the module's padding -- the band inside its own border that
                              its rows are laid out within -- or std::nullopt for none.
        @param clipPanelKey   Key for the sub-panel the two clip toggles are drawn on.
        @param clipToggleHeight    Pixel height of one of those clip toggles.
        @param clipPanelPaddingKey Key for that sub-panel's own padding, or std::nullopt for none.
    */
    OutputSectionConfig(ConfigKeys::PanelType panelKey,
                        ConfigKeys::KnobType knobKey,
                        ConfigKeys::TextLabelDraggableType valueKey,
                        ConfigKeys::TextLabelStaticType descriptorKey,
                        ConfigKeys::ButtonTextType toggleKey,
                        int labelHeight, int knobHeight, int valueHeight, int toggleHeight,
                        int controlWidth, int toggleSpacing,
                        std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt,
                        ConfigKeys::PanelType clipPanelKey = ConfigKeys::OutputClipPanel,
                        int clipToggleHeight = 0,
                        std::optional<ConfigKeys::EdgeType> clipPanelPaddingKey = std::nullopt)
        : panelKey(panelKey), knobKey(knobKey), valueKey(valueKey), descriptorKey(descriptorKey),
          toggleKey(toggleKey), labelHeight(labelHeight), knobHeight(knobHeight),
          valueHeight(valueHeight), toggleHeight(toggleHeight), controlWidth(controlWidth),
          toggleSpacing(toggleSpacing), paddingKey(paddingKey), clipPanelKey(clipPanelKey),
          clipToggleHeight(clipToggleHeight), clipPanelPaddingKey(clipPanelPaddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType                getPanelKey()      const { return panelKey; }
    [[nodiscard]] ConfigKeys::KnobType                 getKnobKey()       const { return knobKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType   getValueKey()      const { return valueKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType      getDescriptorKey() const { return descriptorKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType           getToggleKey()     const { return toggleKey; }
    [[nodiscard]] int getLabelHeight()  const { return labelHeight; }
    [[nodiscard]] int getKnobHeight()   const { return knobHeight; }
    [[nodiscard]] int getValueHeight()  const { return valueHeight; }
    [[nodiscard]] int getToggleHeight() const { return toggleHeight; }
    [[nodiscard]] int getControlWidth()  const { return controlWidth; }
    [[nodiscard]] int getToggleSpacing() const { return toggleSpacing; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }
    [[nodiscard]] ConfigKeys::PanelType getClipPanelKey()     const { return clipPanelKey; }
    [[nodiscard]] int                   getClipToggleHeight() const { return clipToggleHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getClipPanelPaddingKey() const { return clipPanelPaddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const OutputSectionConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<OutputSectionConfig>& describeFields()
    {
        static const FieldTable<OutputSectionConfig> table {
            Fields::member("panelKey", &OutputSectionConfig::panelKey),
            Fields::member("knobKey", &OutputSectionConfig::knobKey),
            Fields::member("valueKey", &OutputSectionConfig::valueKey),
            Fields::member("descriptorKey", &OutputSectionConfig::descriptorKey),
            Fields::member("toggleKey", &OutputSectionConfig::toggleKey),
            Fields::member("labelHeight", &OutputSectionConfig::labelHeight, FieldBounds::nonNegative()),
            Fields::member("knobHeight", &OutputSectionConfig::knobHeight, FieldBounds::nonNegative()),
            Fields::member("valueHeight", &OutputSectionConfig::valueHeight, FieldBounds::nonNegative()),
            Fields::member("toggleHeight", &OutputSectionConfig::toggleHeight, FieldBounds::nonNegative()),
            Fields::member("controlWidth", &OutputSectionConfig::controlWidth, FieldBounds::nonNegative()),
            Fields::member("toggleSpacing", &OutputSectionConfig::toggleSpacing, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &OutputSectionConfig::paddingKey),
            Fields::member("clipPanelKey", &OutputSectionConfig::clipPanelKey),
            Fields::member("clipToggleHeight", &OutputSectionConfig::clipToggleHeight, FieldBounds::nonNegative()),
            Fields::member("clipPanelPaddingKey", &OutputSectionConfig::clipPanelPaddingKey),
        };

        return table;
    }

private:
    ConfigKeys::PanelType              panelKey;
    ConfigKeys::KnobType               knobKey;
    ConfigKeys::TextLabelDraggableType valueKey;
    ConfigKeys::TextLabelStaticType    descriptorKey;
    ConfigKeys::ButtonTextType         toggleKey;
    int labelHeight;
    int knobHeight;
    int valueHeight;
    int toggleHeight;
    int controlWidth;
    int toggleSpacing;
    std::optional<ConfigKeys::EdgeType> paddingKey;
    ConfigKeys::PanelType clipPanelKey;
    int clipToggleHeight;
    std::optional<ConfigKeys::EdgeType> clipPanelPaddingKey;
};
