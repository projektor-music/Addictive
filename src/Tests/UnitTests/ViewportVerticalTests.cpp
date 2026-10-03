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
    to the viewport's full width while it scrolls, and that no horizontal bar is ever shown.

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

        beginTest("the viewed component keeps the full width while it scrolls");
        {
            // Content taller than the viewport, so it scrolls; the bar floats over the content, so
            // nothing takes width away and the content does not jump when scrolling starts.
            ViewportVerticalComponent viewport(ConfigKeys::TabAreaViewportVertical);
            viewport.setBounds(0, 0, 200, 100);

            auto content = std::make_unique<juce::Component>();
            auto* contentPtr = content.get();
            viewport.setViewedComponent(content.release(), true);

            viewport.layOutContent(floorHeight);

            expectEquals(contentPtr->getWidth(), viewport.getWidth());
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

        beginTest("the overlay bar hides when the content fits after a shrink");
        {
            // The reported bug: the viewport resized first and saw the old, taller content, and
            // nothing re-checked the bar once the content shrank to fit.
            ViewportVerticalComponent viewport(ConfigKeys::TabAreaViewportVertical);
            viewport.setViewedComponent(new juce::Component(), true);

            viewport.setBounds(0, 0, 200, 600);
            viewport.layOutContent(400);

            viewport.setBounds(0, 0, 200, 500);
            viewport.layOutContent(400);

            expect(! viewport.isOverlayBarShown());
        }
    }
};

static ViewportVerticalTests viewportVerticalTests;
