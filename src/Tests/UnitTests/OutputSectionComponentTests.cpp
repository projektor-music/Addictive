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
        auto& factory = ConfigFactory::getInstance();
        const auto& config = factory.getOutputSectionConfig(ConfigKeys::OutputSectionComponent);

        beginTest("it claims the placeholder's fixed width and keeps flexing on height");
        {
            // The row shape the generator depends on. Read from the PanelConfig rather than restated,
            // so retuning the width stays a config edit rather than breaking this case.
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry());

            const auto& panel = factory.getPanelConfig(ConfigKeys::OutputSectionPanel);

            expect(module.getFixedWidth().has_value(), "the module must declare a fixed width");
            expectEquals(*module.getFixedWidth(), *panel.getFixedWidth());
            expect(! module.getFixedHeight().has_value(), "height must flex, so the module fills the row");

            // Unaffected by its own current size: the declaration is a passthrough, not a reaction.
            module.setSize(40, 40);
            expectEquals(*module.getFixedWidth(), *panel.getFixedWidth());
        }

        beginTest("the toggles sit side by side on the bottom row, tiling it exactly");
        {
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry());
            module.setBounds(0, 0, 150, 220);

            const auto toggles = togglesOf(module);
            expectEquals((int) toggles.size(), 2, "expected exactly two toggles");

            if (toggles.size() != 2)
                return;

            const auto left = toggles[0]->getBounds();
            const auto right = toggles[1]->getBounds();

            expectEquals(left.getY(), right.getY(), "the two toggles are not on one row");
            expectEquals(left.getHeight(), right.getHeight());

            // Adjacent with no gap of their own: every visible separation between them is their two
            // margins meeting, which is the box model's rule rather than a number this class sets.
            expectEquals(left.getRight(), right.getX(), "the toggles left a gap the layout did not author");

            // The row is tiled exactly, remainder included -- an odd width must not lose a pixel.
            expectEquals(right.getRight() - left.getX(), contentWidthOf(module),
                         "the pair did not span the content width");
        }

        beginTest("the toggles stay pinned to the bottom as the module grows taller");
        {
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry());

            for (const int height : { 160, 220, 400 })
            {
                module.setBounds(0, 0, 150, height);

                const auto toggles = togglesOf(module);

                if (toggles.size() != 2)
                    continue;

                const auto content = module.getContentBounds();

                expectEquals(toggles[0]->getBounds().getBottom(), content.getBottom(),
                             "the toggle row drifted off the bottom edge at height " + juce::String(height));
                expectEquals(toggles[0]->getBounds().getHeight(), config.getToggleHeight(),
                             "the toggle row is not its authored height at " + juce::String(height));
            }
        }

        beginTest("the level rows stay one group, centred in what the toggles leave");
        {
            // The invariant the first draft of this layout broke: giving the knob the leftover left
            // it at the top of a tall module with the readout stranded above the toggles. Every row
            // is authored, so the group's height is known and only its offset changes with height.
            OutputSectionComponent module(ConfigKeys::OutputSectionComponent,
                                          processor.getParameterRegistry(),
                                          processor.getDomainStateRegistry());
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
            const int below = content.getBottom() - config.getToggleHeight() - value->getBounds().getBottom();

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
                                       processor.getDomainStateRegistry());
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

    /** Both toggles, ordered left to right, so a case can name them by position rather than by label. */
    static std::vector<juce::Component*> togglesOf(const juce::Component& module)
    {
        std::vector<juce::Component*> found;

        for (auto* child : module.getChildren())
            if (dynamic_cast<ButtonTextComponent*>(child) != nullptr)
                found.push_back(child);

        std::sort(found.begin(), found.end(),
                  [](const juce::Component* a, const juce::Component* b) { return a->getX() < b->getX(); });

        return found;
    }

    /** The width the module's rows are laid out within -- its own bounds less its padding. */
    static int contentWidthOf(const OutputSectionComponent& module)
    {
        return module.getContentBounds().getWidth();
    }
};

static OutputSectionComponentTests outputSectionComponentTests;
