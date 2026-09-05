/*
  ==============================================================================

    EffectsStripLayoutTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Generate/Overtone/Units/EffectsStripComponent.h"
#include "Generate/Overtone/Units/HarmonicGlobalsComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "PluginProcessor.h"
#include "StubInsertLibrary.h"

//==============================================================================

/**
    Covers the chain strip's slot arithmetic and the flow path's shape.

    Most of it runs against the pure static slotBoundsIn() rather than against a constructed strip,
    which is the same split tunedSemitoneOffset() and WaveformTrigger already make: the division of
    a width into six slots and six gutters is a rule, so it can be swept across every width the
    plugin might be resized to instead of being sampled at whatever width a component happened to be
    given. A handful of cases still go through the component, because the arithmetic can be perfect
    while nothing calls it.

    The two properties that matter pull against each other, and stating both is the point. The slots
    must TILE the content exactly -- no ragged right edge, whatever the width -- and they must stay
    the same width AS EACH OTHER. Integer division cannot deliver both: six slots out of a width not
    divisible by six differ somewhere. So the claim under test is the honest pair -- exact tiling,
    and widths differing by at most one pixel. What that rules out is accumulated drift, where
    repeated subtraction of a rounded-down width leaves the last slot several pixels short, which is
    the failure this whole arrangement exists to rule out.
*/
class EffectsStripLayoutTests : public juce::UnitTest
{
public:
    EffectsStripLayoutTests() : juce::UnitTest("EffectsStripComponent layout", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        AddictiveAudioProcessor processor;

        const auto& config = ConfigFactory::getInstance()
                                 .getEffectsStripConfig(ConfigKeys::EffectsStripComponent);

        const int leftGutter = config.getLeftGutter();
        const int gutterWidth = config.getGutterWidth();

        beginTest("six slots tile the content exactly, at every width");
        {
            // Swept rather than sampled. A tiling bug that only bites where the width divides
            // unevenly is invisible at one convenient number, and the strip is resized freely.
            for (int width = minimumUsefulWidth(leftGutter, gutterWidth); width <= 1400; ++width)
            {
                const juce::Rectangle<int> content(0, 0, width, 76);

                const auto first = EffectsStripComponent::slotBoundsIn(content, 0, leftGutter, gutterWidth);
                const auto last = EffectsStripComponent::slotBoundsIn(content, EffectsStripComponent::slotCount - 1,
                                                                      leftGutter, gutterWidth);

                if (first.getX() != content.getX() + leftGutter)
                {
                    expect(false, "the leftmost slot does not start after the left gutter at width "
                                      + juce::String(width));
                    break;
                }

                if (last.getRight() != content.getRight())
                {
                    expect(false, "the rightmost slot leaves a ragged edge at width " + juce::String(width));
                    break;
                }
            }

            expect(true);
        }

        beginTest("every gap between slots is exactly one gutter");
        {
            for (int width = minimumUsefulWidth(leftGutter, gutterWidth); width <= 1400; ++width)
            {
                const juce::Rectangle<int> content(0, 0, width, 76);
                bool ok = true;

                for (int index = 0; index + 1 < EffectsStripComponent::slotCount; ++index)
                {
                    const auto left = EffectsStripComponent::slotBoundsIn(content, index, leftGutter, gutterWidth);
                    const auto right = EffectsStripComponent::slotBoundsIn(content, index + 1, leftGutter, gutterWidth);

                    if (right.getX() - left.getRight() != gutterWidth)
                        ok = false;
                }

                if (! ok)
                {
                    expect(false, "a gap was not one gutter at width " + juce::String(width));
                    break;
                }
            }

            expect(true);
        }

        beginTest("no slot drifts more than a pixel from its neighbours");
        {
            // The property "no accumulated rounding drift" actually reduces to: every slot is
            // within a pixel of every other. Repeated subtraction of a rounded-down width passes a
            // check on any one pair and fails this one, because the shortfall lands entirely on the
            // last slot.
            for (int width = minimumUsefulWidth(leftGutter, gutterWidth); width <= 1400; ++width)
            {
                const juce::Rectangle<int> content(0, 0, width, 76);

                int narrowest = std::numeric_limits<int>::max();
                int widest = 0;

                for (int index = 0; index < EffectsStripComponent::slotCount; ++index)
                {
                    const int slotWidth = EffectsStripComponent::slotBoundsIn(content, index,
                                                                             leftGutter, gutterWidth).getWidth();
                    narrowest = juce::jmin(narrowest, slotWidth);
                    widest = juce::jmax(widest, slotWidth);
                }

                if (widest - narrowest > 1)
                {
                    expect(false, "slot widths differ by " + juce::String(widest - narrowest)
                                      + " at width " + juce::String(width));
                    break;
                }
            }

            expect(true);
        }

        beginTest("a strip too narrow for its gutters produces no negative slots");
        {
            // Not a width the plugin can actually reach, but a layout pass runs before the first
            // real setBounds() and a negative rectangle is how that turns into an assertion inside
            // JUCE rather than into a small picture.
            for (int width = 0; width < 200; ++width)
            {
                const juce::Rectangle<int> content(0, 0, width, 76);

                for (int index = 0; index < EffectsStripComponent::slotCount; ++index)
                {
                    const auto bounds = EffectsStripComponent::slotBoundsIn(content, index, leftGutter, gutterWidth);

                    if (bounds.getWidth() < 0 || bounds.getHeight() < 0)
                    {
                        expect(false, "slot " + juce::String(index) + " went negative at width "
                                          + juce::String(width));
                        return;
                    }
                }
            }

            expect(true);
        }

        beginTest("the locked slot is the leftmost, and it is the strip's only child");
        {
            DomainStateWatcher watcher(processor.getDomainStateRegistry());
            StubInsertLibrary library;
            EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                        processor.getParameterRegistry(),
                                        processor.getDomainStateRegistry(), watcher, library);
            strip.setBounds(0, 0, 1190, 76);

            auto* locked = lockedSlotOf(strip);
            expect(locked != nullptr, "the strip did not build a locked slot");

            if (locked == nullptr)
                return;

            // Index 0 is leftmost AND last in signal order, which is the arrangement most likely to
            // be silently reversed by someone reading the picture rather than the reasoning.
            expectEquals(locked->getBounds().toString(), strip.getSlotBounds(0).toString());

            for (int index = 1; index < EffectsStripComponent::slotCount; ++index)
                expect(strip.getSlotBounds(index).getX() > locked->getBounds().getX(),
                       "slot " + juce::String(index) + " is not right of the locked slot");

            // Six real slots now, where this once asserted one: the five insert slots became
            // components when the face was built, and each draws its own empty state.
            expectEquals(strip.getNumChildComponents(), EffectsStripComponent::slotCount,
                         "the strip does not hold one component per slot");
        }

