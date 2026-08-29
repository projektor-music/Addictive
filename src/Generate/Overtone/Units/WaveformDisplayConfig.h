/*
  ==============================================================================

    WaveformDisplayConfig.h
    Created: 28 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================

/**
    Style data for a WaveformDisplayComponent: the panel it is drawn as, which view it hosts, and
    the options button and menu it opens.

    Co-located with the component rather than living in Graphics/Configs/, and that placement is the
    rule rather than a convenience: Graphics/Configs/Components holds configs for REUSABLE widgets,
    and this one configures a section-specific Unit that only the overtone generator builds. It
    follows OutputSectionConfig, HarmonicEditorConfig and OvertoneConfig, which sit beside their own
    components for the same reason.

    Holds the panel key as a CHILD KEY, the way OutputSectionConfig does, so the component takes one
    key rather than two: WaveformDisplayComponent derives PanelComponent and passes getPanelKey()
    straight up to its base.

    **The background, the outline and the padding are all reached through that panel key rather than
    restated here, and the omission is deliberate.** PanelComponent already resolves all three from
    the PanelConfig and paints the first two itself, so a second copy on this config would be a
    second place the same appearance could be decided from -- and the one that lost would lose
    silently, since nothing would read it.

    **Nothing about the trace is described here either**, for the same reason one level down: the
    block hosts a view and the view owns the picture, so its line colour and thickness live on
    WaveformComputedViewConfig. What this config names is which view to build, as a child key --
    the same shape as the panel key above it.

    No fixed-size fields, for the same reason: the block flexes on both axes, that comes from the
    PanelConfig panelKey resolves, and PanelComponent already forwards it.

    The menu key is a MenuDropdownType even though this block has no dropdown. That config type is
    where MenuListComponent reads its whole row style from, and a list is what this block opens --
    so the key is borrowed for its list half and its trigger half goes unread. Naming the key after
    the config type it resolves is what keeps ConfigFactory's one-map-per-type rule intact.
*/
class WaveformDisplayConfig
{
public:
    /**
        @param panelKey          Key for the PanelConfig this component is drawn as, passed up to
                                 PanelComponent. Its background, outline, padding and per-axis
                                 flexibility are all this block's, reached through here.
        @param computedViewKey   Key for the computed-cycle view this block hosts. Its trace colour
                                 and thickness are reached through here, not restated on this config.
        @param optionsButtonKey  Key for the icon button that opens the options menu.
        @param menuKey           Key for the options menu's row and list style. A MenuDropdownType
                                 because that is the config MenuListComponent reads; only its list
                                 half is used, since this block has no dropdown trigger.
        @param optionsButtonSize Side length of the square options button, in pixels.
    */
    WaveformDisplayConfig(ConfigKeys::PanelType panelKey,
                          ConfigKeys::WaveformComputedViewType computedViewKey,
                          ConfigKeys::ButtonIconType optionsButtonKey,
                          ConfigKeys::MenuDropdownType menuKey,
                          int optionsButtonSize)
        : panelKey(panelKey), computedViewKey(computedViewKey),
          optionsButtonKey(optionsButtonKey), menuKey(menuKey), optionsButtonSize(optionsButtonSize)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType        getPanelKey()         const { return panelKey; }
    [[nodiscard]] ConfigKeys::WaveformComputedViewType getComputedViewKey() const { return computedViewKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType   getOptionsButtonKey() const { return optionsButtonKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getMenuKey()          const { return menuKey; }
    [[nodiscard]] int getOptionsButtonSize() const { return optionsButtonSize; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const WaveformDisplayConfig&) const = default;

private:
    ConfigKeys::PanelType        panelKey;
    ConfigKeys::WaveformComputedViewType computedViewKey;
    ConfigKeys::ButtonIconType   optionsButtonKey;
    ConfigKeys::MenuDropdownType menuKey;
    int optionsButtonSize;
};
