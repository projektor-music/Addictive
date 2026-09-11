/*
  ==============================================================================

    InsertSlotTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Generate/Overtone/Units/EffectsStripComponent.h"
#include "Generate/Overtone/Units/InsertSlotComponent.h"
#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Graphics/Components/General/HeaderComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/MenuItemComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "PluginProcessor.h"
#include "StubInsertLibrary.h"

//==============================================================================

/**
    Covers an insert slot's two faces and the writes each of them makes.

    The face is where the chain becomes readable, so most of what can go wrong here is invisible to
    every other suite: a toggle bound to the wrong target, a depth field bound to the wrong block, a
    column drawn for a target the effect cannot reach. Every case therefore identifies a control by
    what its own parameter or target says it is, never by child order.

    **The empty state has no children at all**, which is a claim as much as a rendering: a slot with
    an invisible control in it would still take the click that is supposed to open the picker. So the
    empty cases assert the absence of children rather than their invisibility.

    **The empty state's square is fixed and the slot's rectangle is not**, so the geometry cases
    sweep the slot across sizes and shapes rather than asserting once at a comfortable one.

    **The picker is anchored on the square, not on the slot**, so the case here asserts where it
    opens rather than how wide it is. That an anchor's width is only a floor is `MenuListComponent`'s
    own property and is pinned in its own suite, where a regression in it belongs.

    **The occupied face is three bands and the preview takes the slack**, so the layout cases sweep
    the slot's HEIGHT rather than asserting at one. A face that divided its height evenly would pass
    at any single size and be wrong at every other.

    **The toggles are the header's accessories, not the slot's children.** That is asserted by
    parentage rather than by count, because it is the claim a reader is most likely to undo -- adding
    them to the slot draws them under the header and looks almost right.

    Deliberately not covered: the drag gesture on a depth field, which is
    `TextLabelDraggableComponent`'s contract; how any of this looks, which the screenshot baselines
    carry; and whether a changed curve triggers a REPAINT, which cannot be observed here at all --
    JUCE only calls paint() through a window peer, and a test hierarchy has none. What is held
    instead is that the painter is called with the band, and with the block whose state it must
    read.
*/
class InsertSlotTests : public juce::UnitTest
{
public:
    InsertSlotTests() : juce::UnitTest("InsertSlotComponent", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        beginTest("an empty slot builds no children and opens the picker when clicked");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "Remap");

            auto& slot = fixture.buildSlot();

            expect(slot.isEmpty(), "a fresh block is not empty");
            expectEquals(countVisible<juce::Component>(slot), 0,
                         "an empty slot built a child, which would take the picker's own click");

            clickCentre(slot);

            auto* picker = findMenu(fixture.parent);

