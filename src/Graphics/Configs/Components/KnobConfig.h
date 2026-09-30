/*
  ==============================================================================

    KnobConfig.h
    Created: 23 Aug 2026 12:41:07pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Reflection/FieldTable.h"

//==============================================================================

/**
    Visual style data for a KnobComponent (a rotary control drawn as a dial with a value arc).

    Colour fields are StateColorType keys rather than raw ColorManager::Type values -- each
    resolves (via ConfigFactory::getStateColorConfig) to a StateColorConfig carrying that role's
    base colour, plus whichever hover/select states that role defines.

    Angles are in radians, measured clockwise from twelve o'clock, matching
    juce::Graphics::addPieSegment and juce::Path::addCentredArc rather than standard mathematical
    convention -- so a value below pi points into the right half of the dial. The end angle is
    always the larger of the two; a knob does not wrap.
*/
class KnobConfig
{
public:
    /**
        @param backgroundKey     Key for the dial's fill colour.
        @param outlineKey        Key for the dial's outline, and for the unfilled part of the track.
        @param valueDisplayKey   Key for the filled part of the value arc.
        @param outlineWidth      Dial outline stroke width in pixels.
        @param arcThickness      Value-arc stroke width in pixels. Independent of outlineWidth, since
                                 the arc is a readout and the outline is a boundary.
        @param startAngleRadians Where the track begins, clockwise from twelve o'clock.
        @param endAngleRadians   Where the track ends. Must be greater than startAngleRadians.
        @param bipolar           Whether the arc fills outward from the track's centre instead of
                                 from its start -- for controls whose neutral value is the middle.
        @param modulatable       Whether the knob shows its modulation affordance.
        @param dragSensitivity   Pixels of drag for the full range (lower = more sensitive); Ctrl
                                 multiplies it by Constants::ctrlFineDragRatio for fine adjustment.
        @param fixedWidth        Pixel width the knob keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight       Pixel height, same rule as fixedWidth.
        @param marginKey         Key for the knob's margin -- the band outside its border, which its
                                 parent's layout leaves empty around it -- or std::nullopt for none.
        @param paddingKey        Key for the knob's padding -- the band inside its border that its
                                 own contents are inset by -- or std::nullopt for none.
    */
    KnobConfig(ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey,
               ConfigKeys::StateColorType valueDisplayKey, float outlineWidth, float arcThickness,
               float startAngleRadians, float endAngleRadians, bool bipolar,
               bool modulatable, int dragSensitivity,
               std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt,
               std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
               std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : backgroundKey(backgroundKey), outlineKey(outlineKey), valueDisplayKey(valueDisplayKey),
          outlineWidth(outlineWidth), arcThickness(arcThickness),
          startAngleRadians(startAngleRadians), endAngleRadians(endAngleRadians), bipolar(bipolar),
          modulatable(modulatable), dragSensitivity(dragSensitivity),
          fixedWidth(fixedWidth), fixedHeight(fixedHeight),
          marginKey(marginKey), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] ConfigKeys::StateColorType getBackgroundKey()   const { return backgroundKey; }
    [[nodiscard]] ConfigKeys::StateColorType getOutlineKey()      const { return outlineKey; }
    [[nodiscard]] ConfigKeys::StateColorType getValueDisplayKey() const { return valueDisplayKey; }
    [[nodiscard]] float getOutlineWidth()      const { return outlineWidth; }
    [[nodiscard]] float getArcThickness()      const { return arcThickness; }
    [[nodiscard]] float getStartAngleRadians() const { return startAngleRadians; }
    [[nodiscard]] float getEndAngleRadians()   const { return endAngleRadians; }
    [[nodiscard]] bool isBipolar()             const { return bipolar; }
    [[nodiscard]] bool isModulatable()         const { return modulatable; }
    [[nodiscard]] int  getDragSensitivity()    const { return dragSensitivity; }
    [[nodiscard]] std::optional<int> getFixedWidth()   const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight()  const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const { return marginKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every
        field, and a field added later than the assertion was written went unchecked.
        Compares stored data, not rendered outcome -- two configs whose fields differ
        are unequal even where both resolve to the same appearance.
    */
    bool operator==(const KnobConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<KnobConfig>& describeFields()
    {
        static const FieldTable<KnobConfig> table {
            Fields::member("backgroundKey", &KnobConfig::backgroundKey),
            Fields::member("outlineKey", &KnobConfig::outlineKey),
            Fields::member("valueDisplayKey", &KnobConfig::valueDisplayKey),
            Fields::member("outlineWidth", &KnobConfig::outlineWidth, FieldBounds::nonNegative()),
            Fields::member("arcThickness", &KnobConfig::arcThickness, FieldBounds::nonNegative()),
            Fields::member("startAngleRadians", &KnobConfig::startAngleRadians),
            Fields::member("endAngleRadians", &KnobConfig::endAngleRadians),
            Fields::member("bipolar", &KnobConfig::bipolar),
            Fields::member("modulatable", &KnobConfig::modulatable),
            Fields::member("dragSensitivity", &KnobConfig::dragSensitivity),
            Fields::member("fixedWidth", &KnobConfig::fixedWidth, FieldBounds::nonNegative()),
            Fields::member("fixedHeight", &KnobConfig::fixedHeight, FieldBounds::nonNegative()),
            Fields::member("marginKey", &KnobConfig::marginKey),
            Fields::member("paddingKey", &KnobConfig::paddingKey),
        };

        return table;
    }

private:
    ConfigKeys::StateColorType backgroundKey;
    ConfigKeys::StateColorType outlineKey;
    ConfigKeys::StateColorType valueDisplayKey;
    float outlineWidth;
    float arcThickness;
    float startAngleRadians;
    float endAngleRadians;
    bool  bipolar;

    // Carried for consistency with the box sliders, which already declare it. Nothing reads it
    // yet -- the modulation-assignment system that will is not built, so there is deliberately no
    // consumer to go looking for.
    bool  modulatable;

    int   dragSensitivity;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
