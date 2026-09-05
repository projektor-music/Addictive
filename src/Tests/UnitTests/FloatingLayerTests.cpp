/*
  ==============================================================================

    FloatingLayerTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

/**
    Covers the overlay every floating window lives in: that it is invisible and inert when empty,
    where it puts a window, which window a click reaches, and what happens to a window whose owner
    goes away.

    **The mouse-transparency case is the one that would hurt most.** The layer covers the entire
    editor, so getting `setInterceptsMouseClicks()` backwards makes the whole plugin unclickable --
    every panel, every knob, everything. It is also the cheapest thing here to check, which is a good
    reason to check it first rather than to trust it.

    The placement and clamping rules are tested as ARITHMETIC through the two pure statics, swept
    across sizes rather than sampled at one, which is the same split the chain strip's slot division
    already makes. A component-level case still runs, because the arithmetic can be perfect while
    nothing calls it.

    Deliberately not covered: how a window looks or what it hosts. Neither exists yet -- the window
    itself is built separately, and this layer hosts a bare container until it arrives.
*/
class FloatingLayerTests : public juce::UnitTest
{
public:
    FloatingLayerTests() : juce::UnitTest("FloatingLayer", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        beginTest("an empty layer lets every click through to what is beneath it");
        {
            juce::Component parent;
            parent.setSize(editorWidth, editorHeight);
            parent.setVisible(true);

            FloatingLayerComponent layer;
            parent.addAndMakeVisible(layer);
            layer.setBounds(parent.getLocalBounds());

            // Asked of the layer itself rather than of a simulated click, because that is the flag
            // whose being wrong makes the entire plugin unclickable -- and a hit test through a
            // parent would only prove it at the points the test happened to pick.
            expect(! layer.hitTest(10, 10), "the layer swallows clicks where it has no window");
            expect(! layer.hitTest(editorWidth - 10, editorHeight - 10),
                   "the layer swallows clicks where it has no window");
            expectEquals(layer.getWindowCount(), 0);
        }

        beginTest("the first window is centred, and each one after it cascades");
        {
            const auto layerSize = juce::Rectangle<int>(0, 0, editorWidth, editorHeight);
            const auto windowSize = juce::Rectangle<int>(0, 0, 520, 300);
            constexpr int step = 28;

            const auto first = FloatingLayerComponent::cascadePosition(layerSize, windowSize, 0, step);

            expectEquals(first.x, (editorWidth - 520) / 2, "the first window is not centred");
            expectEquals(first.y, (editorHeight - 300) / 2, "the first window is not centred");

            const auto second = FloatingLayerComponent::cascadePosition(layerSize, windowSize, 1, step);

            expectEquals(second.x - first.x, step, "the second window did not cascade");
            expectEquals(second.y - first.y, step, "the second window did not cascade");
        }

        beginTest("a cascade wraps back rather than marching off the edge");
        {
            const auto layerSize = juce::Rectangle<int>(0, 0, editorWidth, editorHeight);
            const auto windowSize = juce::Rectangle<int>(0, 0, 520, 300);
            constexpr int step = 28;

            const auto first = FloatingLayerComponent::cascadePosition(layerSize, windowSize, 0, step);

            // Swept rather than sampled: the claim is that NO index ever leaves the layer, and one
            // index that happens to fit says nothing about the twentieth.
            for (int index = 0; index < 200; ++index)
            {
                const auto position = FloatingLayerComponent::cascadePosition(layerSize, windowSize,
                                                                             index, step);

                expect(position.x >= first.x && position.y >= first.y,
                       "a cascade step went back past the centre");
                expect(position.x + windowSize.getWidth() <= layerSize.getWidth()
                           && position.y + windowSize.getHeight() <= layerSize.getHeight(),
                       "window " + juce::String(index) + " cascaded off the layer");
            }

            // And it does come back, rather than every index past the first few sharing one corner.
            expect(FloatingLayerComponent::cascadePosition(layerSize, windowSize, 1, step)
                       != FloatingLayerComponent::cascadePosition(layerSize, windowSize, 2, step),
                   "two consecutive windows landed in the same place");
        }

        beginTest("a window dragged toward an edge keeps its title bar reachable");
        {
            const auto layerSize = juce::Rectangle<int>(0, 0, editorWidth, editorHeight);
            constexpr int titleBar = 22;

            // Hard against every edge in turn. What must survive is the TITLE BAR, not the frame:
            // clamping the whole frame would make a window bigger than the editor unmovable.
            const auto offLeft = FloatingLayerComponent::clampToLayer({ -5000, 100, 520, 300 },
                                                                     layerSize, titleBar);
            expect(offLeft.getRight() >= titleBar, "a window dragged left became unreachable");

            const auto offRight = FloatingLayerComponent::clampToLayer({ 5000, 100, 520, 300 },
                                                                      layerSize, titleBar);
            expect(offRight.getX() <= layerSize.getRight() - titleBar,
                   "a window dragged right became unreachable");

            const auto offTop = FloatingLayerComponent::clampToLayer({ 100, -5000, 520, 300 },
                                                                    layerSize, titleBar);
            expectEquals(offTop.getY(), 0, "a window's title bar was allowed above the editor");

            const auto offBottom = FloatingLayerComponent::clampToLayer({ 100, 5000, 520, 300 },
                                                                       layerSize, titleBar);
            expect(offBottom.getY() <= layerSize.getBottom() - titleBar,
                   "a window dragged down became unreachable");

            // A window LARGER than the layer must still be movable, which is the case a whole-frame
            // clamp gets wrong.
            const auto huge = FloatingLayerComponent::clampToLayer({ 40, 40, 5000, 5000 },
                                                                  layerSize, titleBar);
            expectEquals(huge.getWidth(), 5000, "clamping resized a window");
            expect(huge.getY() >= 0 && huge.getY() <= layerSize.getBottom() - titleBar);
        }

        beginTest("open, front, and close behave through the component itself");
        {
            juce::Component parent;
            parent.setSize(editorWidth, editorHeight);
            parent.setVisible(true);

            FloatingLayerComponent layer;
            parent.addAndMakeVisible(layer);
            layer.setBounds(parent.getLocalBounds());

            const auto first = layer.open(std::make_unique<juce::Component>(), "First", nullptr);
            const auto second = layer.open(std::make_unique<juce::Component>(), "Second", nullptr);

            expectEquals(layer.getWindowCount(), 2);
            expect(first != second, "two windows share an id");
            expect(first != FloatingLayerComponent::invalidWindowId);

            // Now that it has a window, the layer must accept clicks over that window -- the
            // transparency is per-point, not blanket.
            auto* window = layer.getWindow(first);
            expect(window != nullptr);

            if (window != nullptr)
                expect(layer.getComponentAt(window->getBounds().getCentre()) != nullptr,
                       "a click over a window found nothing");

            // JUCE's child order IS the z-order, so the frontmost window is the last child. Asserted
            // through that rather than through a simulated click, because a click only proves the
            // order at the point it lands.
            layer.bringToFront(first);
            expect(layer.getChildComponent(layer.getNumChildComponents() - 1) == layer.getWindow(first),
                   "bringToFront did not raise the window");

            layer.bringToFront(second);
            expect(layer.getChildComponent(layer.getNumChildComponents() - 1) == layer.getWindow(second),
                   "bringToFront did not raise the other window either");

            layer.close(first);
            expectEquals(layer.getWindowCount(), 1);
            expect(layer.getWindow(first) == nullptr, "a closed window is still reachable");

            // The normal case, not an error: a caller holding an id cannot know the user did not
            // close the window first.
            layer.close(first);
            expectEquals(layer.getWindowCount(), 1, "closing twice removed a second window");

            layer.closeAll();
            expectEquals(layer.getWindowCount(), 0);
        }

        beginTest("a null content is refused rather than opening an empty window");
        {
            FloatingLayerComponent layer;
            layer.setSize(editorWidth, editorHeight);

            expectEquals(layer.open(nullptr, "Nothing", nullptr),
                         FloatingLayerComponent::invalidWindowId);
            expectEquals(layer.getWindowCount(), 0);
        }

        beginTest("a window closes when its owner stops showing, and does not come back");
        {
            juce::Component parent;
            parent.setSize(editorWidth, editorHeight);
            parent.setVisible(true);

            // A stand-in for a tab: a panel that is shown and hidden, with the window's owner inside
            // it. The owner itself is never touched -- what changes is whether it is SHOWING, which
            // is exactly what a tab switch does to everything inside the tab.
            juce::Component tab;
            juce::Component owner;

            parent.addAndMakeVisible(tab);
            tab.setBounds(parent.getLocalBounds());
            tab.addAndMakeVisible(owner);
            owner.setBounds(0, 0, 100, 100);

            FloatingLayerComponent layer;
            parent.addAndMakeVisible(layer);
            layer.setBounds(parent.getLocalBounds());

            layer.open(std::make_unique<juce::Component>(), "Editor", &owner);
            expectEquals(layer.getWindowCount(), 1);

            layer.closeWindowsWithHiddenOwner();
            expectEquals(layer.getWindowCount(), 1, "a showing owner's window was closed");

            tab.setVisible(false);
            layer.closeWindowsWithHiddenOwner();
            expectEquals(layer.getWindowCount(), 0, "a hidden owner's window survived");

            // The settled behaviour, asserted directly: it does NOT come back on returning to the
            // tab. The developer chose that over restoring, so nothing may quietly restore it.
            tab.setVisible(true);
            layer.closeWindowsWithHiddenOwner();
            expectEquals(layer.getWindowCount(), 0, "a window came back when its tab did");
        }

        beginTest("a window outlives an owner that was never set, and dies with one that is deleted");
        {
            juce::Component parent;
            parent.setSize(editorWidth, editorHeight);
            parent.setVisible(true);

            FloatingLayerComponent layer;
            parent.addAndMakeVisible(layer);
            layer.setBounds(parent.getLocalBounds());

            // Null is "belongs to nothing", not "orphaned" -- open() takes it on purpose.
            layer.open(std::make_unique<juce::Component>(), "Ownerless", nullptr);
            layer.closeWindowsWithHiddenOwner();
            expectEquals(layer.getWindowCount(), 1, "an ownerless window was treated as orphaned");

            {
                auto owner = std::make_unique<juce::Component>();
                parent.addAndMakeVisible(owner.get());
                owner->setBounds(0, 0, 10, 10);

                layer.open(std::make_unique<juce::Component>(), "Owned", owner.get());
                expectEquals(layer.getWindowCount(), 2);
            }

            // The owner is gone. A SafePointer is what makes this a detectable state rather than a
            // dangling read -- an insert slot's face is rebuilt whenever its occupant changes, so an
            // owner disappearing under a window is a live hazard rather than a hypothetical one.
            layer.closeWindowsWithHiddenOwner();
            expectEquals(layer.getWindowCount(), 1, "a deleted owner's window survived");
        }

        beginTest("finding a window by owner is what stops a second one opening");
        {
            juce::Component parent;
            parent.setSize(editorWidth, editorHeight);
            parent.setVisible(true);
            juce::Component owner;
            parent.addAndMakeVisible(owner);
            owner.setBounds(0, 0, 10, 10);

            FloatingLayerComponent layer;
            parent.addAndMakeVisible(layer);
            layer.setBounds(parent.getLocalBounds());

            expectEquals(layer.findWindowForOwner(&owner), FloatingLayerComponent::invalidWindowId);

            const auto id = layer.open(std::make_unique<juce::Component>(), "Editor", &owner);

            expectEquals(layer.findWindowForOwner(&owner), id);
            expectEquals(layer.findWindowForOwner(nullptr), FloatingLayerComponent::invalidWindowId,
                         "null matched a window");
        }

        beginTest("shrinking the editor re-clamps the windows already open");
        {
            juce::Component parent;
            parent.setSize(editorWidth, editorHeight);
            parent.setVisible(true);

            FloatingLayerComponent layer;
            parent.addAndMakeVisible(layer);
            layer.setBounds(parent.getLocalBounds());

            const auto id = layer.open(std::make_unique<juce::Component>(), "Editor", nullptr);
            auto* window = layer.getWindow(id);

            expect(window != nullptr);

            if (window == nullptr)
                return;

            // Dragged hard into the bottom-right, then the editor shrinks under it. Nothing the user
            // did put the window out of reach -- the resize did.
            window->setTopLeftPosition(editorWidth - 60, editorHeight - 60);
            layer.setBounds(0, 0, editorWidth / 3, editorHeight / 3);

            expect(window->getY() <= layer.getHeight() - 1,
                   "a window's title bar was left below a shrunken editor");
            expect(window->getRight() >= 1, "a window was left off the left of a shrunken editor");
        }
    }

private:
    /** The reference editor size every case works at. Wide enough for several cascade steps. */
    static constexpr int editorWidth = 1200;
    static constexpr int editorHeight = 700;
};

static FloatingLayerTests floatingLayerTests;
