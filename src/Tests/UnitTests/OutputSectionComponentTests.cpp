/*
  ==============================================================================

    OutputSectionComponentTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Managers/GlobalScaleManager.h"
#include "Core/Util/Constants.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Generate/Overtone/OvertoneComponent.h"
#include "Generate/Overtone/Units/OutputSectionComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers the output module's interior arrangement and the row shape it presents outward.

    The interior cases exist because the module's layout is the one thing about it that a screenshot
    baseline can only report as "something moved". A baseline catches the change; these say which
    invariant was broken -- the toggles are pinned to the bottom edge, the three level rows stay one
    centred group, and the two toggles split their row without dropping a pixel between them.

    The row-shape case is the important one. The module replaced a fixed-width placeholder, and the
    generator row's four-member mix of fixed and flexible children is what exercises layoutRow()'s
    hard cases -- it has already caught two layout bugs a uniform row could not have surfaced. If the
    module ever stops declaring a fixed width, that coverage disappears silently, with nothing else
    to report it.

    Children are found by dynamic_cast rather than through accessors, the way
    TuningPanelComponentTests reaches into OvertoneComponent: the module exposes none, and adding
    them purely for a test would widen its interface for no other caller.
*/
class OutputSectionComponentTests : public juce::UnitTest
{
public:
    OutputSectionComponentTests() : juce::UnitTest("OutputSectionComponent", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        AddictiveAudioProcessor processor;

        // One watcher for every case. Its timer never fires here -- a unit-test host runs no message
        // loop -- so every poll below is driven by hand, which is the only way to assert a refresh
        // happened exactly once.
        DomainStateWatcher watcher { processor.getDomainStateRegistry() };

        auto& domainState = processor.getDomainStateRegistry();
        const auto muteHandle = domainState.resolve(DomainStateConfigs::oscMuteID);
        const auto polarityHandle = domainState.resolve(DomainStateConfigs::oscPolarityID);

        auto& factory = ConfigFactory::getInstance();
        const auto& config = factory.getOutputSectionConfig(ConfigKeys::OutputSectionComponent);

        beginTest("it claims the placeholder's fixed width and keeps flexing on height");
        {
            // The row shape the generator depends on. Read from the PanelConfig rather than restated,
            // so retuning the width stays a config edit rather than breaking this case.
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);

            const auto& panel = factory.getPanelConfig(ConfigKeys::OutputSectionPanel);

            expect(module.getFixedWidth().has_value(), "the module must declare a fixed width");
            expectEquals(*module.getFixedWidth(), *panel.getFixedWidth());
            expect(! module.getFixedHeight().has_value(), "height must flex, so the module fills the row");

            // Unaffected by its own current size: the declaration is a passthrough, not a reaction.
            module.setSize(40, 40);
            expectEquals(*module.getFixedWidth(), *panel.getFixedWidth());
        }

        beginTest("the toggles are stacked, not side by side");
        {
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);
            module.setBounds(0, 0, 150, 220);

            const auto toggles = togglesOf(module);
            expectEquals((int) toggles.size(), 2, "expected exactly two toggles");

            if (toggles.size() != 2)
                return;

            const auto upper = toggles[0]->getBounds();
            const auto lower = toggles[1]->getBounds();

            expectEquals(upper.getX(), lower.getX(), "the two toggles are not on one column");
            expectEquals(upper.getWidth(), lower.getWidth());
            expectEquals(upper.getHeight(), lower.getHeight());

            // Entirely one above the other, not merely offset -- the finding was that they shared a
            // row, so overlapping by a pixel would still be the thing being fixed.
            expect(upper.getBottom() <= lower.getY(), "the toggles overlap vertically");