            expect(picker != nullptr, "clicking an empty slot did not open the picker");
        }

        beginTest("the dummy square keeps its size at every slot size");
        {
            Fixture fixture;

            auto& slot = fixture.buildSlot();

            const int side = squareSize();

            for (const int width : { 60, 97, 176, 300, 641 })
            {
                for (const int height : { 76, 99, 140, 301 })
                {
                    slot.setBounds(0, 0, width, height);

                    const auto square = slot.getDummyBounds();

                    expectEquals(square.getWidth(), side,
                                 "the dummy changed width with the slot, which is the shape it must not do");
                    expectEquals(square.getHeight(), side,
                                 "the dummy changed height with the slot, which is the shape it must not do");
                }
            }
        }

        beginTest("the dummy square is centred in the slot");
        {
            Fixture fixture;

            auto& slot = fixture.buildSlot();

            // Odd sizes are the ones that catch centre-minus-half rounding toward zero, which puts
            // the square a pixel high.
            for (const int width : { 100, 101, 176, 177 })
            {
                for (const int height : { 76, 77, 140, 141 })
                {
                    slot.setBounds(0, 0, width, height);

                    expect(slot.getDummyBounds().getCentre() == slot.getLocalBounds().getCentre(),
                           "the dummy square is off the slot's centre at " + juce::String(width)
                               + "x" + juce::String(height));
                }
            }
        }

        beginTest("the dummy square fits the middle cell of a minimum-height slot");
        {
            Fixture fixture;

            auto& slot = fixture.buildSlot();

            slot.setBounds(0, 0, realSlotWidth(), realSlotHeight());

            expect(middleCellOf(slot.getLocalBounds()).contains(slot.getDummyBounds()),
                   "the square left the middle cell of a 3x3 division, which is where its size came from");
        }

        beginTest("an empty slot has no children for the square to be drawn over");
        {
            Fixture fixture;

            auto& slot = fixture.buildSlot();

            // Asserted here as well as at the click case, because skipping the panel's own paint is
            // only safe while nothing else is left in the slot to be framed by it.
            expect(slot.isEmpty(), "a fresh block is not empty");
            expectEquals(countVisible<juce::Component>(slot), 0,
                         "an empty slot built a child, so its panel outline is still load-bearing");
        }

        beginTest("an occupied slot does not draw the dummy");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "Remap");
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildSlot();

            expect(! slot.isEmpty(), "the occupied face is what decides the dummy is not drawn");
            expectEquals(countTargetToggles(slot), 3,
                         "the occupied path changed, which is what the paint split must not touch");

            // Still meaningful when occupied -- it is the picker's anchor as well as the dummy's
            // rectangle -- so it is asserted rather than left undefined.
            expectEquals(slot.getDummyBounds().getWidth(), squareSize(),
                         "the square stopped being measurable on an occupied slot");
        }

        beginTest("picking an effect writes the occupant and the face switches to occupied");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "Remap");

            auto& slot = fixture.buildSlot();

            clickCentre(slot);
            chooseFirstRow(fixture.parent);

            expectEquals(fixture.chain.getOccupant(blockUnderTest), 1,
                         "the picked row did not reach the chain");
            expect(! slot.isEmpty(), "the face did not switch to occupied");
            expectEquals(countTargetToggles(slot), 3, "three targets, three toggles");
            expectEquals(countVisible<TextLabelDraggableComponent>(slot), 3, "three targets, three depths");
        }

        beginTest("each toggle is bound to its own target, and preserves the depth it suppresses");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "Remap");
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildSlot();
            auto& apvts = fixture.processor.getParameterRegistry().getAudioProcessorValueTreeState();

            apvts.getParameter(ParameterConfigs::insertDepthPhaseID(blockUnderTest))
                 ->setValueNotifyingHost(0.4f);

            // Identified by label rather than by child order, so a layout change cannot silently
            // repoint this at a different target's toggle.
            auto* phaseToggle = toggleLabelled(slot, "Phs");

            expect(phaseToggle != nullptr, "no toggle labelled Phs");
            expect(phaseToggle->getToggleState(), "a target started disengaged");

            phaseToggle->setToggleState(false, juce::sendNotificationSync);

            expect(! fixture.chain.isTargetEnabled(blockUnderTest, HarmonicChainState::Target::Phase),
                   "the toggle did not reach the chain");
            expect(fixture.chain.isTargetEnabled(blockUnderTest, HarmonicChainState::Target::Volume),
                   "the toggle reached the wrong target");

            phaseToggle->setToggleState(true, juce::sendNotificationSync);

            expectWithinAbsoluteError(
                apvts.getParameter(ParameterConfigs::insertDepthPhaseID(blockUnderTest))->getValue(),
                0.4f, 1.0e-5f,
                "an A/B on the toggle lost the depth, which is the only reason the toggle exists");
        }

        beginTest("a target the effect cannot reach gets no controls at all");
        {
            Fixture fixture;

            InsertDescription volumeOnly;
            volumeOnly.name = "Volume Only";
            volumeOnly.targets = { true, false, false };
            fixture.library.add(1, volumeOnly);

            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildSlot();

            // Not "disabled" -- absent. Nothing in the widget library has a disabled state, and a
            // control that exists but ignores clicks is a control a future change can re-enable by
            // accident.
            expectEquals(countTargetToggles(slot), 1, "an unreachable target got a toggle");
            expectEquals(countVisible<TextLabelDraggableComponent>(slot), 1, "an unreachable target got a depth");
            expect(toggleLabelled(slot, "Vol") != nullptr, "the reachable target lost its toggle");
            expect(toggleLabelled(slot, "Phs") == nullptr, "an unreachable target kept its toggle");
            expect(toggleLabelled(slot, "Rat") == nullptr, "an unreachable target kept its toggle");
        }

        beginTest("the picker is anchored on the dummy square, not on the whole slot");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "Harmonic Ratio Remap");

            auto& slot = fixture.buildSlot();

            // Sized here so the square's position can be written out rather than asked of the
            // component under test: (176 - 24) / 2 across, (76 - 24) / 2 down.
            slot.setBounds(0, 0, 176, 76);

            clickCentre(slot);

            auto* picker = findMenu(fixture.parent);

            expect(picker != nullptr, "the picker did not open");

            if (picker != nullptr)
            {
                // A list covers its anchor rather than hanging below it, so both coordinates are the
                // square's own top-left. Anchored on the slot they would be 0 and 0.
                expectEquals(picker->getX(), 76, "the picker opened from the slot's left edge, not the square's");
                expectEquals(picker->getY(), 26, "the picker opened from the slot's top edge, not the square's");
            }
        }

        beginTest("the header's close button empties the slot rather than destroying it");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "Remap");
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildSlot();
            auto& apvts = fixture.processor.getParameterRegistry().getAudioProcessorValueTreeState();

            // Not 1.0, which became the volume depth's own default when the default moved to
            // 100 % -- a "pose" equal to the default would let this case pass against a remove()
            // that did nothing.
            apvts.getParameter(ParameterConfigs::insertDepthVolumeID(blockUnderTest))
                 ->setValueNotifyingHost(0.4f);

            auto* close = toggleLabelled(slot, "X");

            expect(close != nullptr, "the slot's header has no remove button");

            if (close != nullptr && close->onClick != nullptr)
                close->onClick();

            // The slot itself must still be alive and simply empty. PanelComponent's own close()
            // deletes the panel under a non-editor parent, which is exactly what must NOT happen.
            expect(slot.isEmpty(), "removing the effect did not return the slot to its dummy state");
            expectEquals(fixture.chain.getOccupant(blockUnderTest), HarmonicChainState::emptyOccupant);
            expectEquals(countVisible<TextLabelDraggableComponent>(slot), 0,
                         "the emptied slot kept its depth fields");
            // Against the parameter's own default rather than against zero: remove() resets to
            // the default, and the two stopped being the same number on 2026-09-06.
            auto* removedDepth = apvts.getParameter(ParameterConfigs::insertDepthVolumeID(blockUnderTest));

            expectWithinAbsoluteError(removedDepth->getValue(), removedDepth->getDefaultValue(),
                                      1.0e-5f, "the removed effect's depth outlived it");
        }

        beginTest("the preview and the depth row tile the content band at every slot height");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "Remap");
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildSlot();

            for (int height = 76; height <= 200; ++height)
            {
                slot.setBounds(0, 0, realSlotWidth(), height);

                const auto preview = slot.getPreviewBounds();
                const auto depthRow = slot.getDepthRowBounds();
                const auto content = slot.getContentBounds();

                const juce::String at = " at height " + juce::String(height);

                expect(preview.getBottom() == depthRow.getY(),
                       "the two bands overlap or leave a gap" + at);
                expect(depthRow.getBottom() == content.getBottom(),
                       "the depth row does not reach the bottom of the padding" + at);
                expect(preview.getY() >= headerHeight(),
                       "the preview runs under the header, which hides anything above it" + at);
                expect(preview.getHeight() > 0, "the preview vanished" + at);
            }
        }

        beginTest("the preview absorbs the slack, and the depth row does not");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "Remap");
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildSlot();

            slot.setBounds(0, 0, realSlotWidth(), 100);

            const int shortPreview = slot.getPreviewBounds().getHeight();
            const int shortRow = slot.getDepthRowBounds().getHeight();

            slot.setBounds(0, 0, realSlotWidth(), 140);

            expectEquals(slot.getPreviewBounds().getHeight() - shortPreview, 40,
                         "the preview did not take the whole 40px the slot grew by");
            expectEquals(slot.getDepthRowBounds().getHeight(), shortRow,
                         "the depth row grew with the slot, which is what the preview is for");
        }

        beginTest("the depth row holds one field per supported target, named for that target");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "Remap");
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildSlot();

            // By the bound parameter's own display name, never by index: three fields built from one
            // shared config differ only in which parameter each was handed, so a swapped pair is
            // invisible to any count.
            for (const auto& name : { ParameterConfigs::insertDepthVolumeDisplayName(blockUnderTest),
                                      ParameterConfigs::insertDepthPhaseDisplayName(blockUnderTest),
                                      ParameterConfigs::insertDepthRatioDisplayName(blockUnderTest) })
            {
                auto* field = depthNamed(slot, name);

                expect(field != nullptr, "no depth field bound to " + name);

                if (field != nullptr)
                    expect(slot.getDepthRowBounds().contains(field->getBounds()),
                           name + " was laid out outside the depth row");
            }
        }

        beginTest("the toggles are the header's accessories, not the slot's own children");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "Remap");
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildSlot();

            expectEquals(countTargetToggles(slot), 3, "three targets, three toggles");

            auto* strip = headerOf(slot);

            expect(strip != nullptr, "an occupied slot has no header");

            for (const auto& label : { "Vol", "Phs", "Rat" })
            {
                auto* toggle = toggleLabelled(slot, label);

                expect(toggle != nullptr, juce::String("no toggle labelled ") + label);

                if (toggle != nullptr)
                    expect(toggle->getParentComponent() == strip,
                           juce::String(label) + " was added to the slot, so it draws under the header");
            }
        }

        beginTest("an unsupported target loses its controls but keeps its column");
        {
            Fixture reachesAll;
            reachesAll.library.addSimple(1, "Remap");
            reachesAll.chain.place(blockUnderTest, 1);

            const auto volumeColumn =
                depthNamed(reachesAll.buildSlot(),
                           ParameterConfigs::insertDepthVolumeDisplayName(blockUnderTest))->getBounds();

            Fixture volumeOnly;

            InsertDescription description;
            description.name = "Volume Only";
            description.targets = { true, false, false };
            volumeOnly.library.add(1, description);
            volumeOnly.chain.place(blockUnderTest, 1);

            auto& slot = volumeOnly.buildSlot();

            expect(toggleLabelled(slot, "Phs") == nullptr, "an unreachable target kept its toggle");
            expect(depthNamed(slot, ParameterConfigs::insertDepthPhaseDisplayName(blockUnderTest)) == nullptr,
                   "an unreachable target kept its depth field");

            // The reserved column is the point: the reachable target must not slide left into the
            // space the other two would have taken.
            auto* volume = depthNamed(slot, ParameterConfigs::insertDepthVolumeDisplayName(blockUnderTest));

            expect(volume != nullptr, "the reachable target lost its field");

            if (volume != nullptr)
                expect(volume->getBounds() == volumeColumn,
                       "the reachable target moved when the others became unreachable");
        }

        beginTest("a click in the preview band opens the expanded editor");
        {
            Fixture fixture;

            InsertDescription description;
            description.name = "Remap";
            description.targets = { true, true, true };
            description.hasExpandedEditor = true;
            fixture.library.add(1, description);
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildWithLayer();

            // Driven as a real mouseUp rather than by calling the opener: the 2026-09-03 lesson is
            // that a path no test ever drives is a path that crashes the first time a user takes it.
            clickAt(slot, slot.getPreviewBounds().getCentre());

            expectEquals(fixture.layer.getWindowCount(), 1,
                         "a click in the preview band opened no editor");
        }

        beginTest("a click in the preview band does nothing for an effect with no editor");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "Remap");
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildWithLayer();

            clickAt(slot, slot.getPreviewBounds().getCentre());

            expectEquals(fixture.layer.getWindowCount(), 0,
                         "an effect with nothing to open opened something anyway");
        }

        beginTest("an effect with no painter still gets the band and the click target");
        {
            Fixture fixture;
            fixture.library.addSimple(1, "No Picture");
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildSlot();

            // The band is not a second layout: it is there, the same size, and still what a click
            // would open an editor from -- there is simply nothing drawn in it.
            expect(! slot.getPreviewBounds().isEmpty(),
                   "an effect with no painter lost its band, which is a second layout");
            expect(slot.getPreviewBounds().getHeight() > slot.getDepthRowBounds().getHeight(),
                   "the empty band is not the same band a drawn one would get");
        }

        beginTest("the occupant's painter is called with the band and with this slot's block");
        {
            Fixture fixture;
            fixture.library.addWithPreview(1, "Remap");
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildSlot();

            StubPreview::reset();

            renderOnce(slot);

            expectEquals(StubPreview::paintCount, 1, "the occupant's painter was never called");
            expect(StubPreview::lastArea == slot.getPreviewBounds(),
                   "the painter was handed something other than the preview band");
            expectEquals(StubPreview::lastBlock, blockUnderTest,
                         "the painter was handed the wrong block, so it would read another slot's state");
        }

        beginTest("an emptied slot paints no preview at all");
        {
            Fixture fixture;
            fixture.library.addWithPreview(1, "Remap");
            fixture.chain.place(blockUnderTest, 1);

            auto& slot = fixture.buildSlot();

            fixture.chain.remove(blockUnderTest);

            // Through the watch, which is the path a preset load takes -- and the one that used to
            // rebuild the face from inside the poll the watcher was walking.
            for (int tick = 0; tick < 8; ++tick)
                fixture.watcher.timerCallback();

            expect(slot.isEmpty(), "the slot did not return to its dummy state");

            StubPreview::reset();

            renderOnce(slot);

            expectEquals(StubPreview::paintCount, 0, "an empty slot painted the old occupant's picture");
        }
    }

