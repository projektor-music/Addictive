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

    The viewport has no colour styling of its own; this config currently carries only the
    per-axis fixed size.

    @param fixedWidth  Pixel width the viewport keeps on that axis, or std::nullopt if that axis flexes.
    @param fixedHeight Pixel height, same rule as fixedWidth.
*/
class ViewportHorizontalConfig
{
public:
    /**
        @param fixedWidth  Pixel width the viewport keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight Pixel height, same rule as fixedWidth.
    */
    explicit ViewportHorizontalConfig(std::optional<int> fixedWidth = std::nullopt, std::optional<int> fixedHeight = std::nullopt)
        : fixedWidth(fixedWidth), fixedHeight(fixedHeight)
    {
    }

    [[nodiscard]] std::optional<int> getFixedWidth()  const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight() const { return fixedHeight; }

private:
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
};