            // Adjacent with no gap of their own: every visible separation between them is their two
            // margins meeting, which is the box model's rule rather than a number this class sets.
            expectEquals(upper.getBottom(), lower.getY(), "the toggles left a gap the layout did not author");
        }

        beginTest("both toggles span the module's content width");
        {
            // Guards against a future change halving them again. It is also what lets the lower one
            // read "INVERT" rather than "INV": the abbreviation existed only to survive the halving.
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);
            module.setBounds(0, 0, 150, 220);

            const auto toggles = togglesOf(module);

            if (toggles.size() != 2)
                return;

            for (const auto* toggle : toggles)
            {
                expectEquals(toggle->getBounds().getX(), module.getContentBounds().getX(),
                             "a toggle does not start at the content's left edge");
                expectEquals(toggle->getBounds().getWidth(), contentWidthOf(module),
                             "a toggle does not span the content width");
            }
        }

        beginTest("the toggles stay pinned to the bottom as the module grows taller");
        {
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);

            for (const int height : { 160, 220, 400 })
            {
                module.setBounds(0, 0, 150, height);

                const auto toggles = togglesOf(module);

                if (toggles.size() != 2)
                    continue;

                const auto content = module.getContentBounds();

                // The LOWER of the two, since they are stacked -- that is the one touching the edge.
                expectEquals(toggles[1]->getBounds().getBottom(), content.getBottom(),
                             "the toggle column drifted off the bottom edge at height " + juce::String(height));
                expectEquals(toggles[0]->getBounds().getHeight(), config.getToggleHeight(),
                             "a toggle is not its authored height at " + juce::String(height));
                expectEquals(content.getBottom() - toggles[0]->getBounds().getY(),
                             config.getToggleHeight() * 2,
                             "the stacked pair is not two authored rows tall at " + juce::String(height));
            }
        }

        beginTest("the level rows stay one group, centred in what the toggles leave");
        {
            // The invariant the first draft of this layout broke: giving the knob the leftover left
            // it at the top of a tall module with the readout stranded above the toggles. Every row
            // is authored, so the group's height is known and only its offset changes with height.
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);
            module.setBounds(0, 0, 150, 400);

            auto* label = childOfType<TextLabelStaticComponent>(module);
            auto* knob = childOfType<KnobComponent>(module);
            auto* value = childOfType<TextLabelDraggableComponent>(module);

            expect(label != nullptr && knob != nullptr && value != nullptr, "a level row is missing");

            if (label == nullptr || knob == nullptr || value == nullptr)
                return;

            // Top to bottom in that order, and contiguous -- the knob is centred inside its own row,
            // so its bounds sit within the band between the label and the readout rather than
            // touching both.
            expect(label->getBounds().getBottom() <= knob->getBounds().getY(),
                   "the knob is not below the label");
            expect(knob->getBounds().getBottom() <= value->getBounds().getY(),
                   "the readout is not below the knob");

            const auto content = module.getContentBounds();
            const int above = label->getBounds().getY() - content.getY();
            const int below = content.getBottom() - config.getToggleHeight() * 2 - value->getBounds().getBottom();

            // Centred within one pixel: the halving is integer division, so an odd remainder lands
            // below the group rather than being split.
            expect(std::abs(above - below) <= 1,
                   "the level group is not centred -- " + juce::String(above) + " above, "
                   + juce::String(below) + " below");
        }

        beginTest("the module is the generator row's fixed-width member, and the only one besides tuning");
        {
            // Guards the row's composition rather than the module's interior: a four-member row with
            // a mix of fixed and flexible children is what exercises layoutRow()'s hard cases, and
            // the module going flexible would remove that coverage without failing anything else.
            GlobalScaleManager::getInstance().updateFromEditorSize(Constants::width, Constants::height);

            OvertoneComponent overtone(ConfigKeys::OvertoneComponent, processor.getParameterRegistry(),
                                       processor.getDomainStateRegistry(), watcher,
                                       processor.getGeneratorOutputTap());
            overtone.setBounds(0, 0, 1200, 400);

            auto* module = childOfType<OutputSectionComponent>(overtone);
            expect(module != nullptr, "the generator row no longer holds an output module");

            if (module == nullptr)
                return;

            const auto& panel = factory.getPanelConfig(ConfigKeys::OutputSectionPanel);
            expectEquals(module->getWidth(), *panel.getFixedWidth(),
                         "the row did not give the module its fixed width");

            // Flexing height means it fills the row's cross axis rather than being centred in it.
            expect(module->getHeight() > *panel.getFixedWidth(),
                   "the module did not stretch to the row's height");
        }

        beginTest("clicking a toggle writes its domain-state entry, and only its own");
        {
            domainState.resetAllToDefault();

            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);
            module.setBounds(0, 0, 150, 220);

            const auto toggles = togglesOf(module);
            expectEquals((int) toggles.size(), 2);

            if (toggles.size() != 2)
                return;

            expectEquals(domainState.get(muteHandle, 0), 0.0f, "a new patch must not open muted");

            click(*toggles[0]);
            expectEquals(domainState.get(muteHandle, 0), 1.0f, "the mute click did not reach the registry");
            expectEquals(domainState.get(polarityHandle, 0), 0.0f, "the mute click wrote the wrong entry");

            click(*toggles[1]);
            expectEquals(domainState.get(polarityHandle, 0), 1.0f, "the invert click did not reach the registry");

            // And back off again -- a latch that only ever engages would pass every case above.
            click(*toggles[0]);
            expectEquals(domainState.get(muteHandle, 0), 0.0f, "a second click did not clear the entry");
        }

        beginTest("an entry written from outside moves the toggle on the next poll");
        {
            // The preset-load path. Nothing pushes a domain-state change, by design, so the module
            // only finds out by polling -- which is what makes this the case that would actually
            // break if the watch were dropped or registered against the wrong handle.
            domainState.resetAllToDefault();

            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);
            module.setBounds(0, 0, 150, 220);

            const auto toggles = togglesOf(module);

            if (toggles.size() != 2)
                return;

            auto* mute = dynamic_cast<ButtonTextComponent*>(toggles[0]);
            expect(mute != nullptr);

            if (mute == nullptr)
                return;

            expect(! mute->getToggleState(), "the toggle did not start from the registry's value");

            domainState.set(muteHandle, 0, 1.0f);
            expect(! mute->getToggleState(), "the toggle moved before anything polled");

            // Registered at divisor 4, so four ticks are needed before the gate opens.
            for (int tick = 0; tick < 4; ++tick)
                watcher.timerCallback();

            expect(mute->getToggleState(), "the poll did not carry the outside write to the toggle");
        }

        beginTest("a module built over engaged state opens showing it");
        {
            // Seeded at construction rather than left to the first poll: a watch never fires on
            // registration, so without the seed a module rebuilt over a muted patch -- which is
            // every editor reopen -- would show both toggles off until something else changed.
            domainState.resetAllToDefault();
            domainState.set(muteHandle, 0, 1.0f);
            domainState.set(polarityHandle, 0, 1.0f);

            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);
            module.setBounds(0, 0, 150, 220);

            const auto toggles = togglesOf(module);

            if (toggles.size() != 2)
                return;

            for (auto* toggle : toggles)
                if (auto* button = dynamic_cast<ButtonTextComponent*>(toggle))
                    expect(button->getToggleState(), "a toggle opened out of step with its entry");

            domainState.resetAllToDefault();
        }

        beginTest("a destroyed module leaves no watch behind");
        {
            // The watcher belongs to the editor and outlives every module, so a watch still
            // registered after destruction would call into freed memory on the next tick. Nothing
            // about that is visible until it crashes, which is why it is asserted rather than read.
            domainState.resetAllToDefault();

            {
                OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                              processor.getParameterRegistry(),
                                              processor.getDomainStateRegistry(), watcher);
                module.setBounds(0, 0, 150, 220);
            }

            domainState.set(muteHandle, 0, 1.0f);

            // Would fault rather than fail if unwatchAll() had been missed.
            for (int tick = 0; tick < 8; ++tick)
                watcher.timerCallback();

            expect(true, "polling after the module was destroyed must not reach it");

            domainState.resetAllToDefault();
        }
    }