private:
    /** Which block every case drives. Not block 0, so an index confused with a position shows up. */
    static constexpr int blockUnderTest = 2;

    /**
        A processor, the three registries around it, a parent to host the slot, and a stub library.

        The parent matters: MenuListComponent::showFor() reparents onto the top-level component and
        refuses outright when its anchor has none, so a slot tested bare could never open its picker.
    */
    struct Fixture
    {
        Fixture()
            : watcher(processor.getDomainStateRegistry()),
              chain(processor.getDomainStateRegistry(), processor.getParameterRegistry())
        {
            parent.setSize(600, 400);
        }

        /** Builds the slot at the width the strip actually derives for one, and lays it out. */
        InsertSlotComponent& buildSlot()
        {
            slot = std::make_unique<InsertSlotComponent>(ConfigKeys::InsertSlotComponent,
                                                         blockUnderTest, chain,
                                                         processor.getParameterRegistry(),
                                                         processor.getDomainStateRegistry(),
                                                         watcher, library);

            parent.addAndMakeVisible(slot.get());
            slot->setBounds(0, 0, realSlotWidth(), realSlotHeight());

            return *slot;
        }

        /** The same slot, given somewhere to open an expanded editor. */
        InsertSlotComponent& buildWithLayer()
        {
            parent.addAndMakeVisible(layer);
            layer.setBounds(parent.getLocalBounds());

            slot = std::make_unique<InsertSlotComponent>(ConfigKeys::InsertSlotComponent,
                                                         blockUnderTest, chain,
                                                         processor.getParameterRegistry(),
                                                         processor.getDomainStateRegistry(),
                                                         watcher, library, &layer);

            parent.addAndMakeVisible(slot.get());
            slot->setBounds(0, 0, realSlotWidth(), realSlotHeight());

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

    /** The insert slot header's configured strip height, which the preview must stay below. */
    static int headerHeight()
    {
        const auto& panel = ConfigFactory::getInstance().getPanelConfig(ConfigKeys::InsertSlotPanel);

        return ConfigFactory::getInstance()
                   .getHeaderConfig(panel.getHeaderKey())
                   .getHeight();
    }

    /**
        The slot's own header strip, or nullptr.

        By type rather than by label, which is safe here and nowhere else in this suite: a slot has
        exactly one HeaderComponent, where its toggles share a type with the header's own buttons.
    */
    static HeaderComponent* headerOf(juce::Component& slot)
    {
        for (auto* child : slot.getChildren())
            if (auto* strip = dynamic_cast<HeaderComponent*>(child))
                return strip;

        return nullptr;
    }

    /** Paints `slot` into a throwaway image, which is the only way to reach paint() headlessly. */
    static void renderOnce(juce::Component& slot)
    {
        juce::Image image(juce::Image::ARGB, juce::jmax(1, slot.getWidth()),
                          juce::jmax(1, slot.getHeight()), true);
        juce::Graphics g(image);

        slot.paintEntireComponent(g, false);
    }

    /** Clicks `position` in `component`'s own coordinates, the way a pointer would. */
    static void clickAt(juce::Component& component, const juce::Point<int> position)
    {
        const auto point = position.toFloat();

        const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(),
                                     point, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     &component, &component, juce::Time::getCurrentTime(),
                                     point, juce::Time::getCurrentTime(), 1, false);

        component.mouseUp(event);
    }

    /**
        The visible depth field whose bound parameter is called `name`, at any depth under `parent`.

        By the parameter's own display name, because three fields built from one shared config differ
        only in which parameter each was handed -- a swapped pair compiles, draws, drags and reads
        back perfectly, and is wrong.
    */
    static TextLabelDraggableComponent* depthNamed(juce::Component& parent, const juce::String& name)
    {
        for (auto* child : parent.getChildren())
        {
            if (! child->isVisible())
                continue;

            if (auto* field = dynamic_cast<TextLabelDraggableComponent*>(child))
                if (auto* editable = field->getEditableParameter())
                    if (editable->getName(name.length()) == name)
                        return field;

            if (auto* found = depthNamed(*child, name))
                return found;
        }

        return nullptr;
    }

    /**
        The width the strip derives for one INSERT slot at the reference bar width.

        Index 1, not 0: slot 0 is the locked slot and takes a fixed width off the left, so it is not
        the width an insert slot is given.

        No locked-slot overhang is passed, deliberately: the overhang only ever moves slot 0, and
        this asks about slot 1.
    */
    static int realSlotWidth()
    {
        const auto& strip = ConfigFactory::getInstance()
                                .getEffectsStripConfig(ConfigKeys::EffectsStripComponent);
        const auto& panel = ConfigFactory::getInstance()
                                .getPanelConfig(ConfigKeys::HarmonicGlobalsPanel);

        return EffectsStripComponent::slotBoundsIn({ 0, 0, 1190, realSlotHeight() }, 1,
                                                   panel.getFixedWidth().value_or(0),
                                                   strip.getGutterWidth(), {})
            .getWidth();
    }

    /** The height the generator's lower row gives the bar, and therefore each slot. */
    static int realSlotHeight() { return 76; }

    /** The authored side of the empty state's square. Read, not hardcoded: it is a feel constant. */
    static int squareSize()
    {
        return ConfigFactory::getInstance()
                   .getInsertSlotConfig(ConfigKeys::InsertSlotComponent)
                   .getDummySquareSize();
    }

    /** The centre cell of a 3x3 division of `bounds`, which is where the square's size came from. */
    static juce::Rectangle<int> middleCellOf(const juce::Rectangle<int> bounds)
    {
        return { bounds.getX() + bounds.getWidth() / 3,
                 bounds.getY() + bounds.getHeight() / 3,
                 bounds.getWidth() * 2 / 3 - bounds.getWidth() / 3,
                 bounds.getHeight() * 2 / 3 - bounds.getHeight() / 3 };
    }

    /** Clicks the centre of `component`, the way a pointer would. */
    static void clickCentre(juce::Component& component)
    {
        const auto centre = component.getLocalBounds().getCentre().toFloat();

        const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(),
                                     centre, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     &component, &component, juce::Time::getCurrentTime(),
                                     centre, juce::Time::getCurrentTime(), 1, false);

        component.mouseUp(event);
    }

    /** How many visible children of type `ComponentType` `parent` holds, at any depth. */
    template <typename ComponentType>
    static int countVisible(juce::Component& parent)
    {
        int found = 0;

        for (auto* child : parent.getChildren())
        {
            if (! child->isVisible())
                continue;

            if (dynamic_cast<ComponentType*>(child) != nullptr)
                ++found;

            found += countVisible<ComponentType>(*child);
        }

        return found;
    }

    /**
        How many of the three TARGET toggles are built, at any depth under `parent`.

        Counted by label rather than by type, because the header's own remove button is a
        ButtonTextComponent too -- counting the type would make an emptied header look like a fourth
        target.
    */
    static int countTargetToggles(juce::Component& parent)
    {
        int found = 0;

        for (const auto& label : { "Vol", "Phs", "Rat" })
            if (toggleLabelled(parent, label) != nullptr)
                ++found;

        return found;
    }

    /** The visible button whose label is `label`, at any depth under `parent`, or nullptr. */
    static ButtonTextComponent* toggleLabelled(juce::Component& parent, const juce::String& label)
    {
        for (auto* child : parent.getChildren())
        {
            if (! child->isVisible())
                continue;

            if (auto* button = dynamic_cast<ButtonTextComponent*>(child))
                if (button->getLabel() == label)
                    return button;

            if (auto* found = toggleLabelled(*child, label))
                return found;
        }

        return nullptr;
    }

    /** The open menu list somewhere under `parent`, or nullptr if none is showing. */
    static MenuListComponent* findMenu(juce::Component& parent)
    {
        for (auto* child : parent.getChildren())
        {
            if (auto* menu = dynamic_cast<MenuListComponent*>(child))
                if (menu->isShowing())
                    return menu;

            if (auto* found = findMenu(*child))
                return found;
        }

        return nullptr;
    }

    /**
        Clicks the first row of whatever menu is open under `parent`.

        Driven through mouseDown/mouseUp rather than through a handler directly, because the leaf
        handler here REBUILDS the face that owns the menu -- which is the exact shape of the plugin's
        only crash bug, where a row's trailing repaint ran after its own list had been destroyed.
    */
    static void chooseFirstRow(juce::Component& parent)
    {
        auto* menu = findMenu(parent);

        if (menu == nullptr)
            return;

        auto* row = dynamic_cast<MenuItemComponent*>(menu->rowAt(0));

        if (row == nullptr)
            return;

        const auto centre = row->getLocalBounds().getCentre().toFloat();

        const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(),
                                     centre, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     row, row, juce::Time::getCurrentTime(),
                                     centre, juce::Time::getCurrentTime(), 1, false);

        row->mouseDown(event);
        row->mouseUp(event);
    }
};

static InsertSlotTests insertSlotTests;
