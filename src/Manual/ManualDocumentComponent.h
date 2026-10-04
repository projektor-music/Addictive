/*
  ==============================================================================

    ManualDocumentComponent.h
    Created: 4 Oct 2026 10:34:37pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Manual/ManualConfig.h"
#include "Manual/ManualLibrary.h"

//==============================================================================

/**
    Draws manual blocks top to bottom at whatever width it is given; its height comes from getHeightForWidth().

    Message thread only.
*/
class ManualDocumentComponent  : public BaseComponent
{
public:
    /** Resolves `key`'s config; `library` supplies images and must outlive this. */
    ManualDocumentComponent(ConfigKeys::ManualType key, const ManualLibrary& library);

    /** Replaces what is shown and re-lays out at the current width. */
    void setBlocks(std::vector<ManualBlock> blocksToShow);

    /** Lays the blocks out at `width` and returns the height they need, padding included. */
    [[nodiscard]] int getHeightForWidth(int width);

    /** The top of the heading carrying `anchor`, in this component's coordinates, from the last layout. */
    [[nodiscard]] std::optional<int> getAnchorY(const juce::String& anchor) const;

    /** Fired with the target anchor when a link is clicked. */
    std::function<void(const juce::String& anchor)> onLinkClicked;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    /** One thing paint() draws, in this component's coordinates. */
    struct Piece
    {
        enum class Kind { Text, Fill, Line, Image };

        Kind kind = Kind::Text;
        juce::Rectangle<float> area;

        // Text only.
        juce::TextLayout layout;

        // Image only.
        juce::Image image;

        // Fill and Line only.
        ConfigKeys::StateColorType colourKey = ConfigKeys::Manual_Text;
    };

    /** A clickable link's area and target. */
    struct LinkArea
    {
        juce::Rectangle<float> area;
        juce::String anchor;
    };

    /** Rebuilds `pieces`, `links` and `anchorYs` for `width`; a no-op when already laid out at it. */
    void layOut(int width);

    /** `spans` as one attributed string in `baseFont` at `height`, links in the link colour. */
    [[nodiscard]] juce::AttributedString attributedFor(const std::vector<ManualSpan>& spans,
                                                       FontManager::Type baseFont, float height,
                                                       ConfigKeys::StateColorType colourKey) const;

    /** The link areas of a laid-out text piece at `origin`, matched by character range. */
    void collectLinks(const juce::TextLayout& layout, juce::Point<float> origin,
                      const std::vector<ManualSpan>& spans);

    /** The link under `position`, or nullptr. */
    [[nodiscard]] const LinkArea* linkAt(juce::Point<float> position) const;

    const ManualConfig& config;
    const ManualLibrary& library;

    std::vector<ManualBlock> blocks;
    std::vector<Piece> pieces;
    std::vector<LinkArea> links;
    std::map<juce::String, int> anchorYs;

    int laidOutWidth = -1;
    int laidOutHeight = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ManualDocumentComponent)
};
