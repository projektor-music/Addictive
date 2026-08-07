/*
  ==============================================================================

    BaseComponentInsetTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/Shared/EdgeConfig.h"
#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Util/Constants.h"

//==============================================================================
namespace
{
    /**
        A component whose margin/padding keys are set directly at construction rather than forwarded
        from a config.

        It mirrors the std::optional<ConfigKeys::EdgeType> contract every real component forwards,
        which is what lets these tests cover the key/no-key combinations without any component
        needing to have been converted to the box model yet.
    */
    class TestInsetComponent  : public BaseComponent
    {
    public:
        /** std::nullopt on a band means no inset for that band, exactly as in a real component. */
        TestInsetComponent(std::optional<ConfigKeys::EdgeType> marginKeyValue,
                           std::optional<ConfigKeys::EdgeType> paddingKeyValue)
            : marginKeyValue(marginKeyValue), paddingKeyValue(paddingKeyValue) {}

        [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return marginKeyValue; }
        [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return paddingKeyValue; }

    private:
        std::optional<ConfigKeys::EdgeType> marginKeyValue;
        std::optional<ConfigKeys::EdgeType> paddingKeyValue;
    };

    // Two distinct EdgeType keys, borrowed as test slots -- the second stands in for a padding band
    // despite its production name, because the enum holds exactly two keys today and these tests
    // need to prove the two bands resolve independently. Both carry real authored values that the
    // preset browser reads, so runTest() saves and restores them around the whole run.
    constexpr auto marginSlot  = ConfigKeys::PresetBrowserButtonIcon_Margin;
    constexpr auto paddingSlot = ConfigKeys::PresetBrowserMenuDropdown_Margin;

    // width/1300 == 0.55, which snaps down to exactly 0.5. Chosen because 0.5 is exactly
    // representable in IEEE754 float, so every edge * step below is exact rather than a rounding
    // artifact -- the same reasoning BaseComponentLayoutRowTests uses for this constant.
    constexpr int editorWidthForStep0_5 = 715;
}

/**
    Covers EdgeConfig's four constructor arities and BaseComponent's getBorderBounds()/
    getContentBounds() box-model helpers.

    The arity group pins down the shorthand expansion, above all that the two-argument form is
    horizontal-then-vertical -- the one deliberate divergence from CSS, and the single thing in this
    system most likely to be silently transposed by a CSS reflex, since no compiler or screenshot
    catches a swapped pair.

    The helper group covers band composition and, most importantly, the scaling condition: an
    untransformed component scales its own edges by the global step, while a transformed one must
    not, because the transform it already carries cascades to everything painted inside it. Getting
    that backwards squares the step, and only at non-1.0 scales -- which idle screenshots taken at
    the reference size would never surface. That pair of cases is the real regression guard here.

    Drives both the global scale singleton and ConfigFactory, so cases would not be independent
    unless each reset the scale -- which they do.
*/
class BaseComponentInsetTests  : public juce::UnitTest
{
public:
    BaseComponentInsetTests() : juce::UnitTest("BaseComponent insets", "Graphics") {}

