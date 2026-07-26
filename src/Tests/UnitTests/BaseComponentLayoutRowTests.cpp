#include <JuceHeader.h>

#include <cmath>

#include "Graphics/Components/BaseComponent.h"
#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Util/Constants.h"

//==============================================================================
namespace
{
    // Per-axis fixed size directly settable, mirroring the std::optional<int> contract every real
    // component forwards from its own config -- lets these tests cover all four fixed/flex axis
    // combinations without dragging ConfigFactory into a layout test.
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

    // width/1300 == 0.7 exactly, height stays at the 700 reference -- a convenience shared by
    // every starvation test below, since the global step is now the sole trigger.
    constexpr int editorWidthForStep0_7 = 910;

    // width/1300 == 0.55 -- between the 0.5 and 0.6 ladder rungs, snaps down to exactly 0.5.
    // Used instead of editorWidthForStep0_7 wherever a test needs guaranteed-exact pixel
    // arithmetic (0.5 is an exact IEEE754 float value; 0.7 is not -- see that test's own comment).
    constexpr int editorWidthForStep0_5 = 715;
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

        beginTest("layoutRow(): a fixed child fits at the default global step (1.0) -- no transform");
        {
            TestRowComponent left(std::nullopt, std::nullopt);
            TestRowComponent middle(100, 50);
            const std::vector<BaseComponent*> children { &left, &middle };

            left.layoutRow(children, { 0, 0, 300, 50 });
            expect(middle.getTransform().isIdentity(), "global step is 1.0 by default -- no scaling applied");
        }

        beginTest("layoutRow(): a fully-flexible child is never touched by the global step");
        {
            GlobalScaleManager::getInstance().updateFromEditorSize(100, 100);   // global step floored at 0.5

            TestRowComponent onlyChild(std::nullopt, std::nullopt);
            const std::vector<BaseComponent*> children { &onlyChild };

            onlyChild.layoutRow(children, { 0, 0, 300, 50 });

            expect(onlyChild.getTransform().isIdentity(), "no fixed axis -- never scaled, regardless of the global step");
            expectEquals(onlyChild.getWidth(), 300, "fills the whole row, same as any flex-only child would");

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }

        beginTest("layoutRow(): a fixed child is scaled down by the global step, logical bounds compensated");
        {
            GlobalScaleManager::getInstance().updateFromEditorSize(editorWidthForStep0_7, Constants::height);

            TestRowComponent middle(200, 60);   // fixed width and height, like TuningComponent's own config
            const std::vector<BaseComponent*> children { &middle };

            middle.layoutRow(children, { 0, 0, 1000, 1000 });   // generous local space -- only the global step binds

            expectEquals(middle.getWidth(), 200, "logical width stays at the authored fixed constant");
            expectEquals(middle.getHeight(), 60, "logical height stays at the authored fixed constant");
            expect(!middle.getTransform().isIdentity(), "a step < 1.0 must apply a scale transform");
            expectWithinAbsoluteError(std::sqrt(std::abs(middle.getTransform().getDeterminant())), 0.7f, 0.0001f);

            const auto footprint = middle.getBoundsInParent();
            expectEquals(footprint.getWidth(), 140, "on-screen footprint == authored width * global step (200 * 0.7)");
            expectEquals(footprint.getHeight(), 42, "on-screen footprint == authored height * global step (60 * 0.7)");

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }

        beginTest("layoutRow(): a previously-starved child recovers to identity once the global step returns to 1.0");
        {
            TestRowComponent middle(200, 60);
            const std::vector<BaseComponent*> children { &middle };

            GlobalScaleManager::getInstance().updateFromEditorSize(editorWidthForStep0_7, Constants::height);
            middle.layoutRow(children, { 0, 0, 1000, 1000 });
            expect(!middle.getTransform().isIdentity(), "starved on the first pass");

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
            middle.layoutRow(children, { 0, 0, 1000, 1000 });
            expect(middle.getTransform().isIdentity(), "no hysteresis -- recomputed statelessly, fits again at 1.0");
            expectEquals(middle.getWidth(), 200);
            expectEquals(middle.getHeight(), 60);
        }

