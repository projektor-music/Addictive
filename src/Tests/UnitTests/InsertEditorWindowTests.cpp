/*
  ==============================================================================

    InsertEditorWindowTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Generate/Overtone/Units/InsertSlotComponent.h"
#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Graphics/Components/General/FloatingWindowComponent.h"
#include "Graphics/Components/General/HeaderComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "PluginProcessor.h"
#include "StubInsertLibrary.h"

//==============================================================================

/**
    Covers the seam between an insert slot and the floating layer: that a click in the preview band
    opens one editor and only one, that the editor dies with the effect it edits, and that a window
    can be reached and left from the keyboard.

    **The gesture is the preview band, and it is driven as a real mouseUp.** The header carried a
    pop-out caret until 2026-09-10, and these cases used to press it; the band replaced it because
    two controls for one action was one too many in an 18px strip. Driving the click rather than
    calling openExpandedEditor() is the 2026-09-03 lesson -- a path no test takes is the path that
    crashes the first time a user takes it.

    **"One editor, not two" is the case with the most ways to go wrong.** A slot keeps no pointer to
    its window on purpose -- its face is rebuilt whenever its occupant changes, and the user can
    close the window behind its back -- so it asks the layer who owns what, every time. A slot that
    remembered instead would open a second window after any of those, or raise a dangling one.

    **The editor dies with the effect.** Removing an effect while its editor is open has to close the
    editor, because an editor for an effect that is no longer placed is a control surface for
    nothing. It is checked at the slot level rather than through the layer's owner sweep, since the
    slot is still perfectly visible -- nothing about the tab changed.

    **Whether keyboard focus actually lands is not testable here**, and is stated rather than skipped:
    `juce::Component::grabKeyboardFocus()` does nothing without a window peer, and a test hierarchy
    has none. What is held instead is that the shortcut knows whether it has a target, that a window
    is focusable, and that it is a keyboard focus container -- which is the whole of what makes tab
    traversal stay inside it.

    Deliberately not covered: what an editor CONTAINS. The library ships none, so every case here
    opens a placeholder; the remap's own editor arrives with the remap.
*/
class InsertEditorWindowTests : public juce::UnitTest
{
public:
    InsertEditorWindowTests() : juce::UnitTest("InsertEditorWindow", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        beginTest("the preview band opens one editor, and clicking it again raises that one");
        {
            Fixture fixture;
            fixture.placeEffectWithEditor();

            auto& slot = fixture.buildSlot();

            clickPreview(slot);
            expectEquals(fixture.layer.getWindowCount(), 1, "the preview band opened nothing");

            const auto id = fixture.layer.findWindowForOwner(&slot);
            expect(id != FloatingLayerComponent::invalidWindowId, "the window has no owner");

            // Clicked again. A slot that remembered its window rather than asking the layer would
            // open a second one here, or raise a pointer the user had already closed.
            clickPreview(slot);
            expectEquals(fixture.layer.getWindowCount(), 1, "clicking the band twice opened two editors");
            expectEquals(fixture.layer.findWindowForOwner(&slot), id, "the window was replaced, not raised");
        }

        beginTest("an effect with no expanded editor opens nothing from its band");
        {
            Fixture fixture;

            // The band is still there and still the right size -- what an effect with nothing to
            // open loses is the ACTION, not the layout.
            fixture.library.addSimple(1, "Plain");
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildSlot();

            expect(! slot.getPreviewBounds().isEmpty(), "the band vanished, which is a second layout");

            clickPreview(slot);

            expectEquals(fixture.layer.getWindowCount(), 0, "an effect with no editor opened one");
        }

        beginTest("closing the editor and clicking again opens a fresh one");
        {
            Fixture fixture;
            fixture.placeEffectWithEditor();

            auto& slot = fixture.buildSlot();

            clickPreview(slot);
            const auto first = fixture.layer.findWindowForOwner(&slot);

            fixture.layer.close(first);
            expectEquals(fixture.layer.getWindowCount(), 0);

            clickPreview(slot);

            expectEquals(fixture.layer.getWindowCount(), 1, "the band stopped working after a close");
            expect(fixture.layer.findWindowForOwner(&slot) != first,
                   "a closed window's id came back, so ids are being reused");
        }

        beginTest("removing the effect closes its editor");
        {
            Fixture fixture;
            fixture.placeEffectWithEditor();

            auto& slot = fixture.buildSlot();

            clickPreview(slot);
            expectEquals(fixture.layer.getWindowCount(), 1);

            // The slot is still perfectly visible, so the layer's owner sweep would not touch this
            // window -- the slot has to close it because the thing it edits is gone.
            auto* close = closeButtonOf(slot);
            expect(close != nullptr, "the slot has no remove button");

            if (close != nullptr && close->onClick != nullptr)
                close->onClick();

            fixture.layer.handleUpdateNowIfNeeded();

            expect(slot.isEmpty(), "the effect was not removed");
            expectEquals(fixture.layer.getWindowCount(), 0,
                         "the editor outlived the effect it was editing");
        }

        beginTest("replacing the effect closes the old one's editor too");
        {
            Fixture fixture;
            fixture.placeEffectWithEditor();

            auto& slot = fixture.buildSlot();

            clickPreview(slot);
            expectEquals(fixture.layer.getWindowCount(), 1);

            // Placed over, rather than removed first. The editor belongs to the effect that was
            // there, not to the slot, so it must not survive into the new occupant.
            InsertDescription other;
            other.name = "Other";
            other.targets = { true, true, true };
            other.hasExpandedEditor = true;
            fixture.library.add(2, other);

            fixture.chain.place(blockUnderTest, 2);

            // The slot learns about an outside change through its watch, which polls at a quarter of
            // the watcher's rate -- so the tick has to be driven that many times to be sure it ran.
            for (int tick = 0; tick < 8; ++tick)
                fixture.watcher.timerCallback();

            fixture.layer.handleUpdateNowIfNeeded();

            expectEquals(fixture.layer.getWindowCount(), 0,
                         "the replaced effect's editor survived into its successor");
        }

        beginTest("Escape closes a focused window, and other keys pass through it");
        {
            juce::Component parent;
            parent.setSize(1200, 700);
            parent.setVisible(true);

            FloatingLayerComponent layer;
            parent.addAndMakeVisible(layer);
            layer.setBounds(parent.getLocalBounds());

            const auto id = layer.open(std::make_unique<juce::Component>(), "Editor", nullptr);
            auto* window = layer.getWindow(id);

            expect(window != nullptr);

            if (window == nullptr)
                return;

            // Refused rather than swallowed, so a window never eats a shortcut its content wants.
            expect(! window->keyPressed(juce::KeyPress('a')), "a window swallowed an unrelated key");
            expectEquals(layer.getWindowCount(), 1);

            expect(window->keyPressed(FloatingWindowComponent::closeKey()),
                   "Escape was not handled by the window");

            layer.handleUpdateNowIfNeeded();

            expectEquals(layer.getWindowCount(), 0, "Escape did not close the window");
        }

        beginTest("the focus shortcut answers whether it has anywhere to go");
        {
            juce::Component parent;
            parent.setSize(1200, 700);
            parent.setVisible(true);

            FloatingLayerComponent layer;
            parent.addAndMakeVisible(layer);
            layer.setBounds(parent.getLocalBounds());

            // Nothing open: the shortcut has nowhere to go and must say so rather than pretending,
            // because the editor returns that answer as "I did not handle this key".
            expect(! layer.toggleWindowFocus(), "the shortcut claimed to focus a window that is not there");

            layer.open(std::make_unique<juce::Component>(), "Editor", nullptr);

            expect(layer.toggleWindowFocus(), "the shortcut did not act on an open window");

            // **Whether focus actually LANDS is not headless-testable, and is not skipped quietly.**
            // juce::Component::grabKeyboardFocus() does nothing without a window peer, and a test
            // hierarchy has none -- the same peer requirement that made isShowing() the wrong
            // predicate for the layer's own owner check. What can be held here is that the shortcut
            // knows whether it has a target; that the window is focusABLE and is a focus container
            // is the case below; and the round trip itself is owed a manual check.
        }

        beginTest("a window keeps tab traversal inside itself");
        {
            FloatingWindowComponent window(ConfigKeys::FloatingWindow,
                                           std::make_unique<juce::Component>(), "Editor");

            // Asserted as the CONTAINER TYPE rather than by walking a traversal, because that is the
            // whole of what makes it true -- JUCE's traverser reads this flag, and a window that is
            // not one is a hole in the editor's navigation with nothing else to say so.
            expect(window.isKeyboardFocusContainer(),
                   "a window does not keep tab traversal inside itself");
            expect(window.getWantsKeyboardFocus(), "a window cannot be focused at all");
        }
    }

private:
    /** Which block every case drives. Not block 0, so an index confused with a position shows up. */
    static constexpr int blockUnderTest = 2;

