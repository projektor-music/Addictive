/*
  ==============================================================================

    TextLabelStaticComponent.h
    Created: 28 Jun 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/TextLabelStaticConfig.h"

#include "Graphics/Components/BaseComponent.h"

//==============================================================================
/**
    A non-interactive text label -- a field descriptor, a caption, a fixed heading.

    The split between its two constructor arguments is the pattern every config-driven component
    follows: style is shared and comes from the config key, while the text is per-instance content
    and is passed in. That is what lets one config style every label of a given kind.

    Non-interactive in the strict sense: it has no hover or press state, so it derives the plain
    base rather than the interactive one.
*/
class TextLabelStaticComponent  : public BaseComponent
{
public:
    /**
        Resolves `key`'s style config and takes `text` as this instance's content.

        Holds the config by reference for this object's lifetime, so a later style edit is picked
        up. Throws if `key` was never registered.
    */
    TextLabelStaticComponent(ConfigKeys::TextLabelStaticType key, juce::String text);

    /** Replaces the displayed text and repaints. Styling is unaffected. */
    void setText(const juce::String& newText);

    /** The text currently displayed. */
    [[nodiscard]] juce::String getText() const { return text; }

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Forwards the config's margin key, so the label's text sits inside it rather than edge-to-edge. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const override { return config.getMarginKey(); }

private:
    const TextLabelStaticConfig& config;
    juce::String text;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextLabelStaticComponent)
};
