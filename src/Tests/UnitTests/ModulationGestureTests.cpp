/*
  ==============================================================================

    ModulationGestureTests.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <set>
#include <vector>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/Inserts/HarmonicInsertType.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ScrollBarHorizontalComponent.h"
#include "Graphics/Components/Viewport/ViewportHorizontalComponent.h"
#include "Modulation/Matrix/ModMatrixComponent.h"
#include "Modulation/Matrix/ModMatrixStripComponent.h"
#include "Modulation/Modulatable.h"
#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Graphics/Components/General/HeaderComponent.h"
#include "Modulation/ModulationBarComponent.h"
#include "Modulation/ModulatorRackComponent.h"
#include "Modulation/ModulationChipComponent.h"
#include "Modulation/ModulationRouter.h"
#include "Modulation/ModulationTargets.h"
#include "Modulation/ModulationUiState.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"

//==============================================================================

namespace
{
    constexpr double sampleRate = 48000.0;

    /** The block the wiring case fills, leaving the other four empty to check the opposite rule. */
    constexpr int occupiedBlock = 0;

    /**
        Every Modulatable at or below `component`, wired or not.

        A dynamic_cast walk rather than a list each owner registers, because what this is checking is
        exactly that the owners did their wiring -- a registry they had to remember to add to would
        fail in the same place a missed wireModulation() call does, and prove nothing.

        @param component the root to walk.
        @param found     appended to.
    */
    void collectModulatables(juce::Component& component, std::vector<Modulatable*>& found)
    {
        for (auto* child : component.getChildren())
        {
            if (auto* modulatable = dynamic_cast<Modulatable*>(child))
                found.push_back(modulatable);

            collectModulatables(*child, found);
        }
    }
}

//==============================================================================

/**
    The assignment gesture's rules, which are decidable without a mouse.

    Every case here is about what an armed drag, a Shift drag or an Alt-held drag DOES to the
    assignment list -- a question with a right answer that does not depend on how the gesture is
    implemented, which is the first of the six testing rules. The pixel feel of a drag is the
    developer's to judge and is deliberately not asserted anywhere.

    The gesture is driven through ModulationUiState and ModulationRouter directly rather than through
    a synthesised juce::MouseEvent. What the mixin adds on top of those two is the pixel-to-depth
    arithmetic, which is feel, and the modifier reads, which come from the live keyboard state and
    cannot be set from a test at all.

    The wiring case is the exception in shape: it builds a real editor and walks it, because "every
    control that should be assignable is" is not answerable from any one class.

    Deliberately not covered: what an assignment SOUNDS like, which is the router's own suite and the
    null tests, and where an overlay is drawn, which is verified by eye.
*/
class ModulationGestureTests  : public juce::UnitTest
{
public:
    ModulationGestureTests() : juce::UnitTest("Modulation gestures", "Modulation") {}

    //==============================================================================
    /** A processor, its router, and the interface state over both. */
    struct Fixture
    {
        Fixture()
            : router(processor.getModulationRouter()),
              watcher(processor.getDomainStateRegistry()),
              state(router, watcher)
        {
            router.prepare(sampleRate);
        }

        /** What an armed or Shift drag ends up doing: assign through the router at `depth`. */
        void drag(const ModulationSourceId source, const ModTarget target, const float depth,
                  const bool bipolar = false)
        {
            router.assign(source, target, depth, bipolar);
        }

        /** The assignment from `source` onto `target`, or nullopt. */
        [[nodiscard]] std::optional<ModulationRouter::AssignmentInfo> find(const ModulationSourceId source,
                                                                          const ModTarget target)
        {
            const int index = router.findAssignment(source, target);

            return index >= 0 ? std::optional { router.getAssignment(index) } : std::nullopt;
        }

        AddictiveAudioProcessor processor;
        ModulationRouter& router;
        DomainStateWatcher watcher;
        ModulationUiState state;
    };

    /**
        Sends `component` a left-button release, which is the event that fires a click.

        A synthesised release rather than a call to the handler, because what is under test is the
        path a real press takes: the base's mouseUp is what calls clicked(), and a test that called
        clicked() directly would still pass if that wiring were removed.

        @param component the component to click.
    */
    static void clickOn(juce::Component& component)
    {
        const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(),
                                     component.getLocalBounds().getCentre().toFloat(),
                                     juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     &component, &component, juce::Time::getCurrentTime(),
                                     component.getLocalBounds().getCentre().toFloat(),
                                     juce::Time::getCurrentTime(), 1, false);