    /** A processor, its registries, a chain, a stub library, a layer, and a parent to host them. */
    struct Fixture
    {
        Fixture()
            : watcher(processor.getDomainStateRegistry()),
              chain(processor.getDomainStateRegistry(), processor.getParameterRegistry())
        {
            parent.setSize(1200, 700);
            parent.setVisible(true);
            parent.addAndMakeVisible(layer);
            layer.setBounds(parent.getLocalBounds());
        }

        /** Places an effect that declares an expanded editor, so its band has something to open. */
        void placeEffectWithEditor()
        {
            InsertDescription remap;

            remap.name = "Remap";
            remap.targets = { true, true, true };
            remap.hasExpandedEditor = true;

            library.add(1, remap);
            chain.place(blockUnderTest, 1);
        }

        /** Builds the slot inside the parent, with the layer to open editors in. */
        InsertSlotComponent& buildSlot()
        {
            slot = std::make_unique<InsertSlotComponent>(ConfigKeys::InsertSlotComponent,
                                                         blockUnderTest, chain,
                                                         processor.getParameterRegistry(),
                                                         processor.getDomainStateRegistry(),
                                                         watcher, library, &layer);

            parent.addAndMakeVisible(slot.get());
            slot->setBounds(0, 0, 175, 76);

            return *slot;
        }

