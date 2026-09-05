/*
  ==============================================================================

    FloatingWindowTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Graphics/Components/General/FloatingWindowComponent.h"
#include "Graphics/Components/General/HeaderComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

/**
    Covers one floating window: where it puts the content it hosts, what moves it, what does not, and
    what happens when it is closed.

    **The two drag cases are a pair and only mean something together.** That the title bar moves the
    window is half the claim; that a header BUTTON does not is the other half, and it is the half that
    breaks silently -- a press on close that also dragged would leave the window somewhere else the
    moment it was dismissed, which reads as the window running away rather than as a bug.

    **Closing is a REQUEST, and that is a correctness claim rather than a design note.** The window
    does not own itself, so closing from inside its own button handler would destroy the button while
    its click -- and the base class's trailing repaint -- were still on the stack. That is exactly the
    shape of the plugin's only crash bug. The case here drives the button and then forces the layer's
    deferred close through, which is the whole path.

    Deliberately not covered: how a window LOOKS -- the screenshot baseline carries that -- and the
    resize gesture itself, which is `juce::ResizableCornerComponent`'s contract. What is tested here
    is the constrainer the window hands it, since choosing the wrong minimum is this class's mistake
    to make and JUCE's to obey.
*/
class FloatingWindowTests : public juce::UnitTest
{
public:
    FloatingWindowTests() : juce::UnitTest("FloatingWindow", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        beginTest("content is placed inside the content band, clear of the title bar");
        {
            auto content = std::make_unique<juce::Component>();
            auto* raw = content.get();

            FloatingWindowComponent window(ConfigKeys::FloatingWindow, std::move(content), "Editor");
            window.setBounds(0, 0, 520, 300);

            expect(window.getContent() == raw, "the window did not keep the content it was given");

            // Below the title bar, and inside the window's own border on every side. Asserted as
            // containment rather than as exact numbers, because the header height and the padding
            // are config values and this case is about the RELATIONSHIP, not about their values.
            expect(raw->getY() > 0, "the content was laid out over the title bar");
            expect(window.getLocalBounds().contains(raw->getBounds()),
                   "the content was laid out outside the window");
            expect(raw->getWidth() > 0 && raw->getHeight() > 0, "the content got no room at all");
        }

        beginTest("dragging the title bar moves the window; dragging a button does not");
        {
            juce::Component parent;
            parent.setSize(1200, 700);
            parent.setVisible(true);

            FloatingWindowComponent window(ConfigKeys::FloatingWindow,
                                           std::make_unique<juce::Component>(), "Editor");
            parent.addAndMakeVisible(window);
            window.setBounds(100, 100, 520, 300);

            auto* strip = headerOf(window);
            expect(strip != nullptr, "the window has no title bar");

            if (strip == nullptr)
                return;

            const auto before = window.getPosition();

            dragFrom(window, *strip, { 40, 40 });

            expect(window.getPosition() != before, "dragging the title bar did not move the window");

            // The other half, and the half that breaks silently: a press on close that also dragged
            // would leave the window somewhere else the moment it was dismissed.
            const auto afterTitleDrag = window.getPosition();
            auto* close = closeButtonOf(*strip);

            expect(close != nullptr, "the window has no close button");

            if (close != nullptr)
            {
                dragFrom(window, *close, { 40, 40 });

                expectEquals(window.getPosition().toString(), afterTitleDrag.toString(),
                             "dragging the close button moved the window");
            }
        }

        beginTest("a drag that begins on the content does not move the window either");
        {
            juce::Component parent;
            parent.setSize(1200, 700);
            parent.setVisible(true);

            auto content = std::make_unique<juce::Component>();
            auto* raw = content.get();

            FloatingWindowComponent window(ConfigKeys::FloatingWindow, std::move(content), "Editor");
            parent.addAndMakeVisible(window);
            window.setBounds(100, 100, 520, 300);

            const auto before = window.getPosition();

            // The window listens on its own children, so without the title-bar test every drag
            // inside an editor would drag the window out from under the pointer.
            dragFrom(window, *raw, { 60, 60 });

            expectEquals(window.getPosition().toString(), before.toString(),
                         "a drag on the content moved the window");
        }

        beginTest("the window's constrainer refuses a size below the configured minimum");
        {
            const auto& config = ConfigFactory::getInstance()
                                     .getFloatingWindowConfig(ConfigKeys::FloatingWindow);

            FloatingWindowComponent window(ConfigKeys::FloatingWindow,
                                           std::make_unique<juce::Component>(), "Editor");
            window.setBounds(0, 0, 520, 300);

            // Driven through the constrainer the window hands its grip, which is what JUCE actually
            // consults -- the grip's own gesture is JUCE's contract, not this class's.
            window.getConstrainer().setBoundsForComponent(&window, { 0, 0, 10, 10 },
                                                          false, false, true, true);

            expect(window.getWidth() >= config.getMinWidth(), "a resize went below the minimum width");
            expect(window.getHeight() >= config.getMinHeight(), "a resize went below the minimum height");

            // And it CLAMPED rather than inverting, which is the failure a missing constrainer gives.
            expect(window.getWidth() > 0 && window.getHeight() > 0, "a resize inverted the window");
        }

        beginTest("the close button asks its owner, and the layer destroys the content");
        {
            juce::Component parent;
            parent.setSize(1200, 700);
            parent.setVisible(true);

            FloatingLayerComponent layer;
            parent.addAndMakeVisible(layer);
            layer.setBounds(parent.getLocalBounds());

            bool contentDestroyed = false;

            const auto id = layer.open(std::make_unique<DestructionWatcher>(contentDestroyed),
                                       "Editor", nullptr);

            auto* window = layer.getWindow(id);
            expect(window != nullptr);

            if (window == nullptr)
                return;

            auto* strip = headerOf(*window);
            auto* close = strip != nullptr ? closeButtonOf(*strip) : nullptr;

            expect(close != nullptr, "the window has no close button");

            if (close != nullptr && close->onClick != nullptr)
                close->onClick();

            // NOT closed yet, and that is the point rather than a lag: destroying the window inside
            // its own button's click would take the button and its trailing repaint with it.
            expectEquals(layer.getWindowCount(), 1, "the window closed synchronously from its own button");
            expect(! contentDestroyed);

            layer.handleUpdateNowIfNeeded();

            expectEquals(layer.getWindowCount(), 0, "the deferred close never ran");
            expect(contentDestroyed, "closing the window did not destroy its content");
        }

        beginTest("pressing a window raises it above the one on top of it");
        {
            juce::Component parent;
            parent.setSize(1200, 700);
            parent.setVisible(true);

            FloatingLayerComponent layer;
            parent.addAndMakeVisible(layer);
            layer.setBounds(parent.getLocalBounds());

            const auto first = layer.open(std::make_unique<juce::Component>(), "First", nullptr);
            layer.open(std::make_unique<juce::Component>(), "Second", nullptr);

            auto* window = layer.getWindow(first);
            expect(window != nullptr);

            if (window == nullptr)
                return;

            // Pressed on the CONTENT, not the title bar: clicking anywhere in a window is what says
            // "work in this one", and requiring the bar would sink the window you are editing.
            pressOn(*window, *window, { 200, 200 });

            expect(layer.getChildComponent(layer.getNumChildComponents() - 1) == window,
                   "pressing a window did not raise it");
        }
    }

private:
    /** Content that records its own destruction, so "closing destroys the content" is observable. */
    struct DestructionWatcher  : public juce::Component
    {
        explicit DestructionWatcher(bool& flagToSet) : flag(flagToSet) {}
        ~DestructionWatcher() override { flag = true; }

