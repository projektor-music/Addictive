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
        @param toggleKey      Key SHARED by both toggles. One key, because mute and invert differ
                              only in their label text, which is per-instance content.
        @param labelHeight    Pixel height of the descriptor label's row.
        @param knobHeight     Pixel height of the knob's row. Authored rather than read off the
                              knob's own config, so the three stacked rows are decided in one
                              place -- the knob is centred inside whatever this gives it.
        @param valueHeight    Pixel height of the readout's row.
        @param toggleHeight   Pixel height of the row holding both toggles side by side.
        @param paddingKey     Key for the module's padding -- the band inside its own border that
                              its rows are laid out within -- or std::nullopt for none.
    */
    OutputSectionConfig(ConfigKeys::PanelType panelKey,
                        ConfigKeys::KnobType knobKey,
                        ConfigKeys::TextLabelDraggableType valueKey,
                        ConfigKeys::TextLabelStaticType descriptorKey,
                        ConfigKeys::ButtonTextType toggleKey,
                        int labelHeight, int knobHeight, int valueHeight, int toggleHeight,
                        std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : panelKey(panelKey), knobKey(knobKey), valueKey(valueKey), descriptorKey(descriptorKey),
          toggleKey(toggleKey), labelHeight(labelHeight), knobHeight(knobHeight),
          valueHeight(valueHeight), toggleHeight(toggleHeight), paddingKey(paddingKey)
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
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const OutputSectionConfig&) const = default;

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
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
