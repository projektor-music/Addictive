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
    setScrollBarsShown(false, false, true, false);

    // juce::Viewport multiplies a wheel delta by 14 times its single-step size before scrolling, so
    // the authored pixels-per-unit is divided by that to land on the same travel the horizontal
    // sibling gets from multiplying by the number directly. Without the division the same authored
    // number would scroll this viewport fourteen times as far as that one.
    setSingleStepSizes(juce::roundToInt(config.getScrollAmount() / juceWheelStepFactor),
                       juce::roundToInt(config.getScrollAmount() / juceWheelStepFactor));

    addChildComponent(overlayBar);
    overlayBar.addListener(&overlayBarListener);
}

ViewportVerticalComponent::~ViewportVerticalComponent()
{
    overlayBar.removeListener(&overlayBarListener);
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

    content->setSize(getWidth(), contentHeightFor(getHeight(), minimumContentHeight));

    // resized() synced the bar against the content's old height, which may no longer need it.
    syncOverlayBar();
}

void ViewportVerticalComponent::resized()
{
    juce::Viewport::resized();
    syncOverlayBar();
}

void ViewportVerticalComponent::visibleAreaChanged(const juce::Rectangle<int>&)
{
    syncOverlayBar();

    if (onVisibleAreaChanged)
        onVisibleAreaChanged();
}

void ViewportVerticalComponent::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    // juce::Viewport compares the unclamped target with the view position, so a view that cannot
    // move still reports the wheel as used and nothing behind it ever sees it.
    if (getViewedComponent() != nullptr && getViewedComponent()->getHeight() > getHeight())
        useMouseWheelMoveIfNeeded(event, wheel);
    else
        juce::Component::mouseWheelMove(event, wheel);
}

void ViewportVerticalComponent::OverlayBarListener::scrollBarMoved(juce::ScrollBar*, const double newRangeStart)
{
    owner.setViewPosition(owner.getViewPositionX(), juce::roundToInt(newRangeStart));
}

void ViewportVerticalComponent::syncOverlayBar()
{
    const auto* content = getViewedComponent();

    if (content == nullptr)
    {
        overlayBar.setVisible(false);
        return;
    }

    const auto contentHeight = content->getHeight();

    overlayBar.setRangeLimits(0.0, contentHeight, juce::dontSendNotification);
    overlayBar.setCurrentRange(getViewPositionY(), getViewHeight(), juce::dontSendNotification);
    overlayBar.setBounds(getWidth() - getScrollBarThickness(), 0, getScrollBarThickness(), getHeight());
    overlayBar.setVisible(contentHeight > getViewHeight());
    overlayBar.toFront(false);
}
