/*
  ==============================================================================

    ManualTooltipComponent.h
    Created: 4 Oct 2026 11:02:55pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Viewport/ViewportVerticalComponent.h"
#include "Manual/ManualDocumentComponent.h"
#include "Manual/ManualLibrary.h"

//==============================================================================

/**
    One manual entry beside the element it explains: a scrolling document over an "Open in Manual" button.

    Message thread only.
*/
class ManualTooltipComponent  : public BaseComponent
{
public:
    /** Builds the document from `blocks`; `library` supplies images and must outlive this. */
    ManualTooltipComponent(ConfigKeys::ManualType key, const ManualLibrary& library, std::vector<ManualBlock> blocks);

    /** The height that shows everything, capped at the config's tooltipMaxHeight. */
    [[nodiscard]] int getPreferredHeight();

    /** Fired when the "Open in Manual" button is pressed. */
    std::function<void()> onOpenInManual;

    /** Fired with the target when a link inside the entry is clicked. */
    std::function<void(const juce::String& anchor)> onLinkClicked;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /**
        Where a `size` tooltip goes beside `anchorArea` inside `container`: right of it, else left,
        else below, else above, `gap` away, then shifted to fit inside `container`.
    */
    [[nodiscard]] static juce::Rectangle<int> placeBeside(juce::Rectangle<int> anchorArea, juce::Rectangle<int> size,
                                                          juce::Rectangle<int> container, int gap);

private:
    /** The outline's width rounded up to whole pixels, which is what the content is inset by. */
    [[nodiscard]] int outlineInset() const;

    const ManualConfig& config;
    std::unique_ptr<ViewportVerticalComponent> viewport;
    std::unique_ptr<ManualDocumentComponent> document;
    std::unique_ptr<ButtonTextComponent> openButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ManualTooltipComponent)
};
