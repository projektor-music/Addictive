/*
  ==============================================================================

    EffectFaceConfig.h
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Core/Reflection/FieldTable.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/**
    Layout data for an EffectFaceComponent and the Visualizer inside it: the widget keys a face is built
    from and the fixed size every type shares.

    One size for every type, so the canvas lays a face out once and scales it with a transform.
*/
class EffectFaceConfig
{
public:
    /** Every field, in declaration order. */
    EffectFaceConfig(ConfigKeys::PanelType panelKey, ConfigKeys::KnobType knobKey, ConfigKeys::TextLabelStaticType knobLabelKey, ConfigKeys::ButtonTextType bypassKey, ConfigKeys::StateColorType nodeKey, ConfigKeys::StateColorType nodeConnectedKey, ConfigKeys::StateColorType selectionKey, ConfigKeys::StateColorType visualizerBackgroundKey, ConfigKeys::StateColorType visualizerTraceKey, ConfigKeys::StateColorType visualizerGridKey, ConfigKeys::StateColorType visualizerTextKey, int faceWidth, int faceHeight, int visualizerHeight, int knobLabelHeight, int nodeRadius, int bypassWidth, float selectionWidth)
        : panelKey(panelKey), knobKey(knobKey), knobLabelKey(knobLabelKey), bypassKey(bypassKey), nodeKey(nodeKey), nodeConnectedKey(nodeConnectedKey), selectionKey(selectionKey), visualizerBackgroundKey(visualizerBackgroundKey), visualizerTraceKey(visualizerTraceKey), visualizerGridKey(visualizerGridKey), visualizerTextKey(visualizerTextKey), faceWidth(faceWidth), faceHeight(faceHeight), visualizerHeight(visualizerHeight), knobLabelHeight(knobLabelHeight), nodeRadius(nodeRadius), bypassWidth(bypassWidth), selectionWidth(selectionWidth)
    {
    }

    /** The panel a face is drawn as; its header draws the name, bypass, pop-out and remove. */
    [[nodiscard]] ConfigKeys::PanelType getPanelKey() const { return panelKey; }

    /** The style every face knob shares. */
    [[nodiscard]] ConfigKeys::KnobType getKnobKey() const { return knobKey; }

    /** The style of the name under each face knob. */
    [[nodiscard]] ConfigKeys::TextLabelStaticType getKnobLabelKey() const { return knobLabelKey; }

    /** The header bypass toggle. */
    [[nodiscard]] ConfigKeys::ButtonTextType getBypassKey() const { return bypassKey; }

    /** An unconnected node. */
    [[nodiscard]] ConfigKeys::StateColorType getNodeKey() const { return nodeKey; }

    /** A node carrying at least one cable. */
    [[nodiscard]] ConfigKeys::StateColorType getNodeConnectedKey() const { return nodeConnectedKey; }

    /** The outline a selected face draws. */
    [[nodiscard]] ConfigKeys::StateColorType getSelectionKey() const { return selectionKey; }

    /** The Visualizer fill. */
    [[nodiscard]] ConfigKeys::StateColorType getVisualizerBackgroundKey() const { return visualizerBackgroundKey; }

    /** The Visualizer trace. */
    [[nodiscard]] ConfigKeys::StateColorType getVisualizerTraceKey() const { return visualizerTraceKey; }

    /** The Visualizer grid and border. */
    [[nodiscard]] ConfigKeys::StateColorType getVisualizerGridKey() const { return visualizerGridKey; }

    /** The Visualizer text. */
    [[nodiscard]] ConfigKeys::StateColorType getVisualizerTextKey() const { return visualizerTextKey; }

    /** Every face width in pixels, at 100 % zoom. */
    [[nodiscard]] int getFaceWidth() const { return faceWidth; }

    /** Every face height in pixels, at 100 % zoom. */
    [[nodiscard]] int getFaceHeight() const { return faceHeight; }

    /** The Visualizer band height in pixels. */
    [[nodiscard]] int getVisualizerHeight() const { return visualizerHeight; }

    /** The height of the name under each face knob. */
    [[nodiscard]] int getKnobLabelHeight() const { return knobLabelHeight; }

    /** A node circle radius in pixels. */
    [[nodiscard]] int getNodeRadius() const { return nodeRadius; }

    /** The header width the bypass toggle takes. */
    [[nodiscard]] int getBypassWidth() const { return bypassWidth; }

    /** The selection outline stroke width. */
    [[nodiscard]] float getSelectionWidth() const { return selectionWidth; }

    /** Field-by-field equality, so a whole config can be compared in one expression. */
    bool operator==(const EffectFaceConfig&) const = default;

    /** Every field of this config by name, for the console, skins and the validator. */
    [[nodiscard]] static const FieldTable<EffectFaceConfig>& describeFields()
    {
        static const FieldTable<EffectFaceConfig> table {
            Fields::member("panelKey", &EffectFaceConfig::panelKey),
            Fields::member("knobKey", &EffectFaceConfig::knobKey),
            Fields::member("knobLabelKey", &EffectFaceConfig::knobLabelKey),
            Fields::member("bypassKey", &EffectFaceConfig::bypassKey),
            Fields::member("nodeKey", &EffectFaceConfig::nodeKey),
            Fields::member("nodeConnectedKey", &EffectFaceConfig::nodeConnectedKey),
            Fields::member("selectionKey", &EffectFaceConfig::selectionKey),
            Fields::member("visualizerBackgroundKey", &EffectFaceConfig::visualizerBackgroundKey),
            Fields::member("visualizerTraceKey", &EffectFaceConfig::visualizerTraceKey),
            Fields::member("visualizerGridKey", &EffectFaceConfig::visualizerGridKey),
            Fields::member("visualizerTextKey", &EffectFaceConfig::visualizerTextKey),
            Fields::member("faceWidth", &EffectFaceConfig::faceWidth, FieldBounds::nonNegative()),
            Fields::member("faceHeight", &EffectFaceConfig::faceHeight, FieldBounds::nonNegative()),
            Fields::member("visualizerHeight", &EffectFaceConfig::visualizerHeight, FieldBounds::nonNegative()),
            Fields::member("knobLabelHeight", &EffectFaceConfig::knobLabelHeight, FieldBounds::nonNegative()),
            Fields::member("nodeRadius", &EffectFaceConfig::nodeRadius, FieldBounds::nonNegative()),
            Fields::member("bypassWidth", &EffectFaceConfig::bypassWidth, FieldBounds::nonNegative()),
            Fields::member("selectionWidth", &EffectFaceConfig::selectionWidth, FieldBounds::nonNegative()),
        };

        return table;
    }

private:
    ConfigKeys::PanelType panelKey;
    ConfigKeys::KnobType knobKey;
    ConfigKeys::TextLabelStaticType knobLabelKey;
    ConfigKeys::ButtonTextType bypassKey;
    ConfigKeys::StateColorType nodeKey;
    ConfigKeys::StateColorType nodeConnectedKey;
    ConfigKeys::StateColorType selectionKey;
    ConfigKeys::StateColorType visualizerBackgroundKey;
    ConfigKeys::StateColorType visualizerTraceKey;
    ConfigKeys::StateColorType visualizerGridKey;
    ConfigKeys::StateColorType visualizerTextKey;
    int faceWidth;
    int faceHeight;
    int visualizerHeight;
    int knobLabelHeight;
    int nodeRadius;
    int bypassWidth;
    float selectionWidth;
};
