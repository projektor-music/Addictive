#include <JuceHeader.h>

#include "Graphics/Components/BaseComponent.h"

//==============================================================================
namespace
{
    // Per-axis fixed size directly settable, mirroring the config-driven std::optional<int>
    // contract every real component now forwards from its own config (resizes plan §4.2).
    class TestRowComponent  : public BaseComponent
    {
    public:
        TestRowComponent(std::optional<int> fixedWidthValue, std::optional<int> fixedHeightValue)
            : fixedWidthValue(fixedWidthValue), fixedHeightValue(fixedHeightValue) {}

        [[nodiscard]] std::optional<int> getFixedWidth() const override { return fixedWidthValue; }
        [[nodiscard]] std::optional<int> getFixedHeight() const override { return fixedHeightValue; }

    private:
        std::optional<int> fixedWidthValue;
        std::optional<int> fixedHeightValue;
    };
}

class BaseComponentLayoutRowTests  : public juce::UnitTest
{
public:
    BaseComponentLayoutRowTests() : juce::UnitTest("BaseComponent::layoutRow", "Graphics") {}

    void runTest() override
    {
        beginTest("isResizable() is derived, non-virtual: true iff both axes flex");
        {
            TestRowComponent bothFlex(std::nullopt, std::nullopt);
            TestRowComponent fixedWidthOnly(100, std::nullopt);
            TestRowComponent fixedHeightOnly(std::nullopt, 50);
            TestRowComponent bothFixed(100, 50);

            expect(bothFlex.isResizable());
            expect(!fixedWidthOnly.isResizable());
            expect(!fixedHeightOnly.isResizable());
            expect(!bothFixed.isResizable());
        }

        beginTest("flex main / flex cross: even split, cross axis stretched, both initially and after resize");
        {
            TestRowComponent left(std::nullopt, std::nullopt);
            TestRowComponent middle(std::nullopt, std::nullopt);
            TestRowComponent right(std::nullopt, std::nullopt);
            const std::vector<BaseComponent*> children { &left, &middle, &right };

            left.layoutRow(children, { 0, 0, 300, 50 });
            expectEquals(left.getWidth(), 100);
            expectEquals(middle.getWidth(), 100);
            expectEquals(right.getWidth(), 100);
            expectEquals(middle.getHeight(), 50, "a flex cross axis stretches to fill the container");
            expectEquals(left.getX(), 0);
            expectEquals(middle.getX(), 100);
            expectEquals(right.getX(), 200);

            left.layoutRow(children, { 0, 0, 600, 80 });
            expectEquals(left.getWidth(), 200);
            expectEquals(middle.getWidth(), 200);
            expectEquals(right.getWidth(), 200);
            expectEquals(middle.getHeight(), 80);
        }

        beginTest("fixed main / flex cross: frozen main-axis size, cross axis stretches to fill regardless");
        {
            TestRowComponent left(std::nullopt, std::nullopt);
            TestRowComponent middle(100, std::nullopt);   // fixed width, flex height
            TestRowComponent right(std::nullopt, std::nullopt);
            const std::vector<BaseComponent*> children { &left, &middle, &right };

            left.layoutRow(children, { 0, 0, 300, 50 });
            expectEquals(middle.getWidth(), 100, "main axis stays frozen at its fixed size");
            expectEquals(middle.getHeight(), 50, "cross axis stretches to fill the container");
            expectEquals(middle.getY(), 0, "a stretched cross axis starts at 0 regardless of alignment");
            expectEquals(left.getWidth(), 100);
            expectEquals(right.getWidth(), 100);

            left.layoutRow(children, { 0, 0, 300, 90 });
            expectEquals(middle.getWidth(), 100, "main axis must stay frozen after the container resizes");
            expectEquals(middle.getHeight(), 90, "cross axis re-stretches to the new container height");
        }

        beginTest("flex main / fixed cross: shares main-axis space, cross axis frozen and aligned per fixedChildAlignment");
        {
            TestRowComponent left(std::nullopt, std::nullopt);
            TestRowComponent middle(std::nullopt, 30);   // flex width, fixed height
            TestRowComponent right(std::nullopt, std::nullopt);
            const std::vector<BaseComponent*> children { &left, &middle, &right };

            // Default alignment (flexStart): the fixed cross axis anchors to the top.
            left.layoutRow(children, { 0, 0, 300, 80 });
            expectEquals(middle.getHeight(), 30, "cross axis stays frozen at its fixed size");
            expectEquals(middle.getY(), 0, "default fixedChildAlignment is flexStart -- anchors to the top");
            expectEquals(middle.getWidth(), 100, "main axis still gets an even 1/3 share of the row");

            // Explicit alignment, to confirm the parameter is actually forwarded to FlexBox.
            left.layoutRow(children, { 0, 0, 300, 80 }, juce::FlexBox::Direction::row,
                           juce::FlexItem::AlignSelf::center);
            expectEquals(middle.getY(), 25, "center alignment: (80 - 30) / 2 == 25");
        }

        beginTest("fixed main / fixed cross: frozen on both axes, cross axis aligned per fixedChildAlignment, both "
                   "initially and after the container is resized");
        {
            TestRowComponent left(std::nullopt, std::nullopt);
            TestRowComponent middle(100, 50);
            TestRowComponent right(std::nullopt, std::nullopt);
            const std::vector<BaseComponent*> children { &left, &middle, &right };

            left.layoutRow(children, { 0, 0, 300, 50 });
            expectEquals(middle.getWidth(), 100);
            expectEquals(left.getWidth(), 100);
            expectEquals(right.getWidth(), 100);
            expectEquals(left.getX(), 0);
            expectEquals(middle.getX(), 100);
            expectEquals(right.getX(), 200);

            left.layoutRow(children, { 0, 0, 600, 80 });
            expectEquals(middle.getWidth(), 100, "middle's width must stay frozen after the container resizes");
            expectEquals(middle.getHeight(), 50, "middle's height must stay frozen after the container resizes");
            expectEquals(left.getWidth(), 250, "left should absorb half of the 500px left after the still-fixed middle");
            expectEquals(right.getWidth(), 250, "right should absorb half of the 500px left after the still-fixed middle");
            expectEquals(left.getHeight(), 80, "a flex cross axis stretches to fill");
            expectEquals(right.getHeight(), 80, "a flex cross axis stretches to fill");
            expectEquals(middle.getY(), 0, "default fixedChildAlignment is flexStart (replacing the old center default)");

            expectEquals(left.getX(), 0);
            expectEquals(middle.getX(), 250);
            expectEquals(right.getX(), 350);
        }
    }
};

static BaseComponentLayoutRowTests baseComponentLayoutRowTests;