        beginTest("layoutRow(): a flex axis on a partially-fixed child is compensated when the global step shrinks it");
        {
            // Mirrors TuningPanelComponent's own shape: fixed width, flex height. Cross-axis
            // height chosen (63) so 63 / 0.7 == 90 lands exactly on an integer -- avoids an
            // unrelated +/-1px rounding artifact from double-rounding a non-exact division, which
            // is expected/harmless in general but would make this assertion flaky to pick fixed
            // numbers for.
            GlobalScaleManager::getInstance().updateFromEditorSize(editorWidthForStep0_7, Constants::height);

            TestRowComponent middle(200, std::nullopt);
            const std::vector<BaseComponent*> children { &middle };

            middle.layoutRow(children, { 0, 0, 1000, 63 });

            expectEquals(middle.getWidth(), 200, "fixed axis: logical size stays at the authored constant");
            expectWithinAbsoluteError(std::sqrt(std::abs(middle.getTransform().getDeterminant())), 0.7f, 0.0001f);

            const auto footprint = middle.getBoundsInParent();
            expectEquals(footprint.getWidth(), 140);
            expectEquals(footprint.getHeight(), 63, "flex axis footprint still fills the row's full cross extent");

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }

        beginTest("layoutRow(): a fixed sibling shrunk by the global step -- its flex neighbor absorbs exactly the freed space");
        {
            GlobalScaleManager::getInstance().updateFromEditorSize(editorWidthForStep0_7, Constants::height);

            TestRowComponent fixedChild(200, std::nullopt);
            TestRowComponent flexChild(std::nullopt, std::nullopt);
            const std::vector<BaseComponent*> children { &fixedChild, &flexChild };

            fixedChild.layoutRow(children, { 0, 0, 300, 100 });
            const auto fixedFootprint = fixedChild.getBoundsInParent();
            const auto flexFootprint = flexChild.getBoundsInParent();

            expectEquals(fixedFootprint.getWidth(), 140, "fixed sibling renders at 0.7 * 200 == 140");
            expectEquals(flexFootprint.getX(), fixedFootprint.getRight(),
                         "the flex sibling must start exactly where the shrunk fixed sibling's footprint ends");
            expectEquals(flexFootprint.getWidth(), 160, "flex sibling absorbs everything the shrunk fixed sibling freed up (300 - 140)");

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }

        beginTest("layoutRow(): multiple fixed-axis siblings all shrink by the exact same global step");
        {
            // Mirrors OvertoneComponent's real row: two fixed-width panels (tuningPanel 200,
            // outputSectionPanel 150) with two flexible ones between them (harmonicEditor,
            // waveformDisplayPanel). Global step 0.5 chosen deliberately (rather than 0.7, used
            // elsewhere in this file): 0.5 is exactly representable in IEEE754 float, so every
            // multiplication against it is exact -- 0.7 is not (e.g. 150 * 0.7f lands one float
            // ULP below 105, and FlexBox's own internal rounding of that can go either way,
            // which is an accepted, harmless +/-1px artifact elsewhere but would make the exact
            // pixel assertions below flaky). Global step 0.5: tuning -> 100, output -> 75,
            // remaining 705 - 100 - 75 == 530 split evenly (265 each) between the two flex
            // children -- row width chosen so that split lands on an integer too. No per-child
            // local accounting is needed for this to come out contiguous and overflow-free:
            // every fixed sibling uses the same single global step, so FlexBox's own
            // remainder-distribution handles the rest exactly as it already does for a lone
            // fixed child.
            GlobalScaleManager::getInstance().updateFromEditorSize(editorWidthForStep0_5, Constants::height);

            TestRowComponent tuning(200, std::nullopt);
            TestRowComponent harmonic(std::nullopt, std::nullopt);
            TestRowComponent waveform(std::nullopt, std::nullopt);
            TestRowComponent output(150, std::nullopt);
            const std::vector<BaseComponent*> children { &tuning, &harmonic, &waveform, &output };

            tuning.layoutRow(children, { 0, 0, 705, 100 });

            const auto t = tuning.getBoundsInParent();
            const auto h = harmonic.getBoundsInParent();
            const auto w = waveform.getBoundsInParent();
            const auto o = output.getBoundsInParent();

            expectEquals(t.getX(), 0, "the row starts at 0");
            expectEquals(t.getWidth(), 100, "tuning: 0.5 * 200 == 100");
            expectEquals(o.getWidth(), 75, "output: 0.5 * 150 == 75");
            expectEquals(h.getX(), t.getRight(), "harmonic must start exactly where tuning's footprint ends");
            expectEquals(w.getX(), h.getRight(), "waveform must start exactly where harmonic's footprint ends");
            expectEquals(o.getX(), w.getRight(), "output must start exactly where waveform's footprint ends");
            expectEquals(o.getRight(), 705, "the row must exactly fill its bounds, never overflow");
            expectEquals(h.getWidth(), w.getWidth(), "the two flex siblings split whatever's left evenly");

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }
    }
};

static BaseComponentLayoutRowTests baseComponentLayoutRowTests;