        component.mouseUp(event);
    }

    //==============================================================================
    void runTest() override
    {
        beginTest("arming sets focus, and disarming leaves focus where it was");
        {
            Fixture fixture;

            fixture.state.arm(ModulationSourceId::Lfo1);

            expect(fixture.state.getArmed() == ModulationSourceId::Lfo1);
            expect(fixture.state.getFocused() == ModulationSourceId::Lfo1, "arming did not set focus");

            fixture.state.disarm();

            expect(fixture.state.getArmed() == ModulationSourceId::None);
            expect(fixture.state.getFocused() == ModulationSourceId::Lfo1,
                   "disarming cleared the focus it should have left alone");
        }

        beginTest("arming the armed modulator disarms");
        {
            Fixture fixture;

            fixture.state.arm(ModulationSourceId::AmpEnv);
            fixture.state.arm(ModulationSourceId::AmpEnv);

            expect(fixture.state.getArmed() == ModulationSourceId::None,
                   "a second arm of the same modulator did not toggle off");
            expect(fixture.state.getFocused() == ModulationSourceId::AmpEnv,
                   "the toggle-off cleared focus");
        }

        beginTest("an armed drag on an unassigned control creates one assignment at the drag's depth");
        {
            Fixture fixture;

            const int before = fixture.router.getAssignmentCount();

            fixture.state.arm(ModulationSourceId::Lfo1);
            fixture.drag(ModulationSourceId::Lfo1, ModTarget::Osc1_OutputVolume, -0.4f);

            expectEquals(fixture.router.getAssignmentCount(), before + 1, "the drag did not add one");

            const auto assignment = fixture.find(ModulationSourceId::Lfo1, ModTarget::Osc1_OutputVolume);

            expect(assignment.has_value());
            expectWithinAbsoluteError(assignment->depth, -0.4f, 1.0e-5f, "the signed depth was not stored");
            expect(! assignment->bipolar, "an unmodified drag stored a bipolar assignment");
        }

        beginTest("an armed drag on a control the armed modulator already drives adds none");
        {
            Fixture fixture;

            fixture.state.arm(ModulationSourceId::Lfo1);
            fixture.drag(ModulationSourceId::Lfo1, ModTarget::Osc1_Cent, 0.3f);

            const int after = fixture.router.getAssignmentCount();

            fixture.drag(ModulationSourceId::Lfo1, ModTarget::Osc1_Cent, 0.8f);

            expectEquals(fixture.router.getAssignmentCount(), after, "a second drag stacked a duplicate");
            expectWithinAbsoluteError(fixture.find(ModulationSourceId::Lfo1, ModTarget::Osc1_Cent)->depth,
                                      0.8f, 1.0e-5f, "the second drag did not adjust the existing entry");
        }

        beginTest("an armed drag on a control another modulator drives leaves the other untouched");
        {
            Fixture fixture;

            fixture.drag(ModulationSourceId::AmpEnv, ModTarget::Osc1_Cent, 0.25f);

            fixture.state.arm(ModulationSourceId::Lfo1);
            fixture.drag(ModulationSourceId::Lfo1, ModTarget::Osc1_Cent, -0.5f);

            const auto envelope = fixture.find(ModulationSourceId::AmpEnv, ModTarget::Osc1_Cent);
            const auto lfo = fixture.find(ModulationSourceId::Lfo1, ModTarget::Osc1_Cent);

            expect(envelope.has_value() && lfo.has_value(), "one of the two entries went missing");
            expectWithinAbsoluteError(envelope->depth, 0.25f, 1.0e-5f,
                                      "the other modulator's depth moved");
        }

        beginTest("a Shift drag with no entry for the focused modulator changes nothing");
        {
            Fixture fixture;

            // Another modulator present on the same target, because the case that matters is the one
            // where there IS an entry -- just not the focused modulator's.
            fixture.drag(ModulationSourceId::AmpEnv, ModTarget::Osc1_Semitone, 0.6f);

            fixture.state.setFocused(ModulationSourceId::Lfo1);

            const int before = fixture.router.getAssignmentCount();

            expect(! fixture.state.focusedAssignmentFor(ModTarget::Osc1_Semitone).has_value(),
                   "the focused modulator was reported as driving a target it does not");
            expectEquals(fixture.router.getAssignmentCount(), before,
                         "asking about a missing entry changed the list");
            expectWithinAbsoluteError(fixture.find(ModulationSourceId::AmpEnv, ModTarget::Osc1_Semitone)->depth,
                                      0.6f, 1.0e-5f, "the other modulator's entry moved");
        }

        beginTest("a Shift drag with an entry adjusts its depth and leaves its bipolarity alone");
        {
            Fixture fixture;

            fixture.drag(ModulationSourceId::AmpEnv, ModTarget::Osc1_Octave, 0.2f, true);
            fixture.state.setFocused(ModulationSourceId::AmpEnv);

            const auto before = fixture.state.focusedAssignmentFor(ModTarget::Osc1_Octave);

            expect(before.has_value() && before->bipolar);

            // What the mixin does on a Shift drag: re-assign the SAME pair, carrying the bipolarity
            // it read at mouse-down forward.
            fixture.drag(ModulationSourceId::AmpEnv, ModTarget::Osc1_Octave, 0.7f, before->bipolar);

            const auto after = fixture.state.focusedAssignmentFor(ModTarget::Osc1_Octave);

            expectWithinAbsoluteError(after->depth, 0.7f, 1.0e-5f, "the depth did not move");
            expect(after->bipolar, "the adjustment cleared bipolarity it was not asked to touch");
        }

        beginTest("Alt during a gesture writes a bipolar assignment");
        {
            Fixture fixture;

            fixture.state.arm(ModulationSourceId::Lfo1);
            fixture.drag(ModulationSourceId::Lfo1, ModTarget::Osc1_HarmonicPhase, 0.5f, true);

            const auto assignment = fixture.find(ModulationSourceId::Lfo1, ModTarget::Osc1_HarmonicPhase);

            expect(assignment.has_value() && assignment->bipolar, "Alt did not write a bipolar assignment");
        }

        beginTest("Alt during a Shift adjustment makes an existing assignment bipolar");
        {
            Fixture fixture;

            fixture.drag(ModulationSourceId::AmpEnv, ModTarget::Osc1_Semitone, 0.4f);
            fixture.state.setFocused(ModulationSourceId::AmpEnv);

            expect(! fixture.state.focusedAssignmentFor(ModTarget::Osc1_Semitone)->bipolar);

            // The same pair re-assigned with Alt held, which is what the mixin does on a Shift drag
            // whose modifiers it re-reads live on every event.
            fixture.drag(ModulationSourceId::AmpEnv, ModTarget::Osc1_Semitone, 0.4f, true);

            const auto after = fixture.state.focusedAssignmentFor(ModTarget::Osc1_Semitone);

            expect(after->bipolar, "Alt during an adjustment did not make the assignment bipolar");
            expectWithinAbsoluteError(after->depth, 0.4f, 1.0e-5f,
                                      "flipping bipolarity moved the depth");
        }

        beginTest("a removed modulator stops being armed or focused");
        {
            Fixture fixture;

            fixture.state.arm(ModulationSourceId::Lfo2);
            fixture.state.sourceRemoved(ModulationSourceId::Lfo2);

            expect(fixture.state.getArmed() == ModulationSourceId::None);
            expect(fixture.state.getFocused() == ModulationSourceId::AmpEnv);

            fixture.state.arm(ModulationSourceId::Lfo1);
            fixture.state.sourceRemoved(ModulationSourceId::Lfo2);
            expect(fixture.state.getArmed() == ModulationSourceId::Lfo1, "an unrelated removal disarmed");
        }

        beginTest("the rack follows the roster, and closing a card with assignments asks first");
        {
            Fixture fixture;
            auto& roster = fixture.processor.getModulatorRoster();

            fixture.state.setRoster(&roster);

            FloatingLayerComponent layer;
            juce::Component host;

            ModulatorRackComponent rack(roster, fixture.processor.getParameterRegistry(),
                                        fixture.processor.getDomainStateRegistry(), fixture.watcher, layer, fixture.state);
            host.addChildComponent(rack);

            const int emptyWidth = rack.getRequiredWidth();

            int changes = 0;
            rack.onRosterChanged = [&changes] { ++changes; };

            const auto envelope = roster.add(ModulatorRoster::Type::Envelope);
            const auto lfo = roster.add(ModulatorRoster::Type::Lfo);
            rack.sync();

            expect(rack.findCard(envelope) != nullptr, "sync() built no card");
            expect(rack.findCard(lfo) != nullptr, "sync() built no card");
            expect(rack.findCard(envelope)->getX() < rack.findCard(lfo)->getX(), "cards are not in creation order");
            expect(rack.getRequiredWidth() > emptyWidth);
            expectEquals(changes, 1);

            rack.sync();
            expectEquals(changes, 1, "a sync with nothing to do fired");

            fixture.router.assign(lfo, ModTarget::Osc1_Cent, 0.5f, false);
            rack.findCard(lfo)->getHeader()->onClose();
            expect(roster.contains(lfo), "a close with assignments removed without asking");

            rack.findCard(envelope)->getHeader()->onClose();
            expect(! roster.contains(envelope), "a close with no assignments asked");

            fixture.state.arm(envelope);
            rack.sync();
            expect(rack.findCard(envelope) == nullptr, "sync() kept a removed card");
            expect(fixture.state.getArmed() == ModulationSourceId::None, "a destroyed card's modulator stayed armed");
        }

        beginTest("the bar's rebuild follows the roster");
        {
            Fixture fixture;
            auto& roster = fixture.processor.getModulatorRoster();

            fixture.state.setRoster(&roster);

            ModulationBarComponent bar(ConfigKeys::ModulationBar, fixture.state);
            expectEquals(bar.getChipCount(), 1);

            const auto added = roster.add(ModulatorRoster::Type::Lfo);
            bar.rebuild();

            expectEquals(bar.getChipCount(), 2);
            expect(bar.getChip(1).getSource() == added);
        }

        beginTest("the bar builds one chip per listed modulator, and a chip click toggles arming");
        {
            Fixture fixture;

            ModulationBarComponent bar(ConfigKeys::ModulationBar, fixture.state);

            expectEquals(bar.getChipCount(), (int) ModulationUiState::getSources().size(),
                         "the bar built a different number of chips than there are modulators");

            std::vector<ModulationChipComponent*> chips;

            for (int index = 0; index < bar.getChipCount(); ++index)
                chips.push_back(&bar.getChip(index));

            // In the state's own order, which is the order the bar is specified to tile them in.
            for (size_t index = 0; index < chips.size(); ++index)
                expect(chips[index]->getSource() == ModulationUiState::getSources()[index].id,
                       "chip " + juce::String((int) index) + " stands for the wrong modulator");

            clickOn(*chips.front());

            expect(fixture.state.getArmed() == chips.front()->getSource(),
                   "a chip click did not arm its modulator");

            clickOn(*chips.front());

            expect(fixture.state.getArmed() == ModulationSourceId::None,
                   "clicking the armed chip did not disarm");
        }

        beginTest("a wheel over a chip scrolls the assignment bar");
        {
            Fixture fixture;

            ModulationBarComponent bar(ConfigKeys::ModulationBar, fixture.state);
            bar.setSize(juce::jmax(40, bar.getRequiredWidth() / 2), 26);

            expect(bar.getChipCount() > 1, "the test needs more chips than fit");

            ViewportHorizontalComponent* row = nullptr;

            for (auto* child : bar.getChildren())
                if (auto* viewport = dynamic_cast<ViewportHorizontalComponent*>(child))
                    row = viewport;

            expect(row != nullptr, "the bar has no viewport");

            if (row == nullptr || bar.getChipCount() == 0)
                return;

            auto& chip = bar.getChip(0);
            const auto centre = chip.getLocalBounds().getCentre().toFloat();
            const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), centre,
                                         juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                         &chip, &chip, juce::Time::getCurrentTime(), centre,
                                         juce::Time::getCurrentTime(), 1, false);

            juce::MouseWheelDetails wheel {};
            wheel.deltaY = -1.0f;

            chip.mouseWheelMove(event, wheel);

            expect(row->getViewPositionX() > 0, "the wheel over a chip did not scroll the bar");
        }

        beginTest("a zoom handle follows the pointer and holds the opposite edge");
        {
            using Bar = ScrollBarHorizontalComponent;

            // A 100px thumb showing 500 of 1000, so 1px is 5 units.
            const auto right = Bar::zoomedView(false, { 200.0f, 500.0f }, 1000.0f, 100.0f, -20.0f);
            expectWithinAbsoluteError(right.start, 200.0f, 1.0e-3f, "the right handle moved the start");
            expectWithinAbsoluteError(right.visible, 400.0f, 1.0e-3f, "the right handle did not follow the pointer");

            const auto left = Bar::zoomedView(true, { 200.0f, 500.0f }, 1000.0f, 100.0f, 20.0f);
            expectWithinAbsoluteError(left.start + left.visible, 700.0f, 1.0e-3f, "the left handle moved the end");
            expectWithinAbsoluteError(left.visible, 400.0f, 1.0e-3f, "the left handle did not follow the pointer");

            const auto outRight = Bar::zoomedView(false, { 200.0f, 500.0f }, 1000.0f, 100.0f, 500.0f);
            expectWithinAbsoluteError(outRight.visible, 800.0f, 1.0e-3f, "the right handle left the extent");

            const auto outLeft = Bar::zoomedView(true, { 200.0f, 500.0f }, 1000.0f, 100.0f, -500.0f);
            expectWithinAbsoluteError(outLeft.start, 0.0f, 1.0e-3f, "the left handle went before zero");
            expectWithinAbsoluteError(outLeft.visible, 700.0f, 1.0e-3f, "the left handle moved the end at zero");

            // At the thumb's floor the span keeps shrinking, which is how a deep zoom is reached.
            const auto deep = Bar::zoomedView(false, { 0.0f, 10.0f }, 1000.0f, 18.0f, -9.0f);
            expectWithinAbsoluteError(deep.visible, 5.0f, 1.0e-3f, "a floored thumb stopped zooming");
        }

        beginTest("a wheel over a card's name scrolls the Mod Matrix row");
        {
            Fixture fixture;

            for (const auto target : { ModTarget::Osc1_Octave, ModTarget::Osc1_Semitone, ModTarget::Osc1_Cent,
                                       ModTarget::Osc1_CoarsePitch, ModTarget::Osc1_FrequencyOffset,
                                       ModTarget::Osc1_HarmonicPhase })
                fixture.drag(ModulationSourceId::Lfo1, target, 0.2f);

            ModMatrixComponent matrix(ConfigKeys::ModMatrix, fixture.state);
            matrix.setSize(300, 250);

            ViewportHorizontalComponent* row = nullptr;
            TextLabelStaticComponent* name = nullptr;

            for (auto* child : matrix.getChildren())
                if (auto* viewport = dynamic_cast<ViewportHorizontalComponent*>(child))
                    row = viewport;

            expect(row != nullptr, "the tab has no row viewport");

            if (row == nullptr || row->getViewedComponent() == nullptr)
                return;

            for (auto* child : row->getViewedComponent()->getChildren())
                if (auto* card = dynamic_cast<ModMatrixStripComponent*>(child); card != nullptr && name == nullptr)
                    for (auto* part : card->getChildren())
                        if (auto* label = dynamic_cast<TextLabelStaticComponent*>(part); label != nullptr && name == nullptr)
                            name = label;

            expect(name != nullptr, "the first card has no name label");

            if (name == nullptr)
                return;

            const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(),
                                         name->getLocalBounds().getCentre().toFloat(),
                                         juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                         name, name, juce::Time::getCurrentTime(),
                                         name->getLocalBounds().getCentre().toFloat(),
                                         juce::Time::getCurrentTime(), 1, false);

            juce::MouseWheelDetails wheel {};
            wheel.deltaY = -1.0f;

            name->mouseWheelMove(event, wheel);

            expect(row->getViewPositionX() > 0, "the wheel over a card's name did not scroll the row");
        }

        beginTest("a depth past the ends is clamped rather than stored");
        {
            Fixture fixture;

            fixture.state.arm(ModulationSourceId::Lfo1);
            fixture.drag(ModulationSourceId::Lfo1, ModTarget::Osc1_Octave, 4.0f);

            expectWithinAbsoluteError(fixture.find(ModulationSourceId::Lfo1, ModTarget::Osc1_Octave)->depth,
                                      1.0f, 1.0e-5f, "a depth above 1 was stored rather than clamped");
        }

        beginTest("every wired control names a target the router actually resolved");
        {
            // A real editor, because the thing under test is whether the OWNERS wired their controls
            // -- which no single class can answer. Its saved window size is restored below, since
            // every resize pass persists it.
            AddictiveAudioProcessor processor;

            // One block occupied before the editor is built, because an EMPTY insert slot has no
            // children at all -- deliberately, so nothing invisible can steal the click that opens
            // its picker. A fresh plugin has five empty blocks, so an unoccupied run would find no
            // depth field to check and would pass by finding nothing.
            processor.getDomainStateRegistry().set(
                processor.getDomainStateRegistry().resolve(DomainStateConfigs::chainOccupantID),
                occupiedBlock, (float) (int) HarmonicInsertTypeInfo::Type::Remap);

            // An LFO added for the same reason: Init's rack holds no card to find.
            processor.getModulatorRoster().add(ModulatorRoster::Type::Lfo);

            AddictiveAudioProcessorEditor editor(processor);

            const auto restoreWidth = editor.getWidth();
            const auto restoreHeight = editor.getHeight();

            std::vector<Modulatable*> controls;
            collectModulatables(editor, controls);

            expect(! controls.empty(), "the editor exposed no modulatable controls at all");

            std::set<int> wiredTargets;
            int wiredCount = 0;

            for (auto* control : controls)
            {
                const auto target = control->getModulationTarget();

                if (target == ModTarget::None)
                    continue;

                ++wiredCount;
                wiredTargets.insert((int) target);

                // An unresolved read is what a target the router never bound answers with, and a
                // control wired to one would show an assignment that silently does nothing.
                expect(processor.getModulationRouter().readFor(target).base != nullptr,
                       "a control is wired to target " + juce::String((int) target)
                           + ", which the router did not bind");
            }

            expect(wiredCount > 0, "no control was wired at all");

            // Named rather than counted: a count would pass while the wrong controls were wired, and
            // these are the ones a user reaches for first.
            const std::vector<ModTarget> expected {
                ModTarget::Osc1_Octave, ModTarget::Osc1_Semitone, ModTarget::Osc1_Cent,
                ModTarget::Osc1_CoarsePitch, ModTarget::Osc1_FrequencyOffset,
                ModTarget::Osc1_HarmonicPhase, ModTarget::Osc1_HarmonicRandomize,
                ModTarget::Osc1_HarmonicCount,
                ModTarget::Osc1_OutputVolume, ModTarget::Osc1_OutputMute, ModTarget::Osc1_OutputPolarity,
                ModTarget::Osc1_OutputHardClip, ModTarget::Osc1_OutputSoftClip,
                ModTarget::AmpEnv_Attack, ModTarget::AmpEnv_Hold, ModTarget::AmpEnv_Decay,
                ModTarget::AmpEnv_Sustain, ModTarget::AmpEnv_Release,
                ModTarget::Lfo1_Rate
            };

            for (const auto target : expected)
                expect(wiredTargets.count((int) target) == 1,
                       "target " + juce::String((int) target) + " has no control wired to it");

            // Only the occupied block's three, for the reason it was occupied: the other four have no
            // depth fields to wire. What this pins is that a slot wires the block it IS, which is the
            // thing a loop over five identical blocks could get wrong once and be wrong five times.
            expect(wiredTargets.count((int) ModulationTargets::insertDepthVolumeTarget(occupiedBlock)) == 1,
                   "the occupied block's volume depth field is not wired");
            expect(wiredTargets.count((int) ModulationTargets::insertDepthPhaseTarget(occupiedBlock)) == 1,
                   "the occupied block's phase depth field is not wired");
            expect(wiredTargets.count((int) ModulationTargets::insertDepthRatioTarget(occupiedBlock)) == 1,
                   "the occupied block's ratio depth field is not wired");

            // A block that is EMPTY must wire nothing, which is the other half of the same rule: a
            // slot that wired its targets regardless of occupancy would show an assignable control
            // on a face that has none.
            expect(wiredTargets.count((int) ModulationTargets::insertDepthVolumeTarget(occupiedBlock + 1)) == 0,
                   "an empty block wired a depth field it does not draw");

            editor.setSize(restoreWidth, restoreHeight);
        }
    }
};

static ModulationGestureTests modulationGestureTests;
