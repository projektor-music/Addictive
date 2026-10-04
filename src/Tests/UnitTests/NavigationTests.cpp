/*
  ==============================================================================

    NavigationTests.cpp
    Created: 4 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <memory>
#include <vector>

#include "Graphics/Navigation/Navigable.h"
#include "Graphics/Navigation/NavigationController.h"
#include "Graphics/Navigation/NavigationStep.h"

//==============================================================================

namespace
{
    /** A navigable test component whose role and answers are set by the test, counting every call the controller makes. */
    class TestNode  : public juce::Component, public Navigable
    {
    public:
        /** Builds a visible node of `nodeRole` at `bounds`. */
        TestNode(const Role nodeRole, const juce::Rectangle<int> bounds)
            : role(nodeRole)
        {
            setBounds(bounds);
            setVisible(true);
        }

        [[nodiscard]] juce::Component& asNavigableComponent() override { return *this; }
        [[nodiscard]] Role getNavigationRole() const override { return role; }
        [[nodiscard]] bool canAdjust() const override { return adjustable; }
        [[nodiscard]] int getNavigationSubItemCount() const override { return (int) subItems.size(); }

        [[nodiscard]] juce::Rectangle<int> getNavigationSubItemBounds(const int index) const override
        {
            return subItems[(size_t) index];
        }

        bool adjust(const int dx, const int dy, const bool fine) override
        {
            ++adjustCalls;
            lastDx = dx;
            lastDy = dy;
            lastFine = fine;
            return true;
        }

        bool adjustNavigationSubItem(const int index, const int dx, const int dy, const bool fine) override
        {
            ++subItemAdjustCalls;
            lastSubItem = index;
            lastDx = dx;
            lastDy = dy;
            lastFine = fine;
            return true;
        }

        bool activate() override
        {
            ++activateCalls;
            activationSawKeyboard = isKeyboardActivationInProgress();
            return true;
        }

        bool activateAlternative() override
        {
            ++alternativeCalls;
            activationSawKeyboard = isKeyboardActivationInProgress();
            return true;
        }

        void navigationAdjustEnded() override { ++adjustEndedCalls; }

        [[nodiscard]] bool isModulationArmed() const override { return armed; }

        bool adjustModulation(const int steps, const bool) override
        {
            ++modulationCalls;
            lastModulationSteps = steps;
            return true;
        }

        Role role;
        bool adjustable = false;
        std::vector<juce::Rectangle<int>> subItems;

        int adjustCalls = 0;
        int subItemAdjustCalls = 0;
        int activateCalls = 0;
        int alternativeCalls = 0;
        int adjustEndedCalls = 0;
        int lastSubItem = -1;
        int lastDx = 0;
        int lastDy = 0;
        bool lastFine = false;
        bool activationSawKeyboard = false;
        bool armed = false;
        int modulationCalls = 0;
        int lastModulationSteps = 0;
    };

    /** A root level holding one level of three leaves in a row, the shape most cases need. */
    struct RowFixture
    {
        TestNode root  { Navigable::Role::Level, { 0, 0, 200, 100 } };
        TestNode level { Navigable::Role::Level, { 10, 10, 180, 40 } };
        TestNode leaf0 { Navigable::Role::Leaf,  { 0, 0, 20, 20 } };
        TestNode leaf1 { Navigable::Role::Leaf,  { 40, 0, 20, 20 } };
        TestNode leaf2 { Navigable::Role::Leaf,  { 80, 0, 20, 20 } };

        RowFixture()
        {
            root.addChildComponent(level);
            level.addChildComponent(leaf0);
            level.addChildComponent(leaf1);
            level.addChildComponent(leaf2);
        }
    };

    const juce::KeyPress left     { juce::KeyPress::leftKey };
    const juce::KeyPress right    { juce::KeyPress::rightKey };
    const juce::KeyPress up       { juce::KeyPress::upKey };
    const juce::KeyPress pageUp   { juce::KeyPress::pageUpKey };
    const juce::KeyPress pageDown { juce::KeyPress::pageDownKey };
    const juce::KeyPress tab      { juce::KeyPress::tabKey };
    const juce::KeyPress enter    { juce::KeyPress::returnKey };
    const juce::KeyPress escape   { juce::KeyPress::escapeKey };
    const juce::KeyPress ctrlUp   { juce::KeyPress::upKey, juce::ModifierKeys::ctrlModifier, 0 };
    const juce::KeyPress shiftTab { juce::KeyPress::tabKey, juce::ModifierKeys::shiftModifier, 0 };
    const juce::KeyPress altEnter { juce::KeyPress::returnKey, juce::ModifierKeys::altModifier, 0 };

    /** `node` as a whole-component target. */
    NavigationTarget at(Navigable& node, const int subItem = -1)
    {
        return { &node, subItem };
    }
}