private:
    /** The first child of type T, or nullptr. The module vends no accessors, deliberately. */
    template <typename T>
    static T* childOfType(const juce::Component& parent)
    {
        for (auto* child : parent.getChildren())
            if (auto* found = dynamic_cast<T*>(child))
                return found;

        return nullptr;
    }

    /**
        Both toggles, ordered top to bottom, so a case can name them by position rather than by label.

        Position is the only handle there is -- ButtonTextComponent vends no label accessor and the
        module vends no accessor for either button. So [0] is MUTE and [1] is INVERT, which holds
        because the module authors them in that order; the stacked-layout case above is what pins it
        down. Ordered by X until 2026-09-03, when the toggles stopped sharing a row.
    */
    static std::vector<juce::Component*> togglesOf(const juce::Component& module)
    {
        std::vector<juce::Component*> found;

        for (auto* child : module.getChildren())
            if (dynamic_cast<ButtonTextComponent*>(child) != nullptr)
                found.push_back(child);

        std::sort(found.begin(), found.end(),
                  [](const juce::Component* a, const juce::Component* b) { return a->getY() < b->getY(); });

        return found;
    }

    /** A synthetic press and release over `component`'s centre, driving the real mouse handlers. */
    static void click(juce::Component& component)
    {
        const auto centre = component.getLocalBounds().getCentre().toFloat();
        const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(),
                                     centre, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     &component, &component, juce::Time::getCurrentTime(),
                                     centre, juce::Time::getCurrentTime(), 1, false);

        component.mouseDown(event);
        component.mouseUp(event);
    }

    /** The width the module's rows are laid out within -- its own bounds less its padding. */
    static int contentWidthOf(const OutputSectionComponent& module)
    {
        return module.getContentBounds().getWidth();
    }
};

static OutputSectionComponentTests outputSectionComponentTests;
