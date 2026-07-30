/*
  ==============================================================================

    ButtonIconComponent.h
    Created: 1 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/ButtonIconConfig.h"

#include "Graphics/Components/BaseInteractiveComponent.h"

//==============================================================================
/**
    A clickable button whose face is a single icon glyph.

    Icons are text, not images: they are glyphs in an icon typeface, so they inherit the same colour
    roles and sizing machinery as any label and need no separate asset pipeline. That is the whole
    reason this is a sibling of the text button rather than a different kind of thing.

    Click handling and hover/press colouring come from the interactive base -- assign its onClick.
*/
class ButtonIconComponent  : public BaseInteractiveComponent
{
public:
    /**
        Resolves `key`'s style config and takes `icon` as this instance's glyph.

        `icon` is a single glyph from the icon typeface's private-use-area codepoints -- built with
        juce::String::charToString on a codepoint, not typed as literal text. It is a juce::String
        rather than a narrow std::string precisely because those codepoints are outside ASCII.

        Holds the config by reference for this object's lifetime. Throws if `key` was never
        registered.
    */
    ButtonIconComponent(ConfigKeys::ButtonIconType key, const juce::String& icon);

    ~ButtonIconComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Forwards the config's margin key, so the button paints inside it rather than edge-to-edge. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const override { return config.getMarginKey(); }

private:
    const ButtonIconConfig& config;
    juce::String icon;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ButtonIconComponent)
};
