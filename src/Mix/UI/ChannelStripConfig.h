/*
  ==============================================================================

    ChannelStripConfig.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Core/Reflection/FieldTable.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/** Style and layout data for a ChannelStripComponent; every size is in pixels at the 1300x720 reference. */
class ChannelStripConfig
{
public:
    /**
        @param faderKey       Key for the Volume fader.
        @param knobKey        Key for the Width knob.
        @param panKnobKey     Key for the centre-out Pan knob.
        @param readoutKey     Key for a control's value readout.
        @param titleKey       Key for the strip's title.
        @param labelKey       Key for a knob's label.
        @param toggleKey      Key for Mute and Solo.
        @param backgroundKey  Key for the strip's fill.
        @param outlineKey     Key for the strip's outline.
        @param meterKey       Key for the meter's level.
        @param padding        Pixels inside the strip's outline.
        @param columnWidth    One knob column's width.
        @param knobHeight     A knob's height.
        @param labelHeight    A knob label's height.
        @param readoutHeight  A readout's height.
        @param toggleHeight   Mute's and Solo's height.
        @param titleHeight    The title's height.
        @param rowGap         Pixels between bands.
        @param meterWidth     The meter's width.
        @param meterGap       Pixels left of the meter.
        @param stripGap       Pixels between two strips.
        @param topGap         Pixels between the matrix and the strips.
        @param faderHeight    The fader's and the meter's height.
        @param volumeColumnWidth The width holding fader, gap and meter.
        @param stripWidth     One strip's width.
    */
    ChannelStripConfig(ConfigKeys::FaderType faderKey, ConfigKeys::KnobType knobKey, ConfigKeys::KnobType panKnobKey, ConfigKeys::TextLabelDraggableType readoutKey,
                       ConfigKeys::TextLabelStaticType titleKey, ConfigKeys::TextLabelStaticType labelKey, ConfigKeys::ButtonTextType toggleKey,
                       ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey, ConfigKeys::StateColorType meterKey,
                       int padding, int columnWidth, int knobHeight, int labelHeight, int readoutHeight, int toggleHeight,
                       int titleHeight, int rowGap, int meterWidth, int meterGap, int stripGap, int topGap,
                       int faderHeight, int volumeColumnWidth, int stripWidth)
        : faderKey(faderKey), knobKey(knobKey), panKnobKey(panKnobKey), readoutKey(readoutKey), titleKey(titleKey), labelKey(labelKey), toggleKey(toggleKey),
          backgroundKey(backgroundKey), outlineKey(outlineKey), meterKey(meterKey), padding(padding), columnWidth(columnWidth),
          knobHeight(knobHeight), labelHeight(labelHeight), readoutHeight(readoutHeight), toggleHeight(toggleHeight),
          titleHeight(titleHeight), rowGap(rowGap), meterWidth(meterWidth), meterGap(meterGap), stripGap(stripGap), topGap(topGap),
          faderHeight(faderHeight), volumeColumnWidth(volumeColumnWidth), stripWidth(stripWidth)
    {
    }

    [[nodiscard]] ConfigKeys::FaderType getFaderKey()  const { return faderKey; }
    [[nodiscard]] ConfigKeys::KnobType getKnobKey()    const { return knobKey; }
    [[nodiscard]] ConfigKeys::KnobType getPanKnobKey() const { return panKnobKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getReadoutKey() const { return readoutKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getTitleKey() const { return titleKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getLabelKey() const { return labelKey; }
    [[nodiscard]] ConfigKeys::ButtonTextType getToggleKey()     const { return toggleKey; }
    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey() const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()    const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getMeterKey()      const { return meterKey; }
    [[nodiscard]] int getPadding()       const { return padding; }
    [[nodiscard]] int getColumnWidth()   const { return columnWidth; }
    [[nodiscard]] int getKnobHeight()    const { return knobHeight; }
    [[nodiscard]] int getLabelHeight()   const { return labelHeight; }
    [[nodiscard]] int getReadoutHeight() const { return readoutHeight; }
    [[nodiscard]] int getToggleHeight()  const { return toggleHeight; }
    [[nodiscard]] int getTitleHeight()   const { return titleHeight; }
    [[nodiscard]] int getRowGap()        const { return rowGap; }
    [[nodiscard]] int getMeterWidth()    const { return meterWidth; }
    [[nodiscard]] int getMeterGap()      const { return meterGap; }
    [[nodiscard]] int getStripGap()      const { return stripGap; }
    [[nodiscard]] int getTopGap()        const { return topGap; }
    [[nodiscard]] int getFaderHeight()   const { return faderHeight; }
    [[nodiscard]] int getVolumeColumnWidth() const { return volumeColumnWidth; }
    [[nodiscard]] int getStripWidth()    const { return stripWidth; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const ChannelStripConfig&) const = default;

    /** This config's fields, by name. */
    [[nodiscard]] static const FieldTable<ChannelStripConfig>& describeFields()
    {
        static const FieldTable<ChannelStripConfig> table {
            Fields::member("faderKey", &ChannelStripConfig::faderKey),
            Fields::member("knobKey", &ChannelStripConfig::knobKey),
            Fields::member("panKnobKey", &ChannelStripConfig::panKnobKey),
            Fields::member("readoutKey", &ChannelStripConfig::readoutKey),
            Fields::member("titleKey", &ChannelStripConfig::titleKey),
            Fields::member("labelKey", &ChannelStripConfig::labelKey),
            Fields::member("toggleKey", &ChannelStripConfig::toggleKey),
            Fields::member("backgroundKey", &ChannelStripConfig::backgroundKey),
            Fields::member("outlineKey", &ChannelStripConfig::outlineKey),
            Fields::member("meterKey", &ChannelStripConfig::meterKey),
            Fields::member("padding", &ChannelStripConfig::padding),
            Fields::member("columnWidth", &ChannelStripConfig::columnWidth),
            Fields::member("knobHeight", &ChannelStripConfig::knobHeight),
            Fields::member("labelHeight", &ChannelStripConfig::labelHeight),
            Fields::member("readoutHeight", &ChannelStripConfig::readoutHeight),
            Fields::member("toggleHeight", &ChannelStripConfig::toggleHeight),
            Fields::member("titleHeight", &ChannelStripConfig::titleHeight),
            Fields::member("rowGap", &ChannelStripConfig::rowGap),
            Fields::member("meterWidth", &ChannelStripConfig::meterWidth),
            Fields::member("meterGap", &ChannelStripConfig::meterGap),
            Fields::member("stripGap", &ChannelStripConfig::stripGap),
            Fields::member("topGap", &ChannelStripConfig::topGap),
            Fields::member("faderHeight", &ChannelStripConfig::faderHeight),
            Fields::member("volumeColumnWidth", &ChannelStripConfig::volumeColumnWidth),
            Fields::member("stripWidth", &ChannelStripConfig::stripWidth),
        };

        return table;
    }

private:
    ConfigKeys::FaderType faderKey;
    ConfigKeys::KnobType knobKey, panKnobKey;
    ConfigKeys::TextLabelDraggableType readoutKey;
    ConfigKeys::TextLabelStaticType titleKey, labelKey;
    ConfigKeys::ButtonTextType toggleKey;
    ConfigKeys::StateColorType backgroundKey, outlineKey, meterKey;
    int padding, columnWidth, knobHeight, labelHeight, readoutHeight, toggleHeight;
    int titleHeight, rowGap, meterWidth, meterGap, stripGap, topGap;
    int faderHeight, volumeColumnWidth, stripWidth;
};