    void runTest() override
    {
        auto& factory = ConfigFactory::getInstance();

        // Both keys carry real authored values that the preset browser now reads, so every case
        // below overwrites them and this restores the originals afterwards -- the same reason
        // ConfigFactoryTests restores: ConfigFactory is a process-wide singleton, so a value left
        // flipped would leak into whatever runs next.
        const auto originalMargin  = factory.getEdgeConfig(marginSlot);
        const auto originalPadding = factory.getEdgeConfig(paddingSlot);

        beginTest("EdgeConfig: the no-argument form is zero on all four edges");
        {
            const EdgeConfig edges;
            expectEquals(edges.getTop(), 0);
            expectEquals(edges.getRight(), 0);
            expectEquals(edges.getBottom(), 0);
            expectEquals(edges.getLeft(), 0);
        }

        beginTest("EdgeConfig: the one-argument form applies the same value to all four edges");
        {
            const EdgeConfig edges(7);
            expectEquals(edges.getTop(), 7);
            expectEquals(edges.getRight(), 7);
            expectEquals(edges.getBottom(), 7);
            expectEquals(edges.getLeft(), 7);
        }

        beginTest("EdgeConfig: the two-argument form is horizontal-then-vertical, diverging from CSS");
        {
            const EdgeConfig edges(3, 9);
            expectEquals(edges.getLeft(), 3, "the FIRST argument is horizontal -- left");
            expectEquals(edges.getRight(), 3, "the FIRST argument is horizontal -- right");
            expectEquals(edges.getTop(), 9, "the SECOND argument is vertical -- top");
            expectEquals(edges.getBottom(), 9, "the SECOND argument is vertical -- bottom");
        }

        beginTest("EdgeConfig: the four-argument form is clockwise from the top, matching CSS");
        {
            const EdgeConfig edges(1, 2, 3, 4);
            expectEquals(edges.getTop(), 1);
            expectEquals(edges.getRight(), 2);
            expectEquals(edges.getBottom(), 3);
            expectEquals(edges.getLeft(), 4);
        }

        beginTest("no keys: both helpers hand back the component's own bounds untouched");
        {
            TestInsetComponent component(std::nullopt, std::nullopt);
            component.setBounds(0, 0, 100, 40);

            expect(component.getBorderBounds() == component.getLocalBounds(),
                   "no margin key means no inset at all");
            expect(component.getContentBounds() == component.getLocalBounds(),
                   "no padding key either -- content is the whole box");
        }

        beginTest("margin only: the border box is inset, and the content box matches it");
        {
            factory.setEdgeConfig(marginSlot, EdgeConfig(1, 2, 3, 4));
            TestInsetComponent component(marginSlot, std::nullopt);
            component.setBounds(0, 0, 100, 40);

            const auto border = component.getBorderBounds();
            expectEquals(border.getY(), 1, "the top edge shifts the origin down");
            expectEquals(border.getX(), 4, "the left edge shifts the origin right");
            expectEquals(border.getWidth(), 94, "100 - left 4 - right 2");
            expectEquals(border.getHeight(), 36, "40 - top 1 - bottom 3");
            expect(component.getContentBounds() == border, "no padding key -- the content box IS the border box");
        }

        beginTest("padding only: the border box is the whole component, and only the content box is inset");
        {
            factory.setEdgeConfig(paddingSlot, EdgeConfig(5));
            TestInsetComponent component(std::nullopt, paddingSlot);
            component.setBounds(0, 0, 100, 40);

            expect(component.getBorderBounds() == component.getLocalBounds(),
                   "padding sits INSIDE the border, so it must not move the border box");

            const auto content = component.getContentBounds();
            expectEquals(content.getX(), 5);
            expectEquals(content.getY(), 5);
            expectEquals(content.getWidth(), 90);
            expectEquals(content.getHeight(), 30);
        }

        beginTest("both bands compose in order: margin outside the border, padding inside it");
        {
            factory.setEdgeConfig(marginSlot, EdgeConfig(2));
            factory.setEdgeConfig(paddingSlot, EdgeConfig(3));
            TestInsetComponent component(marginSlot, paddingSlot);
            component.setBounds(0, 0, 100, 40);

            const auto border = component.getBorderBounds();
            expectEquals(border.getX(), 2, "the border box removes the margin only");
            expectEquals(border.getWidth(), 96);

            const auto content = component.getContentBounds();
            expectEquals(content.getX(), 5, "margin 2 then padding 3, accumulated");
            expectEquals(content.getWidth(), 90, "100 - (2 + 3) from each side");
            expectEquals(content.getHeight(), 30, "40 - (2 + 3) from each side");
        }

        beginTest("an UNtransformed component scales its own edges by the global step");
        {
            GlobalScaleManager::getInstance().updateFromEditorSize(editorWidthForStep0_5, Constants::height);
            factory.setEdgeConfig(marginSlot, EdgeConfig(8));

            TestInsetComponent component(marginSlot, std::nullopt);
            component.setBounds(0, 0, 100, 40);

            expect(!component.isTransformed(), "precondition: nothing has transformed this component");

            const auto border = component.getBorderBounds();
            expectEquals(border.getX(), 4, "8 * 0.5 == 4 -- edges must shrink with the interface");
            expectEquals(border.getWidth(), 92, "100 - 4 - 4");

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }

        beginTest("a TRANSFORMED component leaves its edges alone -- the cascading transform already scales them");
        {
            GlobalScaleManager::getInstance().updateFromEditorSize(editorWidthForStep0_5, Constants::height);
            factory.setEdgeConfig(marginSlot, EdgeConfig(8));

            TestInsetComponent component(marginSlot, std::nullopt);
            component.setBounds(0, 0, 100, 40);
            component.setTransform(juce::AffineTransform::scale(0.5f));

            expect(component.isTransformed(), "precondition: this component carries its own transform");

            const auto border = component.getBorderBounds();
            expectEquals(border.getX(), 8, "the authored 8 stays 8 -- scaling here too would SQUARE the step");
            expectEquals(border.getWidth(), 84, "100 - 8 - 8");

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }

        beginTest("an identity transform is stored as no transform at all, so a cleared step reports untransformed");
        {
            // This asserts a JUCE behaviour rather than one of ours, deliberately: setTransform()
            // with an identity resets the stored transform to null instead of storing an identity,
            // and that is the whole reason isTransformed() is a safe condition to branch on. If a
            // future JUCE update changed it, every edge on a component layoutRow() had cleared back
            // to a step of 1.0 would silently stop scaling -- so this is the guard for that.
            TestInsetComponent component(std::nullopt, std::nullopt);

            component.setTransform(juce::AffineTransform::scale(0.5f));
            expect(component.isTransformed(), "a real scale is stored");

            component.setTransform(juce::AffineTransform());
            expect(!component.isTransformed(), "clearing back to identity must report as untransformed");
        }

        beginTest("insets larger than their box clamp to an empty rectangle, never a negative one");
        {
            factory.setEdgeConfig(marginSlot, EdgeConfig(50));
            TestInsetComponent component(marginSlot, std::nullopt);
            component.setBounds(0, 0, 40, 20);

            const auto border = component.getBorderBounds();
            expectEquals(border.getWidth(), 0, "40 - 50 - 50 clamps to 0 rather than going negative");
            expectEquals(border.getHeight(), 0, "20 - 50 - 50 clamps to 0 rather than going negative");
            expect(border.isEmpty());
        }

        beginTest("textHeight is a maximum: a box that can hold it renders it unchanged");
        {
            factory.setEdgeConfig(marginSlot, EdgeConfig(2));
            TestInsetComponent component(marginSlot, std::nullopt);
            component.setBounds(0, 0, 100, 40);

            // Content box is 40 - 2 - 2 = 36 tall, comfortably over the 18 asked for.
            expectEquals(component.resolveTextHeight(18), 18.0f,
                         "a box taller than the authored maximum must not shrink the text");
        }

        beginTest("textHeight is a maximum: a box too short caps it to the content box's height");
        {
            factory.setEdgeConfig(marginSlot, EdgeConfig(2));
            TestInsetComponent component(marginSlot, std::nullopt);
            component.setBounds(0, 0, 100, 11);

            // 11 - 2 - 2 = 7. This is the tuning unit's right column exactly: an authored 18 in an
            // 11px row, which is what 6.2 reported as clipping.
            expectEquals(component.resolveTextHeight(18), 7.0f,
                         "the cap must come from the CONTENT box, not the component's raw bounds");
        }

        beginTest("textHeight ignores the string's width -- siblings stay the same size");
        {
            factory.setEdgeConfig(marginSlot, EdgeConfig(2));
            TestInsetComponent narrow(marginSlot, std::nullopt);
            TestInsetComponent wide(marginSlot, std::nullopt);
            narrow.setBounds(0, 0, 20, 40);
            wide.setBounds(0, 0, 400, 40);

            // Deliberate: width is not a constraint, so two components of wildly different widths
            // resolve identically. A width fit would make a value resize mid-drag as it gained a
            // digit, and would desynchronise two fields sharing one config.
            expectEquals(narrow.resolveTextHeight(18), wide.resolveTextHeight(18),
                         "width must not influence the resolved height");
        }

        beginTest("textHeight caps to zero rather than going negative when the box collapses");
        {
            factory.setEdgeConfig(marginSlot, EdgeConfig(50));
            TestInsetComponent component(marginSlot, std::nullopt);
            component.setBounds(0, 0, 40, 20);

            // The empty-rectangle clamp above means the content box is 0 tall, not negative, so the
            // resolved height bottoms out at 0 -- an invisible font, never an inverted one.
            expectEquals(component.resolveTextHeight(18), 0.0f,
                         "a collapsed content box yields 0, not a negative font height");
        }

        factory.setEdgeConfig(marginSlot, originalMargin);
        factory.setEdgeConfig(paddingSlot, originalPadding);
    }
};

static BaseComponentInsetTests baseComponentInsetTests;
