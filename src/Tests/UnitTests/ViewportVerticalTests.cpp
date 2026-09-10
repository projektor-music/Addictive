/*
  ==============================================================================

    ViewportVerticalTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/Viewport/ViewportVerticalComponent.h"

//==============================================================================
/**
    The one rule a vertical viewport adds to juce::Viewport: content fills the space, but never
    renders below a floor -- below that the viewport scrolls instead of compressing.

    The height rule is swept rather than sampled, because a rule checked at two hand-picked heights
    is a rule half tested and an off-by-one at the boundary survives it.

    The two posed cases exist for what a pure static cannot see: that the viewed component is sized
    to the visible width rather than the viewport's own, and that only the vertical bar is ever shown.

    Not covered: whether scrolling the tab area feels right -- that is feel, and only the developer
    can judge it.
*/
class ViewportVerticalTests  : public juce::UnitTest
{
public:
    ViewportVerticalTests() : juce::UnitTest("ViewportVerticalComponent", "Graphics") {}

    void runTest() override
    {
        // The generate tab's floor, the number this component was built for.
        constexpr int floorHeight = 223;

        beginTest("content fills the viewport when there is room");
        {
            expectEquals(ViewportVerticalComponent::contentHeightFor(400, floorHeight), 400);
        }

        beginTest("content stops at the floor");
        {
            expectEquals(ViewportVerticalComponent::contentHeightFor(100, floorHeight), floorHeight);
        }

        beginTest("the floor is inclusive");
        {
            expectEquals(ViewportVerticalComponent::contentHeightFor(floorHeight, floorHeight), floorHeight);
        }

        beginTest("swept across heights, content is never below the floor and never below the viewport");
        {
            bool everBelowFloor = false;
            bool everBelowViewport = false;

            for (int height = 0; height <= 1000; ++height)
            {
                const auto content = ViewportVerticalComponent::contentHeightFor(height, floorHeight);
                everBelowFloor    = everBelowFloor    || content < floorHeight;
                everBelowViewport = everBelowViewport || content < height;
            }

            expect(! everBelowFloor);
            expect(! everBelowViewport);
        }

        beginTest("layOutContent does nothing without a viewed component");
        {
            ViewportVerticalComponent viewport(ConfigKeys::TabAreaViewportVertical);
            viewport.setBounds(0, 0, 200, 100);
            viewport.layOutContent(floorHeight);

            expect(viewport.getViewedComponent() == nullptr);
        }

        beginTest("the viewed component is sized to the visible width");
        {
            // Content taller than the viewport, so the vertical bar shows and takes width out of the
            // visible area. Sizing to the viewport's own width would put the content's right edge
            // under the bar.
            ViewportVerticalComponent viewport(ConfigKeys::TabAreaViewportVertical);
            viewport.setBounds(0, 0, 200, 100);

            auto content = std::make_unique<juce::Component>();
            auto* contentPtr = content.get();
            viewport.setViewedComponent(content.release(), true);

            viewport.layOutContent(floorHeight);

            expect(viewport.isVerticalScrollBarShown());
            expectEquals(contentPtr->getWidth(), viewport.getMaximumVisibleWidth());
            expect(contentPtr->getWidth() < viewport.getWidth());
            expectEquals(contentPtr->getHeight(), floorHeight);
        }

        beginTest("only the vertical scrollbar is shown");
        {
            ViewportVerticalComponent viewport(ConfigKeys::TabAreaViewportVertical);
            viewport.setBounds(0, 0, 200, 400);

            auto content = std::make_unique<juce::Component>();
            content->setSize(2000, 100);
            viewport.setViewedComponent(content.release(), true);

            expect(! viewport.isHorizontalScrollBarShown());
        }
    }
};

static ViewportVerticalTests viewportVerticalTests;
