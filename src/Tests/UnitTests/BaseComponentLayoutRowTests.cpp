#include <JuceHeader.h>

#include <cmath>

#include "Graphics/Components/BaseComponent.h"
#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Util/Constants.h"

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

        // selectScaleStep()/effectiveScaleStep() are protected on BaseComponent -- forward them
        // publicly so the test body below can call them without needing an instance to derive from.
        static float callSelectScaleStep(std::optional<int> fixedWidth, std::optional<int> fixedHeight,
                                          juce::Rectangle<int> allotted)
        {
            return selectScaleStep(fixedWidth, fixedHeight, allotted);
        }

        static float callEffectiveScaleStep(std::optional<int> fixedWidth, std::optional<int> fixedHeight,
                                             juce::Rectangle<int> allotted)
        {
            return effectiveScaleStep(fixedWidth, fixedHeight, allotted);
        }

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

        beginTest("selectScaleStep(): fits at 1.0 when the allotted space is generous");
        {
            expectEquals(TestRowComponent::callSelectScaleStep(200, 60, { 0, 0, 200, 60 }), 1.0f,
                         "exact fit still counts as fitting");
            expectEquals(TestRowComponent::callSelectScaleStep(200, 60, { 0, 0, 1000, 1000 }), 1.0f);
        }

        beginTest("selectScaleStep(): steps down to the largest ladder rung that fits");
        {
            // fixedHeight=60; 0.7 * 60 = 42 <= 45; 0.8 * 60 = 48 > 45.
            expectEquals(TestRowComponent::callSelectScaleStep(std::nullopt, 60, { 0, 0, 1000, 45 }), 0.7f);
        }

        beginTest("selectScaleStep(): clamps at the ladder floor when nothing fits");
        {
            expectEquals(TestRowComponent::callSelectScaleStep(200, std::nullopt, { 0, 0, 10, 1000 }), 0.5f,
                         "even the smallest step doesn't fit -- clamp, don't go below the ladder floor");
        }

        beginTest("selectScaleStep(): a flex axis never constrains the choice");
        {
            // Width is flex (nullopt); only the fixed height axis is checked, and it comfortably fits.
            expectEquals(TestRowComponent::callSelectScaleStep(std::nullopt, 60, { 0, 0, 1, 60 }), 1.0f);
        }

        beginTest("selectScaleStep(): a component with no fixed axis at all always returns 1.0");
        {
            expectEquals(TestRowComponent::callSelectScaleStep(std::nullopt, std::nullopt, { 0, 0, 0, 0 }), 1.0f);
        }

        beginTest("selectScaleStep(): both axes fixed -- the more constrained axis picks the step");
        {
            // Width: 0.9 * 200 = 180 <= 190 fits, 1.0 * 200 = 200 > 190 doesn't.
            // Height: 60 fits at 1.0 easily (allotted 1000). Width is the binding constraint.
            expectEquals(TestRowComponent::callSelectScaleStep(200, 60, { 0, 0, 190, 1000 }), 0.9f);
        }

        beginTest("effectiveScaleStep(): matches selectScaleStep() when the global scale is 1.0 (default)");
        {
            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);

            expectEquals(TestRowComponent::callEffectiveScaleStep(200, 60, { 0, 0, 1000, 1000 }), 1.0f);
            expectEquals(TestRowComponent::callEffectiveScaleStep(std::nullopt, 60, { 0, 0, 1000, 45 }), 0.7f);
        }

        beginTest("effectiveScaleStep(): the global scale can force a smaller step even when local space is generous");
        {
            // width ratio 0.7 (910 / 1300), height ratio 1.0 -- global scale pins at 0.7.
            GlobalScaleManager::getInstance().updateFromEditorSize(910, Constants::height);

            // Locally this child fits at 1.0 (allotted is enormous) -- the global scale is the
            // only thing constraining it.
            expectEquals(TestRowComponent::callEffectiveScaleStep(200, 60, { 0, 0, 100000, 100000 }), 0.7f);

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }

        beginTest("effectiveScaleStep(): the smaller of local and global always wins");
        {
            // Global scale pinned at 0.9 (1170 / 1300 width ratio).
            GlobalScaleManager::getInstance().updateFromEditorSize(1170, Constants::height);

            // Locally starved harder than the global scale (allotted forces 0.7) -- local wins.
            expectEquals(TestRowComponent::callEffectiveScaleStep(std::nullopt, 60, { 0, 0, 1000, 45 }), 0.7f,
                         "local starvation is more severe than the global scale -- local step wins");

            // Locally comfortable (fits at 1.0) -- global wins.
            expectEquals(TestRowComponent::callEffectiveScaleStep(200, 60, { 0, 0, 1000, 1000 }), 0.9f,
                         "nothing local constrains it -- the global scale wins");

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }

        beginTest("effectiveScaleStep(): a component with no fixed axis is never touched by the global scale");
        {
            GlobalScaleManager::getInstance().updateFromEditorSize(100, 100);   // global scale floored at 0.5

            expectEquals(TestRowComponent::callEffectiveScaleStep(std::nullopt, std::nullopt, { 0, 0, 0, 0 }), 1.0f,
                         "nothing fixed to preserve proportion on -- always 1.0 regardless of the global scale");

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }

        beginTest("layoutRow(): a fixed child that fits gets no transform");
        {
            TestRowComponent left(std::nullopt, std::nullopt);
            TestRowComponent middle(100, 50);
            const std::vector<BaseComponent*> children { &left, &middle };

            left.layoutRow(children, { 0, 0, 300, 50 });
            expect(middle.getTransform().isIdentity(), "fits at step 1.0 -- no scaling applied");
        }

        beginTest("layoutRow(): a starved fixed child is scaled down, logical bounds compensated");
        {
            TestRowComponent middle(200, 60);   // fixed width and height, like TuningComponent's own config
            const std::vector<BaseComponent*> children { &middle };

            // Row bounds narrower than the fixed width: 0.7 * 200 == 140 fits, 0.8 * 200 == 160
            // doesn't -- pins the step at exactly 0.7.
            middle.layoutRow(children, { 0, 0, 140, 100 });

            expectEquals(middle.getWidth(), 200, "logical width stays at the authored fixed constant");
            expectEquals(middle.getHeight(), 60, "logical height stays at the authored fixed constant");
            expect(!middle.getTransform().isIdentity(), "a step < 1.0 must apply a scale transform");
            expectWithinAbsoluteError(std::sqrt(std::abs(middle.getTransform().getDeterminant())), 0.7f, 0.0001f);

            const auto footprint = middle.getBoundsInParent();
            expectEquals(footprint.getWidth(), 140, "on-screen footprint == authored width * step (200 * 0.7)");
            expectEquals(footprint.getHeight(), 42, "on-screen footprint == authored height * step (60 * 0.7)");
        }

        beginTest("layoutRow(): a previously-starved child recovers to identity once it fits again");
        {
            TestRowComponent middle(200, 60);
            const std::vector<BaseComponent*> children { &middle };

            middle.layoutRow(children, { 0, 0, 140, 100 });
            expect(!middle.getTransform().isIdentity(), "starved on the first pass");

            middle.layoutRow(children, { 0, 0, 300, 100 });
            expect(middle.getTransform().isIdentity(), "no hysteresis -- recomputed statelessly, fits again at 1.0");
            expectEquals(middle.getWidth(), 200);
            expectEquals(middle.getHeight(), 60);
        }

        beginTest("layoutRow(): a flex axis on a partially-fixed starved child is compensated (allotted / step)");
        {
            // Mirrors TuningPanelComponent's own shape: fixed width, flex height. Row bounds
            // narrower than the fixed width forces a step; the flex (height) axis must still end
            // up rendering at the row's full cross-axis extent despite the transform. Cross-axis
            // height chosen (63) so 63 / 0.7 == 90 lands exactly on an integer -- avoids an
            // unrelated +/-1px rounding artifact from double-rounding a non-exact division, which
            // is expected/harmless in general but would make this assertion flaky to pick fixed
            // numbers for.
            TestRowComponent middle(200, std::nullopt);
            const std::vector<BaseComponent*> children { &middle };

            middle.layoutRow(children, { 0, 0, 140, 63 });   // 0.7 * 200 == 140 -- same pinned step

            expectEquals(middle.getWidth(), 200, "fixed axis: logical size stays at the authored constant");
            expectWithinAbsoluteError(std::sqrt(std::abs(middle.getTransform().getDeterminant())), 0.7f, 0.0001f);

            const auto footprint = middle.getBoundsInParent();
            expectEquals(footprint.getWidth(), 140);
            expectEquals(footprint.getHeight(), 63, "flex axis footprint still fills the row's full cross extent");
        }

        beginTest("layoutRow(): a starved fixed sibling's flex neighbor absorbs exactly the freed space");
        {
            // Sanity-checks the single-fixed-sibling case still behaves once a real flex
            // neighbor (nonzero remaining width, not squeezed to 0) is in the picture -- the
            // multi-fixed-sibling test below is what this fix was actually for.
            TestRowComponent fixedChild(200, std::nullopt);
            TestRowComponent flexChild(std::nullopt, std::nullopt);
            const std::vector<BaseComponent*> children { &fixedChild, &flexChild };

            fixedChild.layoutRow(children, { 0, 0, 175, 100 });   // 0.8 * 200 == 160 fits, 0.9 * 200 == 180 doesn't
            const auto fixedFootprint = fixedChild.getBoundsInParent();
            const auto flexFootprint = flexChild.getBoundsInParent();

            expectEquals(fixedFootprint.getWidth(), 160, "fixed sibling steps to 0.8 (0.8 * 200 == 160)");
            expectEquals(flexFootprint.getX(), fixedFootprint.getRight(),
                         "the flex sibling must start exactly where the shrunk fixed sibling's footprint ends");
            expectEquals(flexFootprint.getWidth(), 15, "flex sibling absorbs everything the shrunk fixed sibling freed up (175 - 160)");
        }

        beginTest("layoutRow(): multiple fixed-axis siblings account for each other's claim when starved "
                   "(regression -- previously each checked its own fit against the whole row alone, so neither "
                   "shrank to make room for the other, and their combined demand could overflow the row while "
                   "the flexible siblings between them were squeezed toward zero)");
        {
            // Mirrors OvertoneComponent's real row: two fixed-width panels (tuningPanel 200,
            // outputSectionPanel 150) with two flexible ones between them (harmonicEditor,
            // waveformDisplayPanel) -- the exact shape that surfaced this bug in the live UI.
            TestRowComponent tuning(200, std::nullopt);
            TestRowComponent harmonic(std::nullopt, std::nullopt);
            TestRowComponent waveform(std::nullopt, std::nullopt);
            TestRowComponent output(150, std::nullopt);
            const std::vector<BaseComponent*> children { &tuning, &harmonic, &waveform, &output };

            for (int rowWidth : { 300, 180 })
            {
                tuning.layoutRow(children, { 0, 0, rowWidth, 100 });
                const auto t = tuning.getBoundsInParent();
                const auto h = harmonic.getBoundsInParent();
                const auto w = waveform.getBoundsInParent();
                const auto o = output.getBoundsInParent();

                const juce::String context = " (rowWidth=" + juce::String(rowWidth) + ")";
                expectEquals(t.getX(), 0, "the row starts at 0" + context);
                expectEquals(h.getX(), t.getRight(), "harmonic must start exactly where tuning's footprint ends" + context);
                expectEquals(w.getX(), h.getRight(), "waveform must start exactly where harmonic's footprint ends" + context);
                expectEquals(o.getX(), w.getRight(), "output must start exactly where waveform's footprint ends" + context);
                expectEquals(o.getRight(), rowWidth, "the row must exactly fill its bounds, never overflow" + context);
            }
        }
    }
};

static BaseComponentLayoutRowTests baseComponentLayoutRowTests;
