/*
  ==============================================================================

    LayoutParticipant.cpp

  ==============================================================================
*/

#include "LayoutParticipant.h"

#include "Core/Managers/GlobalScaleManager.h"
#include "Graphics/Configs/ConfigFactory.h"

#include <cmath>

//==============================================================================

std::optional<int> LayoutParticipant::getFixedWidth() const
{
    return std::nullopt;
}

std::optional<int> LayoutParticipant::getFixedHeight() const
{
    return std::nullopt;
}

std::optional<ConfigKeys::EdgeType> LayoutParticipant::getMarginKey() const
{
    return std::nullopt;
}

std::optional<ConfigKeys::EdgeType> LayoutParticipant::getPaddingKey() const
{
    return std::nullopt;
}

juce::Rectangle<int> LayoutParticipant::getBorderBounds() const
{
    return removeEdges(asComponent().getLocalBounds(), getMarginKey());
}

juce::Rectangle<int> LayoutParticipant::getContentBounds() const
{
    return removeEdges(getBorderBounds(), getPaddingKey());
}

float LayoutParticipant::resolveTextHeight(int maxTextHeight) const
{
    // Height alone, never the string's measured width. Fitting to width would size each instance
    // from its own content, so two fields sharing a config would render at different sizes as soon
    // as their values differed in length -- and a single field would resize mid-drag as its value
    // crossed 9 to 10, or gained a minus sign. Overflowing a narrow box is the accepted cost.
    return juce::jmin((float) maxTextHeight, (float) getContentBounds().getHeight());
}

int LayoutParticipant::getTotalMarginWidth() const
{
    return resolveEdges(getMarginKey()).getLeftAndRight();
}

int LayoutParticipant::getTotalMarginHeight() const
{
    return resolveEdges(getMarginKey()).getTopAndBottom();
}

int LayoutParticipant::getTotalPaddingWidth() const
{
    return resolveEdges(getPaddingKey()).getLeftAndRight();
}

int LayoutParticipant::getTotalPaddingHeight() const
{
    return resolveEdges(getPaddingKey()).getTopAndBottom();
}

juce::BorderSize<int> LayoutParticipant::resolveEdges(std::optional<ConfigKeys::EdgeType> key) const
{
    if (!key.has_value())
        return {};

    const EdgeConfig& edges = ConfigFactory::getInstance().getEdgeConfig(*key);

    // A transform this widget was given by its parent's layoutRow() already scales everything
    // painted inside it, edges included -- scaling here as well would square the step. Only the
    // untransformed case, which renders 1:1, has to scale its own edges. Reading isTransformed()
    // rather than re-deriving layoutRow's own fixed-axis branch means this stays correct whoever
    // applied the transform, and setTransform(identity) resets JUCE's stored transform to null, so
    // layoutRow clearing a step of 1.0 correctly reports as untransformed here.
    const float step = asComponent().isTransformed() ? 1.0f : GlobalScaleManager::getInstance().getScale();

    const auto scaled = [step](int edge) { return (int) std::round((float) edge * step); };

    return { scaled(edges.getTop()), scaled(edges.getLeft()),
             scaled(edges.getBottom()), scaled(edges.getRight()) };
}

juce::Rectangle<int> LayoutParticipant::removeEdges(juce::Rectangle<int> bounds,
                                                    std::optional<ConfigKeys::EdgeType> key) const
{
    const auto edges = resolveEdges(key);

    // Deliberately not BorderSize::subtractedFrom(), which does not clamp -- an inset wider than
    // its box would hand back a negative size rather than an empty rectangle.
    return { bounds.getX() + edges.getLeft(),
             bounds.getY() + edges.getTop(),
             juce::jmax(0, bounds.getWidth()  - edges.getLeftAndRight()),
             juce::jmax(0, bounds.getHeight() - edges.getTopAndBottom()) };
}
