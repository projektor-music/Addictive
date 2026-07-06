#include <JuceHeader.h>

#include "Graphics/Components/BaseComponent.h"

//==============================================================================
namespace
{
    class TestRowComponent  : public BaseComponent
    {
    public:
        explicit TestRowComponent(bool resizableValue) : resizable(resizableValue) {}

        [[nodiscard]] bool isResizable() const override { return resizable; }

    private:
        bool resizable;
    };
}

class BaseComponentLayoutRowTests  : public juce::UnitTest
{
public:
    BaseComponentLayoutRowTests() : juce::UnitTest("BaseComponent::layoutRow", "Graphics") {}

    void runTest() override
    {
        beginTest("a non-resizable middle child keeps its exact size and stays centered while "
                   "resizable siblings split the remaining space evenly, both initially and after "
                   "the container is resized");
        {
            TestRowComponent left(true);
            TestRowComponent middle(false);
            TestRowComponent right(true);

            // Establishes the middle child's frozen size at 100x50 -- getFixedWidth()/getFixedHeight()
            // memoize whatever size a component is first observed at, so this has to happen before
            // the first layoutRow() call.
            middle.setBounds(0, 0, 100, 50);

            const std::vector<BaseComponent*> children { &left, &middle, &right };

            // Initial layout: container is 300x50 wide, so each resizable sibling gets (300-100)/2 = 100 --
            // matching the "1/3 each" starting point from the design discussion.
            left.layoutRow(children, { 0, 0, 300, 50 });

            expectEquals(middle.getWidth(), 100, "middle's width should equal its frozen size");
            expectEquals(left.getWidth(), 100, "left should get half of the 200px left after the fixed middle");
            expectEquals(right.getWidth(), 100, "right should get half of the 200px left after the fixed middle");
            expectEquals(left.getX(), 0);
            expectEquals(middle.getX(), 100);
            expectEquals(right.getX(), 200);

            // Resize the container to twice its width, with a taller cross-axis extent too.
            left.layoutRow(children, { 0, 0, 600, 80 });

            expectEquals(middle.getWidth(), 100, "middle's width must stay frozen after the container resizes");
            expectEquals(middle.getHeight(), 50, "middle's height must stay frozen after the container resizes");
            expectEquals(left.getWidth(), 250, "left should absorb half of the 500px left after the still-fixed middle");
            expectEquals(right.getWidth(), 250, "right should absorb half of the 500px left after the still-fixed middle");
            expectEquals(left.getHeight(), 80, "a resizable child should stretch to fill the cross axis");
            expectEquals(right.getHeight(), 80, "a resizable child should stretch to fill the cross axis");
            expectEquals(middle.getY(), 15, "middle should be centered on the cross axis: (80 - 50) / 2 == 15");

            expectEquals(left.getX(), 0);
            expectEquals(middle.getX(), 250);
            expectEquals(right.getX(), 350);
        }
    }
};

static BaseComponentLayoutRowTests baseComponentLayoutRowTests;