        bool& flag;
    };

    /** `window`'s title bar, or nullptr. */
    static HeaderComponent* headerOf(juce::Component& window)
    {
        for (auto* child : window.getChildren())
            if (auto* header = dynamic_cast<HeaderComponent*>(child))
                return header;

        return nullptr;
    }

    /** The close button on `strip`, or nullptr. */
    static ButtonTextComponent* closeButtonOf(juce::Component& strip)
    {
        for (auto* child : strip.getChildren())
            if (auto* button = dynamic_cast<ButtonTextComponent*>(child))
                if (button->getLabel() == "X")
                    return button;

        return nullptr;
    }

    /** Presses `source` at its centre, routed to `window` the way a child's event would be. */
    static void pressOn(FloatingWindowComponent& window, juce::Component& source,
                        const juce::Point<int> delta)
    {
        juce::ignoreUnused(delta);

        window.mouseDown(makeEvent(source, source.getLocalBounds().getCentre().toFloat()));
    }

    /** Presses `source` at its centre and drags by `delta`. */
    static void dragFrom(FloatingWindowComponent& window, juce::Component& source,
                         const juce::Point<int> delta)
    {
        const auto start = source.getLocalBounds().getCentre().toFloat();

        window.mouseDown(makeEvent(source, start));
        window.mouseDrag(makeEvent(source, start + delta.toFloat()));
    }

    /**
        A mouse event whose original component is `source`.

        Built by hand rather than through juce::Desktop, because the whole point of the two drag
        cases is WHICH component the press began on -- and that is what `originalComponent` carries.
    */
    static juce::MouseEvent makeEvent(juce::Component& source, const juce::Point<float> position)
    {
        return { juce::Desktop::getInstance().getMainMouseSource(),
                 position, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                 &source, &source, juce::Time::getCurrentTime(),
                 position, juce::Time::getCurrentTime(), 1, false };
    }
};

static FloatingWindowTests floatingWindowTests;
