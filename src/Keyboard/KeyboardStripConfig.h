/*
  ==============================================================================

    KeyboardStripConfig.h
    Created: 3 Oct 2026 12:55:12pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/** Style and layout data for a KeyboardStripComponent: its colours, the keys' geometry and the three fixed section widths. */
class KeyboardStripConfig
{
public:
    /**
        @param backgroundKey       Key for the fill behind every section.
        @param outlineKey          Key for the top edge and the section dividers.
        @param whiteKeyKey         Key for a white key; its Select colour is the pressed colour.
        @param blackKeyKey         Key for a black key; its Select colour is the pressed colour.
        @param scaleMarkerKey      Key for the bar along the top of each key inside the keyboard's scale.
        @param keyOutlineKey       Key for the line between two keys.
        @param scaleMenuKey        Key for the scale section's two dropdowns.
        @param whiteKeyWidth       Width of every white key in pixels; the keys never stretch.
        @param blackKeyWidth       Width of every black key in pixels.
        @param blackKeyHeightRatio A black key's height as a fraction of the keys' height.
        @param scaleMarkerHeight   Height in pixels of that bar.
        @param lowestNote          The MIDI note of the leftmost key.
        @param wheelSectionWidth   Fixed width of the wheel section on the left.
        @param voiceSectionWidth   Fixed width of the voice section, left of the scale section.
        @param scaleSectionWidth   Fixed width of the scale section on the right.
        @param wheelKey            Key for both wheels.
        @param rangeLabelKey       Key for the pitch wheel's two range labels.
        @param wheelWidth          Width of each wheel.
        @param wheelGap            Gap before each wheel.
        @param rangeLabelWidth     Width of the range labels' column.
        @param rangeLabelHeight    Height of each range label.
        @param voiceSectionKey     Key for the voice section.
        @param scaleCaptionKey     Key for the caption above the scale section's two dropdowns.
        @param sectionGap          Space between the scale section's divider and the controls on either side of it.
        @param paddingKey          Key for the inset between the strip's edge and its sections, or std::nullopt for none.
    */
    KeyboardStripConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
                        ConfigKeys::StateColorType whiteKeyKey, ConfigKeys::StateColorType blackKeyKey,
                        ConfigKeys::StateColorType scaleMarkerKey,
                        ConfigKeys::StateColorType keyOutlineKey, ConfigKeys::MenuDropdownType scaleMenuKey,
                        int whiteKeyWidth, int blackKeyWidth, float blackKeyHeightRatio, int scaleMarkerHeight, int lowestNote,
                        int wheelSectionWidth, int voiceSectionWidth, int scaleSectionWidth,
                        ConfigKeys::WheelType wheelKey, ConfigKeys::TextLabelDraggableType rangeLabelKey,
                        int wheelWidth, int wheelGap, int rangeLabelWidth, int rangeLabelHeight,
                        ConfigKeys::VoiceSectionType voiceSectionKey,
                        ConfigKeys::TextLabelStaticType scaleCaptionKey, int sectionGap,
                        std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), whiteKeyKey(whiteKeyKey), blackKeyKey(blackKeyKey),
          scaleMarkerKey(scaleMarkerKey), keyOutlineKey(keyOutlineKey), scaleMenuKey(scaleMenuKey), whiteKeyWidth(whiteKeyWidth), blackKeyWidth(blackKeyWidth),
          blackKeyHeightRatio(blackKeyHeightRatio), scaleMarkerHeight(scaleMarkerHeight), lowestNote(lowestNote), wheelSectionWidth(wheelSectionWidth),
          voiceSectionWidth(voiceSectionWidth), scaleSectionWidth(scaleSectionWidth), wheelKey(wheelKey),
          rangeLabelKey(rangeLabelKey), wheelWidth(wheelWidth), wheelGap(wheelGap), rangeLabelWidth(rangeLabelWidth),
          rangeLabelHeight(rangeLabelHeight), voiceSectionKey(voiceSectionKey),
          scaleCaptionKey(scaleCaptionKey), sectionGap(sectionGap), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()  const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()     const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getWhiteKeyKey()    const { return whiteKeyKey; }
    [[nodiscard]] ConfigKeys::StateColorType getBlackKeyKey()    const { return blackKeyKey; }
    [[nodiscard]] ConfigKeys::StateColorType getScaleMarkerKey() const { return scaleMarkerKey; }
    [[nodiscard]] ConfigKeys::StateColorType getKeyOutlineKey()  const { return keyOutlineKey; }
    [[nodiscard]] ConfigKeys::MenuDropdownType getScaleMenuKey() const { return scaleMenuKey; }
    [[nodiscard]] int   getWhiteKeyWidth()       const { return whiteKeyWidth; }
    [[nodiscard]] int   getBlackKeyWidth()       const { return blackKeyWidth; }
    [[nodiscard]] float getBlackKeyHeightRatio() const { return blackKeyHeightRatio; }
    [[nodiscard]] int   getScaleMarkerHeight()   const { return scaleMarkerHeight; }
    [[nodiscard]] int   getLowestNote()          const { return lowestNote; }
    [[nodiscard]] int   getWheelSectionWidth()   const { return wheelSectionWidth; }
    [[nodiscard]] int   getVoiceSectionWidth()   const { return voiceSectionWidth; }
    [[nodiscard]] int   getScaleSectionWidth()   const { return scaleSectionWidth; }
    [[nodiscard]] ConfigKeys::WheelType getWheelKey() const { return wheelKey; }
    [[nodiscard]] ConfigKeys::TextLabelDraggableType getRangeLabelKey() const { return rangeLabelKey; }
    [[nodiscard]] int   getWheelWidth()          const { return wheelWidth; }
    [[nodiscard]] int   getWheelGap()            const { return wheelGap; }
    [[nodiscard]] int   getRangeLabelWidth()     const { return rangeLabelWidth; }
    [[nodiscard]] int   getRangeLabelHeight()    const { return rangeLabelHeight; }
    [[nodiscard]] ConfigKeys::VoiceSectionType getVoiceSectionKey() const { return voiceSectionKey; }
    [[nodiscard]] ConfigKeys::TextLabelStaticType getScaleCaptionKey() const { return scaleCaptionKey; }
    [[nodiscard]] int getSectionGap() const { return sectionGap; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /** Field-by-field equality, so the round-trip tests compare a whole config in one expression. */
    bool operator==(const KeyboardStripConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<KeyboardStripConfig>& describeFields()
    {
        static const FieldTable<KeyboardStripConfig> table {
            Fields::member("backgroundKey", &KeyboardStripConfig::backgroundKey),
            Fields::member("outlineKey", &KeyboardStripConfig::outlineKey),
            Fields::member("whiteKeyKey", &KeyboardStripConfig::whiteKeyKey),
            Fields::member("blackKeyKey", &KeyboardStripConfig::blackKeyKey),
            Fields::member("scaleMarkerKey", &KeyboardStripConfig::scaleMarkerKey),
            Fields::member("keyOutlineKey", &KeyboardStripConfig::keyOutlineKey),
            Fields::member("scaleMenuKey", &KeyboardStripConfig::scaleMenuKey),
            Fields::member("whiteKeyWidth", &KeyboardStripConfig::whiteKeyWidth, FieldBounds::nonNegative()),
            Fields::member("blackKeyWidth", &KeyboardStripConfig::blackKeyWidth, FieldBounds::nonNegative()),
            Fields::member("blackKeyHeightRatio", &KeyboardStripConfig::blackKeyHeightRatio, FieldBounds { 0.0, 1.0 }),
            Fields::member("scaleMarkerHeight", &KeyboardStripConfig::scaleMarkerHeight, FieldBounds::nonNegative()),
            Fields::member("lowestNote", &KeyboardStripConfig::lowestNote, FieldBounds { 0.0, 127.0 }),
            Fields::member("wheelSectionWidth", &KeyboardStripConfig::wheelSectionWidth, FieldBounds::nonNegative()),
            Fields::member("voiceSectionWidth", &KeyboardStripConfig::voiceSectionWidth, FieldBounds::nonNegative()),
            Fields::member("scaleSectionWidth", &KeyboardStripConfig::scaleSectionWidth, FieldBounds::nonNegative()),
            Fields::member("wheelKey", &KeyboardStripConfig::wheelKey),
            Fields::member("rangeLabelKey", &KeyboardStripConfig::rangeLabelKey),
            Fields::member("wheelWidth", &KeyboardStripConfig::wheelWidth, FieldBounds::nonNegative()),
            Fields::member("wheelGap", &KeyboardStripConfig::wheelGap, FieldBounds::nonNegative()),
            Fields::member("rangeLabelWidth", &KeyboardStripConfig::rangeLabelWidth, FieldBounds::nonNegative()),
            Fields::member("rangeLabelHeight", &KeyboardStripConfig::rangeLabelHeight, FieldBounds::nonNegative()),
            Fields::member("voiceSectionKey", &KeyboardStripConfig::voiceSectionKey),
            Fields::member("scaleCaptionKey", &KeyboardStripConfig::scaleCaptionKey),
            Fields::member("sectionGap", &KeyboardStripConfig::sectionGap, FieldBounds::nonNegative()),
            Fields::member("paddingKey", &KeyboardStripConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType whiteKeyKey;
    ConfigKeys::StateColorType blackKeyKey;
    ConfigKeys::StateColorType scaleMarkerKey;
    ConfigKeys::StateColorType keyOutlineKey;
    ConfigKeys::MenuDropdownType scaleMenuKey;
    int whiteKeyWidth;
    int blackKeyWidth;
    float blackKeyHeightRatio;
    int scaleMarkerHeight;
    int lowestNote;
    int wheelSectionWidth;
    int voiceSectionWidth;
    int scaleSectionWidth;
    ConfigKeys::WheelType wheelKey;
    ConfigKeys::TextLabelDraggableType rangeLabelKey;
    int wheelWidth;
    int wheelGap;
    int rangeLabelWidth;
    int rangeLabelHeight;
    ConfigKeys::VoiceSectionType voiceSectionKey;
    ConfigKeys::TextLabelStaticType scaleCaptionKey;
    int sectionGap;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