/**
    The keyboard-navigation controller's state machine and its spatial pick.

    State-machine transitions (testing rule 1): which stop each key selects, when adjust mode begins
    and ends, and what a level remembers. Also the key-step arithmetic every value leaf shares.

    Not covered: how the ring looks or whether a step feels right -- both are judged by eye.
*/
class NavigationTests  : public juce::UnitTest
{
public:
    NavigationTests() : juce::UnitTest("Navigation", "Graphics") {}

    void runTest() override
    {
        using Direction = NavigationController::Direction;

        const std::vector<juce::Rectangle<int>> row { { 0, 0, 10, 10 }, { 20, 0, 10, 10 }, { 40, 0, 10, 10 } };

        beginTest("pickSpatial picks the right-hand neighbour in a row of three");
        {
            expectEquals(NavigationController::pickSpatial(row, 0, Direction::Right), 1);
            expectEquals(NavigationController::pickSpatial(row, 1, Direction::Right), 2);
            expectEquals(NavigationController::pickSpatial(row, 2, Direction::Left), 1);
        }

        beginTest("pickSpatial prefers a candidate overlapping the cross axis over a nearer diagonal one");
        {
            const std::vector<juce::Rectangle<int>> candidates { { 0, 0, 10, 10 }, { 12, 12, 10, 10 },
                                                                 { 50, 0, 10, 10 } };
            expectEquals(NavigationController::pickSpatial(candidates, 0, Direction::Right), 2);
        }

        beginTest("pickSpatial returns -1 with nothing in the pressed direction");
        {
            expectEquals(NavigationController::pickSpatial(row, 2, Direction::Right), -1);
            expectEquals(NavigationController::pickSpatial(row, 0, Direction::Up), -1);
        }

        beginTest("pickSpatial breaks an exact tie by the lower index");
        {
            const std::vector<juce::Rectangle<int>> candidates { { 0, 0, 10, 20 }, { 20, -5, 10, 10 },
                                                                 { 20, 15, 10, 10 } };
            expectEquals(NavigationController::pickSpatial(candidates, 0, Direction::Right), 1);
        }

        beginTest("Right moves among a level's children and stops at the last");
        {
            RowFixture f;
            NavigationController controller(f.root);
            controller.select(at(f.leaf0), false);

            expect(controller.keyPressed(right));
            expect(controller.getSelection() == at(f.leaf1));
            expect(controller.keyPressed(right));
            expect(controller.getSelection() == at(f.leaf2));
            expect(controller.keyPressed(right));
            expect(controller.getSelection() == at(f.leaf2));
            expect(controller.keyPressed(left));
            expect(controller.getSelection() == at(f.leaf1));
        }

        beginTest("Page Down enters a level, Page Up leaves it, and the level remembers its child");
        {
            RowFixture f;
            NavigationController controller(f.root);
            controller.select(at(f.level), false);

            expect(controller.keyPressed(pageDown));
            expect(controller.getSelection() == at(f.leaf0));
            controller.keyPressed(right);
            expect(controller.keyPressed(pageUp));
            expect(controller.getSelection() == at(f.level));
            expect(controller.keyPressed(pageDown));
            expect(controller.getSelection() == at(f.leaf1));
        }

        beginTest("Page Up at a child of the root consumes the key and keeps the selection");
        {
            RowFixture f;
            NavigationController controller(f.root);
            controller.select(at(f.level), false);

            expect(controller.keyPressed(pageUp));
            expect(controller.getSelection() == at(f.level));
        }

        beginTest("Page Down on an adjustable leaf enters adjust mode and Page Up ends it once");
        {
            RowFixture f;
            f.leaf1.adjustable = true;
            NavigationController controller(f.root);
            controller.select(at(f.leaf1), false);

            expect(controller.keyPressed(pageDown));
            expect(controller.getMode() == NavigationController::Mode::Adjusting);

            expect(controller.keyPressed(up));
            expectEquals(f.leaf1.adjustCalls, 1);
            expectEquals(f.leaf1.lastDx, 0);
            expectEquals(f.leaf1.lastDy, 1);
            expect(! f.leaf1.lastFine);

            expect(controller.keyPressed(ctrlUp));
            expectEquals(f.leaf1.adjustCalls, 2);
            expect(f.leaf1.lastFine);
            expect(controller.getSelection() == at(f.leaf1));

            expect(controller.keyPressed(pageUp));
            expect(controller.getMode() == NavigationController::Mode::Navigating);
            expectEquals(f.leaf1.adjustEndedCalls, 1);
            expect(controller.getSelection() == at(f.leaf1));
        }

        beginTest("Escape leaves adjust mode and is not consumed while navigating");
        {
            RowFixture f;
            f.leaf0.adjustable = true;
            NavigationController controller(f.root);
            controller.select(at(f.leaf0), false);
            controller.keyPressed(pageDown);

            expect(controller.keyPressed(escape));
            expect(controller.getMode() == NavigationController::Mode::Navigating);
            expectEquals(f.leaf0.adjustEndedCalls, 1);
            expect(! controller.keyPressed(escape));
        }

        beginTest("Page Down on a non-adjustable leaf consumes the key and stays navigating");
        {
            RowFixture f;
            NavigationController controller(f.root);
            controller.select(at(f.leaf0), false);

            expect(controller.keyPressed(pageDown));
            expect(controller.getMode() == NavigationController::Mode::Navigating);
            expect(controller.getSelection() == at(f.leaf0));
        }

        beginTest("Tab walks declared order and stops at the last child; Shift+Tab walks back");
        {
            RowFixture f;
            NavigationController controller(f.root);
            controller.select(at(f.leaf0), false);

            expect(controller.keyPressed(tab));
            expect(controller.getSelection() == at(f.leaf1));
            expect(controller.keyPressed(tab));
            expect(controller.getSelection() == at(f.leaf2));
            expect(controller.keyPressed(tab));
            expect(controller.getSelection() == at(f.leaf2));
            expect(controller.keyPressed(shiftTab));
            expect(controller.getSelection() == at(f.leaf1));
        }

        beginTest("A hidden child is skipped by arrows and Tab");
        {
            RowFixture f;
            f.leaf1.setVisible(false);
            NavigationController controller(f.root);

            controller.select(at(f.leaf0), false);
            controller.keyPressed(right);
            expect(controller.getSelection() == at(f.leaf2));

            controller.select(at(f.leaf0), false);
            controller.keyPressed(tab);
            expect(controller.getSelection() == at(f.leaf2));
        }

        beginTest("A Transparent navigable's children are collected into its parent's level");
        {
            TestNode root   { Navigable::Role::Level, { 0, 0, 200, 100 } };
            TestNode level  { Navigable::Role::Level, { 0, 0, 200, 100 } };
            TestNode group  { Navigable::Role::Transparent, { 0, 0, 100, 50 } };
            TestNode first  { Navigable::Role::Leaf, { 0, 0, 20, 20 } };
            TestNode second { Navigable::Role::Leaf, { 40, 0, 20, 20 } };

            root.addChildComponent(level);
            level.addChildComponent(group);
            group.addChildComponent(first);
            group.addChildComponent(second);

            const auto children = level.getNavigationChildren();
            expectEquals((int) children.size(), 2);

            NavigationController controller(root);
            controller.select(at(level), false);
            controller.keyPressed(pageDown);
            expect(controller.getSelection() == at(first));
            controller.keyPressed(right);
            expect(controller.getSelection() == at(second));
        }

        beginTest("Sub-items are selected, moved between and adjusted");
        {
            TestNode root { Navigable::Role::Level, { 0, 0, 200, 100 } };
            TestNode host { Navigable::Role::Level, { 0, 0, 100, 50 } };
            host.subItems = { { 0, 0, 10, 10 }, { 30, 0, 10, 10 } };
            root.addChildComponent(host);

            NavigationController controller(root);
            controller.select(at(host), false);

            controller.keyPressed(pageDown);
            expect(controller.getSelection() == at(host, 0));
            controller.keyPressed(right);
            expect(controller.getSelection() == at(host, 1));

            controller.keyPressed(pageDown);
            expect(controller.getMode() == NavigationController::Mode::Adjusting);
            controller.keyPressed(right);
            expectEquals(host.subItemAdjustCalls, 1);
            expectEquals(host.lastSubItem, 1);
            expectEquals(host.lastDx, 1);
            expectEquals(host.lastDy, 0);
            expect(! host.lastFine);
        }

        beginTest("Enter activates and Alt+Enter activates the alternative, both inside a keyboard activation");
        {
            RowFixture f;
            NavigationController controller(f.root);
            controller.select(at(f.leaf0), false);

            expect(controller.keyPressed(enter));
            expectEquals(f.leaf0.activateCalls, 1);
            expect(f.leaf0.activationSawKeyboard);
            expect(! Navigable::isKeyboardActivationInProgress());

            f.leaf0.activationSawKeyboard = false;
            expect(controller.keyPressed(altEnter));
            expectEquals(f.leaf0.alternativeCalls, 1);
            expectEquals(f.leaf0.activateCalls, 1);
            expect(f.leaf0.activationSawKeyboard);
            expect(! Navigable::isKeyboardActivationInProgress());
        }

        beginTest("A key with nothing selected seeds the selection to the root");
        {
            RowFixture f;
            NavigationController controller(f.root);

            expect(controller.keyPressed(right));
            expect(controller.getSelection() == at(f.root));
            expect(controller.isRingVisible());
        }

        beginTest("A disabled controller consumes no key and shows no ring");
        {
            RowFixture f;
            NavigationController controller(f.root);
            controller.select(at(f.leaf0), false);
            controller.setEnabled(false);

            expect(! controller.keyPressed(right));
            expect(controller.getSelection() == at(f.leaf0));
            expect(! controller.isRingVisible());
        }

        beginTest("While enabled, a press on an adjustable leaf selects it into adjust mode");
        {
            RowFixture f;
            f.leaf1.adjustable = true;
            NavigationController controller(f.root);

            controller.mousePressed(&f.leaf1);
            expect(controller.getSelection() == at(f.leaf1));
            expect(controller.getMode() == NavigationController::Mode::Adjusting);
            expect(controller.isRingVisible());

            controller.mousePressed(&f.leaf0);
            expect(controller.getSelection() == at(f.leaf0));
            expect(controller.getMode() == NavigationController::Mode::Navigating);
            expectEquals(f.leaf1.adjustEndedCalls, 1);
        }

        beginTest("While disabled, a press selects without adjusting");
        {
            RowFixture f;
            f.leaf1.adjustable = true;
            NavigationController controller(f.root);
            controller.setEnabled(false);

            controller.mousePressed(&f.leaf1);
            expect(controller.getSelection() == at(f.leaf1));
            expect(controller.getMode() == NavigationController::Mode::Navigating);
        }

        beginTest("Only the root's own children are root children");
        {
            RowFixture f;
            NavigationController controller(f.root);

            expect(controller.isRootChild(at(f.level)));
            expect(! controller.isRootChild(at(f.leaf0)));
            expect(! controller.isRootChild(at(f.root)));
        }

        beginTest("revealInViewports centres the target, clamped at both ends of the content");
        {
            juce::Viewport viewport;
            juce::Component content;
            juce::Component target;

            viewport.setBounds(0, 0, 200, 100);
            content.setBounds(0, 0, 1000, 50);
            content.addAndMakeVisible(target);
            viewport.setViewedComponent(&content, false);

            const int half = viewport.getViewWidth() / 2;

            target.setBounds(500, 0, 10, 10);
            NavigationController::revealInViewports(target, target.getLocalBounds());
            expectEquals(viewport.getViewPositionX(), 505 - half);

            target.setBounds(20, 0, 10, 10);
            NavigationController::revealInViewports(target, target.getLocalBounds());
            expectEquals(viewport.getViewPositionX(), 0);

            target.setBounds(980, 0, 10, 10);
            NavigationController::revealInViewports(target, target.getLocalBounds());
            expectEquals(viewport.getViewPositionX(), 1000 - viewport.getViewWidth());
        }

        beginTest("Arrows move the modulation depth instead of the value while a modulator is armed");
        {
            RowFixture f;
            f.leaf1.adjustable = true;
            f.leaf1.armed = true;
            NavigationController controller(f.root);
            controller.select(at(f.leaf1), false);
            controller.keyPressed(pageDown);

            expect(controller.keyPressed(up));
            expectEquals(f.leaf1.modulationCalls, 1);
            expectEquals(f.leaf1.lastModulationSteps, 1);
            expectEquals(f.leaf1.adjustCalls, 0);
        }

        beginTest("a manual interceptor replaces activation");
        {
            RowFixture f;
            f.leaf1.adjustable = true;
            NavigationController controller(f.root);

            int calls = 0;
            bool lastAlternative = true;
            juce::Component* lastTarget = nullptr;
            bool consume = true;

            controller.manualInterceptor = [&](juce::Component& target, const bool alternative)
            {
                ++calls;
                lastTarget = &target;
                lastAlternative = alternative;
                return consume;
            };

            controller.select(at(f.leaf0), false);
            expect(controller.keyPressed(enter));
            expectEquals(calls, 1);
            expect(lastTarget == &f.leaf0);
            expect(! lastAlternative);
            expectEquals(f.leaf0.activateCalls, 0);

            expect(controller.keyPressed(altEnter));
            expectEquals(calls, 2);
            expect(lastAlternative);
            expectEquals(f.leaf0.alternativeCalls, 0);

            consume = false;
            expect(controller.keyPressed(enter));
            expectEquals(f.leaf0.activateCalls, 1);

            controller.select(at(f.leaf1), false);
            controller.keyPressed(pageDown);
            expect(controller.getMode() == NavigationController::Mode::Navigating);
            expectEquals(f.leaf1.adjustEndedCalls, 0);

            // The level remembers leaf1, selected last, so stepping in lands there.
            controller.select(at(f.level), false);
            expect(controller.keyPressed(pageDown));
            expect(controller.getSelection() == at(f.leaf1));
        }

        beginTest("NavigationStep::pixels is the key step, divided by the fine ratio under Ctrl");
        {
            expectEquals(NavigationStep::pixels(false), (float) Constants::navigationKeyStepPixels);
            expectEquals(NavigationStep::pixels(true),
                         (float) Constants::navigationKeyStepPixels / (float) Constants::ctrlFineDragRatio);
        }

        beginTest("NavigationStep::isDiscrete is true only for whole intervals of at least one");
        {
            expect(NavigationStep::isDiscrete({ 0.0f, 10.0f, 1.0f }));
            expect(! NavigationStep::isDiscrete({ 0.0f, 10.0f, 0.0f }));
            expect(! NavigationStep::isDiscrete({ 0.0f, 10.0f, 0.01f }));
        }

        beginTest("NavigationStep::discreteStep moves one interval and clamps at the end");
        {
            const juce::NormalisableRange<float> range { 0.0f, 10.0f, 1.0f };
            expectWithinAbsoluteError(NavigationStep::discreteStep(range, 0.5f, 1), 0.6f, 1.0e-6f);
            expectWithinAbsoluteError(NavigationStep::discreteStep(range, 1.0f, 1), 1.0f, 1.0e-6f);
        }
    }
};

static NavigationTests navigationTests;