        AddictiveAudioProcessor processor;
        DomainStateWatcher watcher;
        HarmonicChainState chain;
        StubInsertLibrary library;
        juce::Component parent;
        FloatingLayerComponent layer;
        std::unique_ptr<InsertSlotComponent> slot;
    };

    /** The button labelled `label` anywhere under `parent`, or nullptr. */
    static ButtonTextComponent* buttonLabelled(juce::Component& parent, const juce::String& label)
    {
        for (auto* child : parent.getChildren())
        {
            if (! child->isVisible())
                continue;

            if (auto* button = dynamic_cast<ButtonTextComponent*>(child))
                if (button->getLabel() == label)
                    return button;

            if (auto* found = buttonLabelled(*child, label))
                return found;
        }

        return nullptr;
    }

    /** Clicks the centre of the slot's preview band, which is what opens an expanded editor. */
    static void clickPreview(InsertSlotComponent& slot)
    {
        const auto centre = slot.getPreviewBounds().getCentre().toFloat();

        const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(),
                                     centre, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     &slot, &slot, juce::Time::getCurrentTime(),
                                     centre, juce::Time::getCurrentTime(), 1, false);

        slot.mouseUp(event);
    }

    /** The slot's remove button. */
    static ButtonTextComponent* closeButtonOf(juce::Component& slot)
    {
        return buttonLabelled(slot, "X");
    }
};

static InsertEditorWindowTests insertEditorWindowTests;
