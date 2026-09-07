/*
  ==============================================================================

    BaseComponentLayoutRowTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/LayoutParticipant.h"
#include "Graphics/Components/BaseInteractiveSliderComponent.h"
#include "Graphics/Components/BaseViewportComponent.h"
#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Util/Constants.h"

//==============================================================================
namespace
{
    /**
        A component whose per-axis fixed size is set directly at construction rather than read from a
        config.

        It mirrors the std::optional<int> contract every real component forwards, which is what lets
        these tests cover all four fixed/flex axis combinations without dragging ConfigFactory into a
        layout test -- the layout rules are what is under test, not config resolution.
    */
    class TestRowComponent  : public BaseComponent
    {
    public:
        /** std::nullopt on an axis means that axis flexes, exactly as in a real component. */
        TestRowComponent(std::optional<int> fixedWidthValue, std::optional<int> fixedHeightValue)
            : fixedWidthValue(fixedWidthValue), fixedHeightValue(fixedHeightValue) {}

        [[nodiscard]] std::optional<int> getFixedWidth() const override { return fixedWidthValue; }
        [[nodiscard]] std::optional<int> getFixedHeight() const override { return fixedHeightValue; }

        // The footprint rule is protected on BaseComponent -- only a component places another
        // component -- so it is republished here rather than made public on the base class for one
        // caller's convenience.
        using BaseComponent::applyScaledFootprint;

    private:
        std::optional<int> fixedWidthValue;
        std::optional<int> fixedHeightValue;
    };

    /**
        The same harness as TestRowComponent, but rooted in juce::Slider rather than
        juce::Component -- the family that could not be a row member at all before 2026-08-20.

        It exists to prove the row mechanism reads the contract, not the concrete type: nothing here
        overrides layout behaviour, only the two getters every participant forwards.
    */
    class TestRowSlider  : public BaseInteractiveSliderComponent
    {
    public:
        TestRowSlider(std::optional<int> fixedWidthValue, std::optional<int> fixedHeightValue)
            : fixedWidthValue(fixedWidthValue), fixedHeightValue(fixedHeightValue) {}

        [[nodiscard]] std::optional<int> getFixedWidth() const override { return fixedWidthValue; }
        [[nodiscard]] std::optional<int> getFixedHeight() const override { return fixedHeightValue; }

    private:
        std::optional<int> fixedWidthValue;
        std::optional<int> fixedHeightValue;
    };

    /** TestRowSlider's counterpart for the viewport family. */
    class TestRowViewport  : public BaseViewportComponent
    {
    public:
        TestRowViewport(std::optional<int> fixedWidthValue, std::optional<int> fixedHeightValue)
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

/**
    Covers BaseComponent::layoutRow() across every fixed/flex axis combination, the global
    downscale step's effect on each, and applyScaledFootprint() -- the footprint-and-transform rule
    that loop was extracted into on 2026-09-07 so the chain strip could place its locked slot by the
    same rule rather than by a copy of it.

    The first group pins down the layout matrix itself: which axis freezes, which stretches, and how a
    cross-axis-fixed child is aligned rather than stretched. The second group covers the step -- that a
    fully flexible child is never transformed, that a fixed child's logical bounds are compensated so
    its transformed footprint still lands on its slot, that a starved child recovers to identity, and
    that multiple fixed siblings all shrink by the same factor.

    That last case is the one that matters most: it is the regression guard for the compounding
    double-scale bug, which only became reachable once a row had more than one fixed member.

    Drives the global scale singleton directly, so cases would not be independent unless each reset it
    -- which they do.
*/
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
            const std::vector<LayoutParticipant*> children { &left, &middle, &right };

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
            // Fixed width, flexible height.
            TestRowComponent middle(100, std::nullopt);
            TestRowComponent right(std::nullopt, std::nullopt);
            const std::vector<LayoutParticipant*> children { &left, &middle, &right };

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
            // Flexible width, fixed height.
            TestRowComponent middle(std::nullopt, 30);
            TestRowComponent right(std::nullopt, std::nullopt);
            const std::vector<LayoutParticipant*> children { &left, &middle, &right };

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
            const std::vector<LayoutParticipant*> children { &left, &middle, &right };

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

        beginTest("applyScaledFootprint(): a fixed-size child lands on its scaled footprint");
        {
            // The rule layoutRow() used to hold inline, called directly. It is extracted because the
            // chain strip places its locked slot itself and needs the same rule -- and a second copy
            // of THIS rule is the one that reintroduces the compounding double-scale bug the loop's
            // own comment records.
            //
            // 0.75 is deliberately not a rung of the ladder: the step is a parameter here, not a
            // reading of the global singleton, and a caller is free to hand it any factor.
            for (const float step : { 1.0f, 0.75f, 0.5f })
            {
                TestRowComponent child(200, 60);

                // Origin (0, 0) so the position arithmetic is exact at every step -- what this case
                // is about is the SIZE rule, and a non-zero origin at 0.75 would fold a rounding
                // artifact into the assertion. The origin gets its own case below.
                const juce::Rectangle<int> footprint(0, 0, (int) std::round(200.0f * step),
                                                     (int) std::round(60.0f * step));

                TestRowComponent::applyScaledFootprint(child, footprint, step);

                expectEquals(child.getBoundsInParent().toString(), footprint.toString(),
                             "the child does not occupy its footprint at step " + juce::String(step));
                expectEquals(child.getWidth(), 200,
                             "the logical width left the authored constant at step " + juce::String(step));
                expectEquals(child.getHeight(), 60,
                             "the logical height left the authored constant at step " + juce::String(step));
            }
        }

        beginTest("applyScaledFootprint(): the footprint's position is honoured, not just its size");
        {
            // A child placed by its own parent is rarely at the origin, and setTransform() scales a
            // component's POSITION as well as its bounds -- so an implementation dividing only the
            // size passes the case above and puts the child in the wrong place here. 0.5 exactly,
            // so the division back out is exact and the assertion is about the rule rather than
            // about rounding.
            TestRowComponent child(200, 60);
            const juce::Rectangle<int> footprint(10, 20, 100, 30);

            TestRowComponent::applyScaledFootprint(child, footprint, 0.5f);

            expectEquals(child.getBoundsInParent().toString(), footprint.toString(),
                         "the child did not land on a footprint away from the origin");
            expectEquals(child.getX(), 20, "the logical x is not the footprint's x divided by the step");
            expectEquals(child.getY(), 40, "the logical y is not the footprint's y divided by the step");
        }

        beginTest("applyScaledFootprint(): FootprintFit::exact honours a footprint the fixed axis disagrees with");
        {
            // The default snaps a fixed axis to its authored constant, on the grounds that the two
            // are the same number -- true only while the caller built the footprint as
            // round(fixed * step). The chain strip deliberately does not: it adds one unscaled
            // outline column to the locked slot's footprint, and under the default that column
            // vanishes at every step below 1.0 while getSlotBounds() goes on claiming it.
            //
            // Both modes are asserted side by side, because "exact" is only meaningful against what
            // it opts out of.
            TestRowComponent snapped(200, std::nullopt);
            TestRowComponent exact(200, std::nullopt);
            const juce::Rectangle<int> footprint(0, 0, 101, 40);

            TestRowComponent::applyScaledFootprint(snapped, footprint, 0.5f);
            TestRowComponent::applyScaledFootprint(exact, footprint, 0.5f,
                                                   BaseComponent::FootprintFit::exact);

            expectEquals(snapped.getBoundsInParent().getWidth(), 100,
                         "the default did not snap the fixed axis to its authored constant");
            expectEquals(exact.getBoundsInParent().getWidth(), 101,
                         "exact did not honour the footprint it was given");
            expectEquals(exact.getWidth(), 202,
                         "exact's logical width is not the footprint divided by the step");
        }

        beginTest("applyScaledFootprint(): a step of one clears a previous transform");
        {
            // Stateless, with no hysteresis: the same guarantee layoutRow() already makes for a
            // child that stops being starved. Asserted through the extracted function directly,
            // because the chain strip calls it outside any row and would otherwise inherit a
            // transform from a narrower window it no longer sits in.
            TestRowComponent child(200, 60);

            TestRowComponent::applyScaledFootprint(child, { 0, 0, 100, 30 }, 0.5f);
            expect(! child.getTransform().isIdentity(), "a step below 1.0 applied no transform");

            TestRowComponent::applyScaledFootprint(child, { 0, 0, 200, 60 }, 1.0f);
            expect(child.getTransform().isIdentity(), "a step of 1.0 left the previous transform in place");
            expectEquals(child.getBounds().toString(), juce::Rectangle<int>(0, 0, 200, 60).toString(),
                         "a step of 1.0 did not set the footprint directly");
        }

        beginTest("layoutRow(): a fixed child fits at the default global step (1.0) -- no transform");
        {
            TestRowComponent left(std::nullopt, std::nullopt);
            TestRowComponent middle(100, 50);
            const std::vector<LayoutParticipant*> children { &left, &middle };

            left.layoutRow(children, { 0, 0, 300, 50 });
            expect(middle.getTransform().isIdentity(), "global step is 1.0 by default -- no scaling applied");
        }

        beginTest("layoutRow(): a fully-flexible child is never touched by the global step");
        {
            // Far below the ladder's floor, so the step clamps at 0.5.
            GlobalScaleManager::getInstance().updateFromEditorSize(100, 100);

            TestRowComponent onlyChild(std::nullopt, std::nullopt);
            const std::vector<LayoutParticipant*> children { &onlyChild };

            onlyChild.layoutRow(children, { 0, 0, 300, 50 });

            expect(onlyChild.getTransform().isIdentity(), "no fixed axis -- never scaled, regardless of the global step");
            expectEquals(onlyChild.getWidth(), 300, "fills the whole row, same as any flex-only child would");

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }

        beginTest("layoutRow(): a fixed child is scaled down by the global step, logical bounds compensated");
        {
            GlobalScaleManager::getInstance().updateFromEditorSize(editorWidthForStep0_7, Constants::height);

            // Fixed on both axes, matching the real tuning component's authored size.
            TestRowComponent middle(200, 60);
            const std::vector<LayoutParticipant*> children { &middle };

            // Generous bounds, so the global step is the only thing that can constrain the child.
            middle.layoutRow(children, { 0, 0, 1000, 1000 });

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
            const std::vector<LayoutParticipant*> children { &middle };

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
            const std::vector<LayoutParticipant*> children { &middle };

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
            const std::vector<LayoutParticipant*> children { &fixedChild, &flexChild };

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
            const std::vector<LayoutParticipant*> children { &tuning, &harmonic, &waveform, &output };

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

        beginTest("layoutRow(): a slider is a row member, and its fixed axis is honoured");
        {
            TestRowSlider fixedSlider(100, std::nullopt);
            TestRowComponent flexPanel(std::nullopt, std::nullopt);
            const std::vector<LayoutParticipant*> children { &fixedSlider, &flexPanel };

            flexPanel.layoutRow(children, { 0, 0, 300, 50 });

            expectEquals(fixedSlider.getWidth(), 100, "the slider keeps its declared width");
            expectEquals(flexPanel.getWidth(), 200, "the panel absorbs exactly what is left");
            expectEquals(fixedSlider.getHeight(), 50, "its flexing cross axis stretches to fill");
        }

        beginTest("layoutRow(): a viewport is a row member, and its fixed axis is honoured");
        {
            TestRowViewport fixedViewport(std::nullopt, 40);
            TestRowComponent flexPanel(std::nullopt, std::nullopt);
            const std::vector<LayoutParticipant*> children { &fixedViewport, &flexPanel };

            flexPanel.layoutRow(children, { 0, 0, 300, 80 });

            expectEquals(fixedViewport.getHeight(), 40, "fixed on the cross axis -- aligned, not stretched");
            expectEquals(fixedViewport.getY(), 0, "flexStart is the default cross-axis alignment");
            expectEquals(flexPanel.getHeight(), 80, "the flex sibling still stretches the full height");
        }

        beginTest("layoutRow(): a mixed row of all three families distributes as an all-panel row does");
        {
            // The point of the whole extraction: one row, three JUCE base classes, one contract.
            TestRowComponent panel(120, std::nullopt);
            TestRowSlider slider(80, std::nullopt);
            TestRowViewport viewport(std::nullopt, std::nullopt);
            const std::vector<LayoutParticipant*> children { &panel, &slider, &viewport };

            panel.layoutRow(children, { 0, 0, 400, 60 });

            expectEquals(panel.getWidth(), 120, "panel keeps its fixed width");
            expectEquals(slider.getWidth(), 80, "slider keeps its fixed width");
            expectEquals(viewport.getWidth(), 200, "the viewport flexes into the remaining 200");
            expectEquals(panel.getX(), 0);
            expectEquals(slider.getX(), 120, "the slider starts exactly where the panel ends");
            expectEquals(viewport.getX(), 200, "and the viewport exactly where the slider ends");
            expectEquals(viewport.getRight(), 400, "the row fills its bounds exactly, never overflows");
        }

        beginTest("layoutRow(): the global step reaches a slider exactly as it reaches a panel");
        {
            GlobalScaleManager::getInstance().updateFromEditorSize(editorWidthForStep0_5, Constants::height);

            TestRowComponent panel(200, std::nullopt);
            TestRowSlider slider(200, std::nullopt);
            const std::vector<LayoutParticipant*> children { &panel, &slider };

            panel.layoutRow(children, { 0, 0, 1000, 100 });

            // getBoundsInParent() is the transformed footprint; getWidth() is the logical size.
            expectEquals(panel.getBoundsInParent().getWidth(), 100, "panel: 0.5 * 200 == 100");
            expectEquals(slider.getBoundsInParent().getWidth(), 100, "slider: the same step, not a different one");
            expectEquals(slider.getWidth(), 200, "its logical bounds stay at the authored constant");

            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);
        }
    }
};

static BaseComponentLayoutRowTests baseComponentLayoutRowTests;
