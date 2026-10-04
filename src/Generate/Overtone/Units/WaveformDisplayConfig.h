/*
  ==============================================================================

    WaveformDisplayConfig.h
    Created: 28 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Graphics/Configs/ConfigKeys.h"

#include "Core/Managers/FontManager.h"

#include <vector>
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Style data for a WaveformDisplayComponent: the panel it is drawn as, which views it hosts, the
    bar of view buttons and option dropdowns along its top, the label naming the current view, and
    the time-base options the Time dropdown offers.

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
    WaveformComputedViewConfig and WaveformMeasuredViewConfig. What this config names is *which views
    to build*, as child keys -- the same shape as the panel key beside it, and one per view the
    block can show.

    **The time options are the block's rather than the measured view's, and the split is deliberate.**
    The view knows how to draw a window of any length; WHICH lengths a user may pick between is a
    dropdown decision, and the dropdown belongs to the block. **Every option must stay at or under
    Constants::analysisMaxWindowMilliseconds**, which is the ceiling the audio tap's ring was sized
    for -- a longer one does not fail, it silently eats the history the trigger searches back
    through. The view clamps as a backstop, but the list here is where the rule is actually kept.

    **The label's style is here for the same reason the view buttons' is**: the label names the
    current view, and which view is current is the block's business, not any view's.

    No fixed-size fields, for the same reason: the block flexes on both axes, that comes from the
    PanelConfig panelKey resolves, and PanelComponent already forwards it.

    The view buttons share one ButtonIconType key and one side length, and toggle state shows which view is current.

    The menu key styles both option dropdowns, Scale and Time, each shown beside its caption only when the current view supports it.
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
        @param viewButtonKey     Key for the three view buttons' style.
        @param menuKey           Key for the Scale and Time dropdowns' style.
        @param viewButtonSize    Side length of each square view button, in pixels, which is also the bar's height.
        @param measuredViewKey   Key for the measured-waveform view this block hosts.
        @param labelKey          Key for the view label's text colour.
        @param labelFont         Font alias the view label is drawn in.
        @param labelHeight       View label text height, in pixels.
        @param timeOptionsMilliseconds The window lengths the Time menu offers, shortest first. Each
                                 must be at or under Constants::analysisMaxWindowMilliseconds.
        @param spectrumViewKey   Key for the measured-spectrum view this block hosts.
        @param captionKey        Key for the Scale and Time captions.
        @param scaleCaptionWidth Width of the Scale caption, in pixels.
        @param scaleMenuWidth    Width of the Scale dropdown, in pixels.
        @param timeCaptionWidth  Width of the Time caption, in pixels.
        @param timeMenuWidth     Width of the Time dropdown, in pixels.
        @param controlGap        Gap between neighbouring controls in the bar, in pixels.
        @param labelInset        Space on each side of the view name inside its box, which starts at the panel's left border, in pixels.
    */
    WaveformDisplayConfig(ConfigKeys::PanelType panelKey,
                          ConfigKeys::WaveformComputedViewType computedViewKey,
                          ConfigKeys::ButtonIconType viewButtonKey,
                          ConfigKeys::MenuDropdownType menuKey,
                          int viewButtonSize,
                          ConfigKeys::WaveformMeasuredViewType measuredViewKey,
                          ConfigKeys::StateColorType labelKey,
                          FontManager::Type labelFont,
                          int labelHeight,
                          std::vector<double> timeOptionsMilliseconds,
                          ConfigKeys::SpectrumMeasuredViewType spectrumViewKey,
                          ConfigKeys::TextLabelStaticType captionKey,
                          int scaleCaptionWidth, int scaleMenuWidth,
                          int timeCaptionWidth, int timeMenuWidth, int controlGap,
                          int labelInset)
        : panelKey(panelKey), computedViewKey(computedViewKey),
          viewButtonKey(viewButtonKey), menuKey(menuKey), viewButtonSize(viewButtonSize),
          measuredViewKey(measuredViewKey), labelKey(labelKey), labelFont(labelFont),
          labelHeight(labelHeight), timeOptionsMilliseconds(std::move(timeOptionsMilliseconds)),
          spectrumViewKey(spectrumViewKey), captionKey(captionKey),
          scaleCaptionWidth(scaleCaptionWidth), scaleMenuWidth(scaleMenuWidth),
          timeCaptionWidth(timeCaptionWidth), timeMenuWidth(timeMenuWidth), controlGap(controlGap),
          labelInset(labelInset)
    {
    }

    [[nodiscard]] ConfigKeys::PanelType        getPanelKey()         const { return panelKey; }
    [[nodiscard]] ConfigKeys::WaveformComputedViewType getComputedViewKey() const { return computedViewKey; }
    [[nodiscard]] ConfigKeys::ButtonIconType   getViewButtonKey()    const { return viewButtonKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getMenuKey()          const { return menuKey; }
    [[nodiscard]] int getViewButtonSize()    const { return viewButtonSize; }
    [[nodiscard]] ConfigKeys::WaveformMeasuredViewType getMeasuredViewKey() const { return measuredViewKey; }
    [[nodiscard]] ConfigKeys::StateColorType getLabelKey()    const { return labelKey; }
    [[nodiscard]] FontManager::Type          getLabelFont()   const { return labelFont; }
    [[nodiscard]] int                        getLabelHeight() const { return labelHeight; }
    [[nodiscard]] const std::vector<double>& getTimeOptionsMilliseconds() const { return timeOptionsMilliseconds; }
    [[nodiscard]] ConfigKeys::SpectrumMeasuredViewType getSpectrumViewKey() const { return spectrumViewKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getCaptionKey() const { return captionKey; }
    [[nodiscard]] int getScaleCaptionWidth() const { return scaleCaptionWidth; }
    [[nodiscard]] int getScaleMenuWidth()    const { return scaleMenuWidth; }
    [[nodiscard]] int getTimeCaptionWidth()  const { return timeCaptionWidth; }
    [[nodiscard]] int getTimeMenuWidth()     const { return timeMenuWidth; }
    [[nodiscard]] int getControlGap()        const { return controlGap; }
    [[nodiscard]] int getLabelInset()        const { return labelInset; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const WaveformDisplayConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<WaveformDisplayConfig>& describeFields()
    {
        static const FieldTable<WaveformDisplayConfig> table {
            Fields::member("panelKey", &WaveformDisplayConfig::panelKey),
            Fields::member("computedViewKey", &WaveformDisplayConfig::computedViewKey),
            Fields::member("viewButtonKey", &WaveformDisplayConfig::viewButtonKey),
            Fields::member("menuKey", &WaveformDisplayConfig::menuKey),
            Fields::member("viewButtonSize", &WaveformDisplayConfig::viewButtonSize, FieldBounds::nonNegative()),
            Fields::member("measuredViewKey", &WaveformDisplayConfig::measuredViewKey),
            Fields::member("labelKey", &WaveformDisplayConfig::labelKey),
            Fields::member("labelFont", &WaveformDisplayConfig::labelFont),
            Fields::member("labelHeight", &WaveformDisplayConfig::labelHeight, FieldBounds::nonNegative()),
            Fields::member("timeOptionsMilliseconds", &WaveformDisplayConfig::timeOptionsMilliseconds),
            Fields::member("spectrumViewKey", &WaveformDisplayConfig::spectrumViewKey),
            Fields::member("captionKey", &WaveformDisplayConfig::captionKey),
            Fields::member("scaleCaptionWidth", &WaveformDisplayConfig::scaleCaptionWidth, FieldBounds::nonNegative()),
            Fields::member("scaleMenuWidth", &WaveformDisplayConfig::scaleMenuWidth, FieldBounds::nonNegative()),
            Fields::member("timeCaptionWidth", &WaveformDisplayConfig::timeCaptionWidth, FieldBounds::nonNegative()),
            Fields::member("timeMenuWidth", &WaveformDisplayConfig::timeMenuWidth, FieldBounds::nonNegative()),
            Fields::member("controlGap", &WaveformDisplayConfig::controlGap, FieldBounds::nonNegative()),
            Fields::member("labelInset", &WaveformDisplayConfig::labelInset, FieldBounds::nonNegative()),
        };

        return table;
    }

private:
    ConfigKeys::PanelType        panelKey;
    ConfigKeys::WaveformComputedViewType computedViewKey;
    ConfigKeys::ButtonIconType   viewButtonKey;
    ConfigKeys::MenuDropdownType menuKey;
    int viewButtonSize;
    ConfigKeys::WaveformMeasuredViewType measuredViewKey;
    ConfigKeys::StateColorType labelKey;
    FontManager::Type labelFont;
    int labelHeight;
    std::vector<double> timeOptionsMilliseconds;
    ConfigKeys::SpectrumMeasuredViewType spectrumViewKey;
    ConfigKeys::TextLabelStaticType captionKey;
    int scaleCaptionWidth;
    int scaleMenuWidth;
    int timeCaptionWidth;
    int timeMenuWidth;
    int controlGap;
    int labelInset;
};
