/*
  ==============================================================================

    ViewportVerticalComponent.cpp
    Created: 10 Sep 2026 8:06:18pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ViewportVerticalComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    // juce::Viewport::useMouseWheelMoveIfNeeded scales a wheel delta by 14 * singleStep; named here
    // so the constructor's division is traceable to the JUCE source it compensates for.
    constexpr float juceWheelStepFactor = 14.0f;
}

ViewportVerticalComponent::ViewportVerticalComponent(ConfigKeys::ViewportVerticalType key)
    : config(ConfigFactory::getInstance().getViewportVerticalConfig(key))
{
    setScrollBarsShown(true, false);

    // juce::Viewport multiplies a wheel delta by 14 times its single-step size before scrolling, so
    // the authored pixels-per-unit is divided by that to land on the same travel the horizontal
    // sibling gets from multiplying by the number directly. Without the division the same authored
    // number would scroll this viewport fourteen times as far as that one.
    setSingleStepSizes(juce::roundToInt(config.getScrollAmount() / juceWheelStepFactor),
                       juce::roundToInt(config.getScrollAmount() / juceWheelStepFactor));
}

int ViewportVerticalComponent::contentHeightFor(const int viewportHeight,
                                                const int minimumContentHeight) noexcept
{
    // jmax, not a branch on "does it fit": at exactly the floor the two are equal and either answer
    // is the same, and expressing it as a maximum makes it obvious that content never compresses.
    return juce::jmax(viewportHeight, minimumContentHeight);
}

void ViewportVerticalComponent::layOutContent(const int minimumContentHeight)
{
    auto* content = getViewedComponent();

    if (content == nullptr)
        return;

    const auto height = contentHeightFor(getMaximumVisibleHeight(), minimumContentHeight);

    // Height first and alone, then width: whether the vertical bar is needed follows from the
    // height, and the bar's presence is what takes width out of the visible area. Setting both at
    // once reads a width from before the bar appeared and leaves the content's right edge under it.
    content->setSize(content->getWidth(), height);

    // getMaximumVisibleWidth() rather than getWidth(), so the content stops where the bar starts.
    content->setSize(getMaximumVisibleWidth(), height);
}
