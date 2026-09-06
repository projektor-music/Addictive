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
    which is the same split tunedSemitoneOffset() and WaveformTrigger already make: dividing a width
    into slots and gutters is a rule, so it can be swept across every width the plugin might be
    resized to instead of being sampled at whatever width a component happened to be given. A handful
    of cases still go through the component, because the arithmetic can be perfect while nothing
    calls it.

    **The division is not six equal slots, as of 2026-09-06.** Slot 0 is the LOCKED slot and takes a
    fixed width off the left -- the same width as the tuning column above it -- and the five insert
    slots tile whatever is left. So there are two claims here rather than one, and they are asserted
    separately: the locked slot's width is a constant the strip does not get to decide, and the five
    insert slots divide the remainder.

    The two properties that matter about that remainder pull against each other, and stating both is
    the point. The insert slots must TILE it exactly -- no ragged right edge, whatever the width --
    and they must stay the same width AS EACH OTHER. Integer division cannot deliver both: five slots
    out of a width not divisible by five differ somewhere. So the claim under test is the honest pair
    -- exact tiling, and widths differing by at most one pixel. What that rules out is accumulated
    drift, where repeated subtraction of a rounded-down width leaves the last slot several pixels
    short, which is the failure this whole arrangement exists to rule out.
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

        const int gutterWidth = config.getGutterWidth();

        // The locked slot's own fixed width, read from the panel config that owns it rather than
        // restated here. That is the single-owner rule the strip itself follows: getSlotBounds()
        // reads the same number off the locked slot, so a test authoring its own copy could agree
        // with a strip that had stopped asking.
        const int lockedWidth = ConfigFactory::getInstance()
                                    .getPanelConfig(ConfigKeys::HarmonicGlobalsPanel)
                                    .getFixedWidth().value_or(0);

        beginTest("the locked slot keeps its fixed width at every strip width");
        {
            // The one slot whose width is not this function's to decide. Swept including widths far
            // too narrow to hold it, because a layout pass runs before the first real setBounds()
            // and the locked slot must not be the thing that absorbs an impossible width.
            for (int width = 0; width <= 2000; ++width)
            {
                const juce::Rectangle<int> content(0, 0, width, 76);
                const auto locked = EffectsStripComponent::slotBoundsIn(content, 0, lockedWidth, gutterWidth);

                if (locked.getWidth() != lockedWidth)
                {
                    expect(false, "the locked slot was " + juce::String(locked.getWidth())
                                      + " wide, not " + juce::String(lockedWidth)
                                      + ", at strip width " + juce::String(width));
                    break;
                }
            }

            expect(true);
        }

        beginTest("slot 0 starts flush at the content's left edge");
        {
            // The removed left gutter, asserted so it cannot quietly come back. It existed only to
            // hold the flow's up-turn, and the arrow left the strip on 2026-09-06.
            for (int width = 0; width <= 2000; ++width)
            {
                const juce::Rectangle<int> content(13, 0, width, 76);
                const auto locked = EffectsStripComponent::slotBoundsIn(content, 0, lockedWidth, gutterWidth);

                if (locked.getX() != content.getX())
                {
                    expect(false, "the locked slot was inset by "
                                      + juce::String(locked.getX() - content.getX())
                                      + " at width " + juce::String(width));
                    break;
                }
            }

            expect(true);
        }

        beginTest("the five insert slots tile the remainder exactly");
        {
            // Swept rather than sampled. A tiling bug that only bites where the remainder divides
            // unevenly is invisible at one convenient number, and the strip is resized freely.
            for (int width = minimumUsefulWidth(lockedWidth, gutterWidth); width <= 1400; ++width)
            {
                const juce::Rectangle<int> content(0, 0, width, 76);

                const auto last = EffectsStripComponent::slotBoundsIn(content,
                                                                      EffectsStripComponent::slotCount - 1,
                                                                      lockedWidth, gutterWidth);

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
            // Five gutters, not four: one between the locked slot and the first insert slot, and
            // four between the insert slots. The one after the locked slot is the easiest to lose
            // when a left gutter is removed from the other end of the same expression.
            for (int width = minimumUsefulWidth(lockedWidth, gutterWidth); width <= 1400; ++width)
            {
                const juce::Rectangle<int> content(0, 0, width, 76);
                bool ok = true;

                for (int index = 0; index + 1 < EffectsStripComponent::slotCount; ++index)
                {
                    const auto left = EffectsStripComponent::slotBoundsIn(content, index, lockedWidth, gutterWidth);
                    const auto right = EffectsStripComponent::slotBoundsIn(content, index + 1, lockedWidth, gutterWidth);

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

        beginTest("insert slot widths differ by at most one pixel");
        {
            // The property "no accumulated rounding drift" reduces to: every insert slot is within a
            // pixel of every other. Repeated subtraction of a rounded-down width passes a check on
            // any one pair and fails this one, because the shortfall lands entirely on the last slot.
            //
            // Slot 0 is excluded on purpose -- it is a fixed width and has no business matching the
            // others. Including it would make this case fail against a correct implementation.
            for (int width = minimumUsefulWidth(lockedWidth, gutterWidth); width <= 1400; ++width)
            {
                const juce::Rectangle<int> content(0, 0, width, 76);

                int narrowest = std::numeric_limits<int>::max();
                int widest = 0;

                for (int index = 1; index < EffectsStripComponent::slotCount; ++index)
                {
                    const int slotWidth = EffectsStripComponent::slotBoundsIn(content, index,
                                                                             lockedWidth, gutterWidth).getWidth();
                    narrowest = juce::jmin(narrowest, slotWidth);
                    widest = juce::jmax(widest, slotWidth);
                }

                if (widest - narrowest > 1)
                {
                    expect(false, "insert slot widths differ by " + juce::String(widest - narrowest)
                                      + " at width " + juce::String(width));
                    break;
                }
            }

            expect(true);
        }

        beginTest("a strip narrower than its own locked slot collapses rather than inverting");
        {
            // Not a width the plugin can actually reach, but a layout pass runs before the first
            // real setBounds() and a negative rectangle is how that turns into an assertion inside
            // JUCE rather than into a small picture. The locked slot alone is wider than most of
            // this range, so every insert slot here is being asked for a negative width.
            for (int width = 0; width < 400; ++width)
            {
                const juce::Rectangle<int> content(0, 0, width, 76);

                for (int index = 0; index < EffectsStripComponent::slotCount; ++index)
                {
                    const auto bounds = EffectsStripComponent::slotBoundsIn(content, index, lockedWidth, gutterWidth);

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

        beginTest("the flow is the gutter runs and nothing else");
        {
            // The up-turn left the strip on 2026-09-06. It was static -- it never dimmed and nothing
            // in the chain could change it -- so it had no business in the activeFlow/inactiveFlow
            // pair, which exists entirely to express occupancy through colour. OvertoneComponent
            // draws it now, because that is the only component that knows where both the tuning
            // column and the strip are.
            //
            // Asserted rather than assumed: a flow that still reached the strip's top edge would be
            // the up-turn surviving, and a flow starting left of the locked slot would be the
            // removed left gutter coming back.
            DomainStateWatcher watcher(processor.getDomainStateRegistry());
            StubInsertLibrary library;
            EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                        processor.getParameterRegistry(),
                                        processor.getDomainStateRegistry(), watcher, library);
            strip.setBounds(0, 0, 1190, 76);

            const auto flow = strip.getFlowBounds();
            const auto lockedBounds = strip.getSlotBounds(0);

            expect(! flow.isEmpty(), "the strip drew no flow at all");

            expect(flow.getY() > 0,
                   "the flow still reaches the strip's top edge, so the up-turn survived");
            expect(flow.getX() >= lockedBounds.getRight(),
                   "the flow starts left of the locked slot, so it is still turning up in a gutter");

            // And it still runs the whole way to the last gutter, where the signal enters. Not to
            // the rightmost slot's RIGHT edge: the strip reserves no gutter there -- that edge is
            // the content's own -- so the entry gutter is as far right as anything can be drawn.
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
    /**
        The narrowest content width worth sweeping: the whole locked slot, every gutter, and one
        pixel of each insert slot.
    */
    static int minimumUsefulWidth(const int lockedWidth, const int gutterWidth)
    {
        return lockedWidth + (EffectsStripComponent::slotCount - 1) * gutterWidth
                   + EffectsStripComponent::insertSlotCount;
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
