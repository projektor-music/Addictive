/*
  ==============================================================================

    ViewportHorizontalConfig.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <optional>

//==============================================================================

/**
    Style/behaviour data for a ViewportHorizontalComponent.

    The viewport has no colour styling of its own -- scroll feel and the per-axis fixed size are all
    it carries.
*/
class ViewportHorizontalConfig
{
public:
    /**
        @param scrollAmount Pixels travelled per unit of mouse-wheel movement.
        @param fixedWidth  Pixel width the viewport keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight Pixel height, same rule as fixedWidth.
    */
    explicit ViewportHorizontalConfig(float scrollAmount,
                                     std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt)
        : scrollAmount(scrollAmount), fixedWidth(fixedWidth), fixedHeight(fixedHeight)
    {
    }

    [[nodiscard]] float getScrollAmount()             const { return scrollAmount; }
    [[nodiscard]] std::optional<int> getFixedWidth()  const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight() const { return fixedHeight; }

private:
    float scrollAmount;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
};
