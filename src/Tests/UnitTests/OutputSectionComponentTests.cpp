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
#include "Graphics/Units/OutputSectionComponent.h"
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

            // Separated by an authored gap on top of their two margins meeting. It was margins alone
            // until 2026-09-04, when the developer asked for visible vertical spacing between the
            // two -- so the layout now sets a number here rather than leaving it to the box model.
            expectEquals(lower.getY() - upper.getBottom(), config.getToggleSpacing(),
                         "the gap between the toggles is not the authored spacing");
        }

        beginTest("the readout and both toggles share one centred band");
        {
            // The developer's finding, stated as a test: three controls each running the module's
            // whole content width read as a stack of bars rather than as a level control and its two
            // switches. They now sit in one band narrower than the content, centred on it -- which is
            // what makes them line up with the knob above.
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);
            module.setBounds(0, 0, 150, 220);

            const auto toggles = togglesOf(module);
            auto* value = childOfType<TextLabelDraggableComponent>(module);

            expect(toggles.size() == 2 && value != nullptr, "a banded control is missing");

            if (toggles.size() != 2 || value == nullptr)
                return;

            const int contentCentre = module.getContentBounds().getCentreX();

            std::vector<const juce::Component*> banded { value, toggles[0], toggles[1] };

            for (const auto* control : banded)
            {
                expectEquals(control->getBounds().getWidth(), config.getControlWidth(),
                             "a banded control is not the authored control width");

                // Within a pixel: the band is centred by integer division, so an odd remainder puts
                // the control half a pixel off the content's own centre.
                expect(std::abs(control->getBounds().getCentreX() - contentCentre) <= 1,
                       "a banded control is not centred on the content");
            }

            // The point of the band. Without this the case would still pass if controlWidth were
            // authored equal to the content width, which is the thing being fixed.
            expect(config.getControlWidth() < contentWidthOf(module),
                   "the control band is not narrower than the content");
        }

        beginTest("the module insets its rows from its own border");
        {
            // The developer's finding, 2026-09-04: the invert button sat flush against the module's
            // bottom edge, with only its own 3px margin between the label and the border.
            //
            // The module authored a padding key from the day it was written and NOTHING READ IT --
            // PanelComponent::getPaddingKey() answers from the PanelConfig, and this module's panel
            // authors none. So this case is as much about the field being live as about the gap: it
            // asserts the inset against the authored EdgeConfig rather than against a number, so
            // retuning the edge moves the expectation with it.
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);
            module.setBounds(0, 0, 150, 220);

            const auto paddingKey = config.getPaddingKey();
            expect(paddingKey.has_value(), "the module authors no padding to inset by");

            if (! paddingKey.has_value())
                return;

            const auto& padding = factory.getEdgeConfig(*paddingKey);
            const auto content = module.getContentBounds();
            const auto bounds = module.getLocalBounds();

            expectEquals(content.getY() - bounds.getY(), padding.getTop());
            expectEquals(bounds.getBottom() - content.getBottom(), padding.getBottom());
            expectEquals(content.getX() - bounds.getX(), padding.getLeft());
            expectEquals(bounds.getRight() - content.getRight(), padding.getRight());

            // The complaint itself, said in the terms it was made in: the lower toggle clears the
            // module's own bottom edge rather than running into it.
            const auto toggles = togglesOf(module);

            if (toggles.size() != 2)
                return;

            expect(toggles[1]->getBounds().getBottom() < bounds.getBottom(),
                   "the invert toggle still runs into the module's bottom edge");
        }

        beginTest("the band is wide enough for the knob");
        {
            // The invariant the layout actually holds. The band and the knob are authored as two
            // separate numbers on purpose -- the module decides the band, the knob decides its own
            // size -- so equality would forbid the divergence that separation exists for. A band
            // NARROWER than the knob is the case that would leave the knob sticking out of the
            // column, and that is what is asserted.
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);
            module.setBounds(0, 0, 150, 220);

            const auto& knobConfig = factory.getKnobConfig(config.getKnobKey());
            const auto knobWidth = knobConfig.getFixedWidth();
            auto* knob = childOfType<KnobComponent>(module);

            expect(knob != nullptr, "the level knob is missing");
            expect(knobWidth.has_value(), "the level knob authors no fixed width to line up with");

            if (knob == nullptr || ! knobWidth.has_value())
                return;

            expect(config.getControlWidth() >= *knobWidth,
                   "the control band is narrower than the knob it is meant to line up with");
            expectEquals(knob->getBounds().getWidth(), *knobWidth,
                         "the knob is not laid out at its authored width");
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
                             togglePairHeight(config),
                             "the stacked pair is not two authored rows plus its gap at "
                                 + juce::String(height));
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
            const int below = content.getBottom() - togglePairHeight(config) - value->getBounds().getBottom();

            // Centred within one pixel: the halving is integer division, so an odd remainder lands
            // below the group rather than being split.
            expect(std::abs(above - below) <= 1,
                   "the level group is not centred -- " + juce::String(above) + " above, "
                   + juce::String(below) + " below");
        }

        beginTest("at the module's minimum height the readout is squeezed, not the toggles");
        {
            // The degradation order, which is a contract rather than an accident: the toggles come
            // off the bottom first, so they keep their authored height at any module height and the
            // level group -- the readout's row last of all -- is what gives way. Worth pinning now
            // that this is a shared Graphics/Units/ component: the real generator row is comfortably
            // past the minimum, but a future host of it need not be.
            //
            // The minimum is computed from the config rather than written down, so retuning any row
            // height moves it here too.
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);
            module.setBounds(0, 0, 150, 220);

            const int padding = module.getHeight() - module.getContentBounds().getHeight();
            const int minimum = padding + config.getLabelHeight() + config.getKnobHeight()
                                    + config.getValueHeight() + togglePairHeight(config);

            module.setBounds(0, 0, 150, minimum - 6);

            const auto toggles = togglesOf(module);
            auto* value = childOfType<TextLabelDraggableComponent>(module);

            expect(toggles.size() == 2 && value != nullptr, "a control is missing under the minimum");

            if (toggles.size() != 2 || value == nullptr)
                return;

            for (const auto* toggle : toggles)
                expectEquals(toggle->getBounds().getHeight(), config.getToggleHeight(),
                             "a toggle gave way instead of the level group");

            expectEquals(toggles[1]->getBounds().getBottom(), module.getContentBounds().getBottom(),
                         "the toggle column left the bottom edge under the minimum");

            // Nothing overlaps: squeezed is acceptable, drawn on top of each other is not.
            expect(value->getBounds().getBottom() <= toggles[0]->getBounds().getY(),
                   "the readout overlaps the toggles under the minimum");
        }

        beginTest("the module is the generator row's fixed-width member, and the only one besides tuning");
        {
            // Guards the row's composition rather than the module's interior: a four-member row with
            // a mix of fixed and flexible children is what exercises layoutRow()'s hard cases, and
            // the module going flexible would remove that coverage without failing anything else.
            GlobalScaleManager::getInstance().updateFromEditorWidth(Constants::width);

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

        beginTest("the level descriptor and both toggles are Title Case");
        {
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry(), watcher);

            // Literal strings rather than a case predicate: a predicate passes on "Polarity" as
            // readily as on "Invert", and the word chosen is as much of the contract as the case.
            if (auto* level = childOfType<TextLabelStaticComponent>(module))
                expectEquals(level->getText(), juce::String("Volume"));
            else
                expect(false, "the module has no descriptor label");

            const auto toggles = togglesOf(module);

            expectEquals((int) toggles.size(), 2, "expected two toggles");

            if (toggles.size() == 2)
            {
                expectEquals(dynamic_cast<ButtonTextComponent*>(toggles[0])->getLabel(), juce::String("Mute"));
                expectEquals(dynamic_cast<ButtonTextComponent*>(toggles[1])->getLabel(), juce::String("Invert"));
            }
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

        Position is the only handle there is -- the module vends no accessor for either button. So
        [0] is "Mute" and [1] is "Invert", which holds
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

    /**
        The height the stacked toggle pair claims: two authored rows plus the gap between them.

        Derived rather than written down, so retuning either number moves every case that measures
        past the pair rather than leaving one of them asserting an old total.
    */
    static int togglePairHeight(const OutputSectionConfig& config)
    {
        return config.getToggleHeight() * 2 + config.getToggleSpacing();
    }
};

static OutputSectionComponentTests outputSectionComponentTests;