        beginTest("a block's screen slot is its position mirrored, never its position");
        {
            // The conversion most likely to be written as the identity, and the one whose being
            // wrong reverses the entire chain with nothing on screen to say so. Position 0 is FIRST
            // in signal order and therefore RIGHTMOST; slot 0 is leftmost and is the locked slot.
            expectEquals(EffectsStripComponent::positionForSlotIndex(EffectsStripComponent::slotCount - 1), 0,
                         "the rightmost slot is not the first position");
            expectEquals(EffectsStripComponent::positionForSlotIndex(1),
                         EffectsStripComponent::insertSlotCount - 1,
                         "the leftmost insert slot is not the last position");
            expectEquals(EffectsStripComponent::positionForSlotIndex(EffectsStripComponent::lockedSlotIndex), -1,
                         "the locked slot reported a chain position");
        }

        beginTest("the flow turns up, and it turns up inside the left gutter");
        {
            DomainStateWatcher watcher(processor.getDomainStateRegistry());
            StubInsertLibrary library;
            EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                        processor.getParameterRegistry(),
                                        processor.getDomainStateRegistry(), watcher, library);
            strip.setBounds(0, 0, 1190, 76);

            const auto flow = strip.getFlowBounds();
            const auto firstSlot = strip.getSlotBounds(0);

            expect(! flow.isEmpty(), "the strip drew no flow at all");

            // The up-turn is the whole reason the flow is one gesture rather than a row of arrows,
            // so "it reaches the top edge" is the claim, not "it is tall".
            expectEquals(flow.getY(), 0, "the flow does not reach the strip's top edge");

            // Inside the left gutter means: left of the first slot, and not off the component.
            expect(flow.getX() >= 0, "the flow starts outside the strip");
            expect(flow.getX() < firstSlot.getX(),
                   "the flow does not turn up before the leftmost slot");

            // And it runs the whole way to the last gutter, where the signal enters. Not to the
            // rightmost slot's RIGHT edge: the strip reserves no gutter there -- that edge is the
            // content's own -- so the entry gutter is as far right as anything can be drawn.
            expectEquals(flow.getRight(), strip.getSlotBounds(EffectsStripComponent::slotCount - 1).getX(),
                         "the flow does not reach the entry gutter");
        }

        beginTest("slot bounds follow a resize");
        {
            DomainStateWatcher watcher(processor.getDomainStateRegistry());
            StubInsertLibrary library;
            EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                        processor.getParameterRegistry(),
                                        processor.getDomainStateRegistry(), watcher, library);

            strip.setBounds(0, 0, 1190, 76);
            const auto wide = strip.getSlotBounds(3);

            strip.setBounds(0, 0, 700, 76);
            const auto narrow = strip.getSlotBounds(3);

            expect(narrow.getWidth() < wide.getWidth(),
                   "a narrower strip did not narrow its slots");

            // Slots absorbing the change rather than the right edge going ragged is the whole
            // argument for deriving the width instead of authoring it, so the tiling has to survive
            // the resize and not merely have held at the width the strip was first given.
            for (int index = 0; index + 1 < EffectsStripComponent::slotCount; ++index)
                expectEquals(strip.getSlotBounds(index + 1).getX() - strip.getSlotBounds(index).getRight(),
                             ConfigFactory::getInstance()
                                 .getEffectsStripConfig(ConfigKeys::EffectsStripComponent).getGutterWidth(),
                             "the gap after slot " + juce::String(index) + " survived the resize wrong");
        }
    }

private:
    /** The narrowest content width worth sweeping: one pixel of slot each, plus every gutter. */
    static int minimumUsefulWidth(const int leftGutter, const int gutterWidth)
    {
        return leftGutter + (EffectsStripComponent::slotCount - 1) * gutterWidth
                   + EffectsStripComponent::slotCount;
    }

    static HarmonicGlobalsComponent* lockedSlotOf(const juce::Component& parent)
    {
        for (auto* child : parent.getChildren())
            if (auto* slot = dynamic_cast<HarmonicGlobalsComponent*>(child))
                return slot;

        return nullptr;
    }
};

static EffectsStripLayoutTests effectsStripLayoutTests;
