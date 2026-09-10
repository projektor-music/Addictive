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
#include "Generate/Overtone/Units/InsertSlotComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "PluginProcessor.h"
#include "ScopedEditorScale.h"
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

    **Slot 0 draws one column past the width it shares with the tuning column, as of 2026-09-07.**
    That column is an eye judgement rather than a derivation -- the two right outlines already landed
    on the same column as arithmetic, and the slot still read as one pixel short -- so it is asserted
    against `sharedOutlineColumn` by name. A reader who checks only the bounds will find the edges
    agreeing without it and delete it.

    **Slot 0's width follows the editor-wide step, as of 2026-09-07.** Its fixed width exists to
    agree with the tuning column above it, and that column is scaled by layoutRow(); the slot is
    placed by the strip itself and so was not, which held the agreement at the reference size and
    broke it everywhere else. The step is applied where the width is READ -- in getSlotBounds() --
    and not inside slotBoundsIn(), which stays a pure static about arithmetic so it can go on being
    swept rather than sampled.

    **And slot 0 does not sit inside the content band at all, as of 2026-09-06.** It escapes on three
    sides -- left, top and bottom -- so its outlines land on the strip's BORDER box, the same lines
    the tuning column above it draws its own on. The top escape is one row further still, deliberately
    outside the parent so JUCE clips that outline row away rather than drawing a second line directly
    under the divider. Both halves are asserted here, and so is the half a reader will assume they
    broke: the five insert slots do not move with any of it.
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

        const auto overhang = realOverhang();

        beginTest("the locked slot keeps its fixed width at every strip width");
        {
            // The one slot whose width is not this function's to decide. Swept including widths far
            // too narrow to hold it, because a layout pass runs before the first real setBounds()
            // and the locked slot must not be the thing that absorbs an impossible width.
            for (int width = 0; width <= 2000; ++width)
            {
                const juce::Rectangle<int> content(0, 0, width, 76);
                const auto locked = EffectsStripComponent::slotBoundsIn(content, 0, lockedWidth,
                                                                        gutterWidth, {});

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
                const auto locked = EffectsStripComponent::slotBoundsIn(content, 0, lockedWidth,
                                                                        gutterWidth, {});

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
                                                                      lockedWidth, gutterWidth, {});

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
                    const auto left = EffectsStripComponent::slotBoundsIn(content, index, lockedWidth,
                                                                          gutterWidth, {});
                    const auto right = EffectsStripComponent::slotBoundsIn(content, index + 1, lockedWidth,
                                                                           gutterWidth, {});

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
                                                                             lockedWidth, gutterWidth,
                                                                             {}).getWidth();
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

        beginTest("the locked slot escapes the content band on three sides");
        {
            // Three sides, never four. Left, top and bottom come off the strip's border box so the
            // slot's outlines land on the same lines the tuning column above it draws its own on;
            // the right edge is the locked width's to decide and is asserted separately below.
            //
            // Swept over a content band with a non-zero origin, since an implementation subtracting
            // the overhang from a width or a height rather than from an edge passes at (0, 0) and
            // fails everywhere the strip actually sits.
            for (int width = 0; width <= 2000; ++width)
            {
                const juce::Rectangle<int> content(13, 7, width, 76);
                const auto locked = EffectsStripComponent::slotBoundsIn(content, 0, lockedWidth,
                                                                        gutterWidth, overhang);

                if (locked.getX() != content.getX() - overhang.left
                    || locked.getY() != content.getY() - overhang.top
                    || locked.getBottom() != content.getBottom() + overhang.bottom
                    || locked.getWidth() != lockedWidth)
                {
                    expect(false, "the locked slot was " + locked.toString() + " against a content band of "
                                      + content.toString() + " at width " + juce::String(width));
                    break;
                }
            }

            expect(true);
        }

        beginTest("the overhang does not move the insert slots");
        {
            // The guard that the locked slot's own spacing rules stay its own. The same sweep run
            // twice, once with no overhang and once with the real one: an implementation expanding
            // the whole content band before dividing it satisfies every other case here and fails
            // only this one, and it fails it by moving five slots the developer deliberately left
            // alone.
            for (int width = 0; width <= 2000; ++width)
            {
                const juce::Rectangle<int> content(13, 7, width, 76);
                bool ok = true;

                for (int index = 1; index < EffectsStripComponent::slotCount; ++index)
                    if (EffectsStripComponent::slotBoundsIn(content, index, lockedWidth, gutterWidth, {})
                            != EffectsStripComponent::slotBoundsIn(content, index, lockedWidth, gutterWidth,
                                                                   overhang))
                        ok = false;

                if (! ok)
                {
                    expect(false, "an insert slot moved with the overhang at width " + juce::String(width));
                    break;
                }
            }

            expect(true);
        }

        beginTest("the locked slot's right edge does not move with the overhang");
        {
            // Only the LEFT escape reaches the right edge, and it reaches it by moving the whole
            // slot rather than by stretching it. That is the alignment claim: the left edge on the
            // border box plus an unchanged locked width lands the right edge on the tuning column's
            // own right edge, with no second number authored anywhere to say so.
            //
            // The vertical escapes are swept independently to state the other half. An
            // implementation adding the top or bottom escape to the WIDTH is invisible in the
            // three-sides case above, which asserts the width against `lockedWidth` and would agree
            // with itself.
            const juce::Rectangle<int> content(13, 7, 1190, 76);
            const int expectedRight = content.getX() - overhang.left + lockedWidth;

            for (int vertical = 0; vertical <= 40; ++vertical)
            {
                const EffectsStripComponent::LockedSlotOverhang swept { overhang.left, vertical, vertical };
                const auto locked = EffectsStripComponent::slotBoundsIn(content, 0, lockedWidth,
                                                                        gutterWidth, swept);

                if (locked.getRight() != expectedRight)
                {
                    expect(false, "the locked slot's right edge was " + juce::String(locked.getRight())
                                      + ", not " + juce::String(expectedRight)
                                      + ", at a vertical overhang of " + juce::String(vertical));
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
            // Run against the real overhang as well as against none, because the overhang is added
            // to the locked slot's HEIGHT as well as moving its edges: a band already collapsed to
            // nothing must not come back inverted, and the escaping slot is the only one that could.
            for (const auto& sweptOverhang : { EffectsStripComponent::LockedSlotOverhang(), realOverhang() })
            {
                for (int width = 0; width < 400; ++width)
                {
                    const juce::Rectangle<int> content(0, 0, width, 76);

                    for (int index = 0; index < EffectsStripComponent::slotCount; ++index)
                    {
                        const auto bounds = EffectsStripComponent::slotBoundsIn(content, index, lockedWidth,
                                                                                gutterWidth, sweptOverhang);

                        if (bounds.getWidth() < 0 || bounds.getHeight() < 0)
                        {
                            expect(false, "slot " + juce::String(index) + " went negative at width "
                                              + juce::String(width));
                            return;
                        }
                    }
                }
            }

            expect(true);
        }

        beginTest("the locked slot draws one column past the tuning column");
        {
            // An EYE JUDGEMENT, and recorded as one. The arithmetic already agreed before this: the
            // slot's right outline landed on the same column the tuning column's units draw theirs
            // on, and the developer still read the slot as one pixel short on screen. So a reader
            // who checks the bounds will find the two edges agreeing and be tempted to delete the
            // constant -- which is exactly why this case names it rather than restating a number.
            //
            // Asserted against the tuning panel's own config, not against a literal 200: agreeing
            // with that column is the requirement, so a test restating the number would pass while
            // the two drifted apart.
            const int tuningWidth = ConfigFactory::getInstance()
                                        .getPanelConfig(ConfigKeys::TuningPanel)
                                        .getFixedWidth().value_or(0);

            expect(tuningWidth > 0, "the tuning column declares no width to sit one column past");

            for (const float requested : { 1.0f, 0.5f })
            {
                ScopedEditorScale scale(requested);
                const float step = ScopedEditorScale::current();

                DomainStateWatcher watcher(processor.getDomainStateRegistry());
                StubInsertLibrary library;
                EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                            processor.getParameterRegistry(),
                                            processor.getDomainStateRegistry(), watcher, library);
                strip.setBounds(0, 0, 1190, 76);

                // The strip's border box is where the slot's left outline lands, so the right edge
                // is that plus the column's on-screen width plus the extra column.
                const int expectedRight = strip.getBorderBounds().getX()
                                              + (int) std::round((float) tuningWidth * step)
                                              + EffectsStripComponent::sharedOutlineColumn;

                expectEquals(strip.getSlotBounds(EffectsStripComponent::lockedSlotIndex).getRight(),
                             expectedRight,
                             "the locked slot's right edge is not one column past the tuning column's, "
                                 "at step " + juce::String(step));
            }
        }

        beginTest("the gutter after the locked slot is one pixel narrower than the overhang alone");
        {
            // The other half of the same pixel, and the reason it was chosen rather than tolerated:
            // the gap between the locked slot and the first insert slot was gutter + overhang = 24,
            // and one pixel of the slot's own width takes it to the 23 the mockups measure against
            // the insert slots' 22.
            DomainStateWatcher watcher(processor.getDomainStateRegistry());
            StubInsertLibrary library;
            EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                        processor.getParameterRegistry(),
                                        processor.getDomainStateRegistry(), watcher, library);
            strip.setBounds(0, 0, 1190, 76);

            const int gap = strip.getSlotBounds(1).getX()
                                - strip.getSlotBounds(EffectsStripComponent::lockedSlotIndex).getRight();

            expectEquals(gap,
                         gutterWidth + strip.lockedSlotOverhang().left
                             - EffectsStripComponent::sharedOutlineColumn,
                         "the extra column did not come out of the gutter after the locked slot");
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

            // And it still runs the whole way in, past the entry slot's left edge and up to the
            // square that slot draws. Not to the rightmost slot's RIGHT edge: the strip reserves no
            // gutter there -- that edge is the content's own.
            expect(flow.getRight() >= strip.getSlotBounds(EffectsStripComponent::slotCount - 1).getX(),
                   "the flow does not reach the entry gutter");
        }

        beginTest("a run reaches what a slot DRAWS, which is its square when the slot is empty");
        {
            // The gutter runs used to end at the slot rectangles, which was the same thing until the
            // empty slot stopped filling its own rectangle on 2026-09-10. Ending there now leaves the
            // arrow stopping in open space, a whole slot-half short of the square it points at.
            DomainStateWatcher watcher(processor.getDomainStateRegistry());
            StubInsertLibrary library;
            library.addSimple(1, "Remap");

            HarmonicChainState chain(processor.getDomainStateRegistry(), processor.getParameterRegistry());

            EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                        processor.getParameterRegistry(),
                                        processor.getDomainStateRegistry(), watcher, library);
            strip.setBounds(0, 0, 1190, 76);

            const auto entryBounds = strip.getSlotBounds(EffectsStripComponent::slotCount - 1);
            auto* entrySlot = entryInsertSlotOf(strip);

            expect(entrySlot != nullptr, "the strip built no insert slots");

            if (entrySlot != nullptr)
            {
                // Asked of the slot rather than recomputed here: the claim is that the run reaches
                // the rectangle that slot actually draws, not that two components agree on one
                // expression.
                const int squareLeft = entrySlot->getX() + entrySlot->getDummyBounds().getX();

                expect(squareLeft > entryBounds.getX(),
                       "the square is not inside the slot, so this case proves nothing");
                expectEquals(strip.getFlowBounds().getRight(), squareLeft,
                             "the run stops at the empty slot's rectangle, short of the square it draws");

                // Occupied, the slot fills its rectangle again, so the run has to stop where it
                // always did -- otherwise it would be drawn underneath the face.
                chain.place(chain.getBlockAtPosition(0), 1);
                strip.resized();

                expectEquals(strip.getFlowBounds().getRight(), entryBounds.getX(),
                             "the run reaches into an OCCUPIED slot, where its face covers it");

                // Put back. One processor is shared by every case in this suite, so an effect left
                // in the chain here is an effect the next case starts with.
                chain.remove(chain.getBlockAtPosition(0));
            }
        }

        beginTest("every run left of an effect is lit, not only the one beside it");
        {
            // The signal runs right to left, so an effect anywhere upstream means every run left of
            // it carries a processed signal all the way to the globals. Lighting only the neighbour
            // says the effect's output stops one gutter later, which is the reading being fixed.
            DomainStateWatcher watcher(processor.getDomainStateRegistry());
            StubInsertLibrary library;
            library.addSimple(1, "Remap");

            HarmonicChainState chain(processor.getDomainStateRegistry(), processor.getParameterRegistry());

            EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                        processor.getParameterRegistry(),
                                        processor.getDomainStateRegistry(), watcher, library);
            strip.setBounds(0, 0, 1190, 76);

            for (int run = 0; run + 1 < EffectsStripComponent::slotCount; ++run)
                expect(! strip.isFlowRunActive(run),
                       "run " + juce::String(run) + " is lit with an empty chain");

            // The third slot from the right, so there are two runs on each side of it to tell apart.
            // Position counts from the RIGHT, slot index from the left, so position 2 is slot 3.
            chain.place(chain.getBlockAtPosition(2), 1);

            const int occupiedSlot = EffectsStripComponent::slotCount - 1 - 2;


            for (int run = 0; run + 1 < EffectsStripComponent::slotCount; ++run)
                expect(strip.isFlowRunActive(run) == (run < occupiedSlot),
                       "run " + juce::String(run) + " is drawn the wrong way round for an effect in slot "
                           + juce::String(occupiedSlot));

            chain.remove(chain.getBlockAtPosition(2));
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
            //
            // The gap after slot 0 is wider than the rest by the strip's left padding, and that is
            // the intended shape rather than a tolerance: the locked slot escapes leftwards to the
            // border box while slot 1 stays where the content band puts it, so the space between
            // them grows by exactly what the locked slot moved. Asserting one uniform gutter here
            // would be asserting that the escape had not happened.
            const int gutter = ConfigFactory::getInstance()
                                   .getEffectsStripConfig(ConfigKeys::EffectsStripComponent).getGutterWidth();

            for (int index = 0; index + 1 < EffectsStripComponent::slotCount; ++index)
                expectEquals(strip.getSlotBounds(index + 1).getX() - strip.getSlotBounds(index).getRight(),
                             index == EffectsStripComponent::lockedSlotIndex
                                 ? gutter + strip.lockedSlotOverhang().left
                                       - EffectsStripComponent::sharedOutlineColumn
                                 : gutter,
                             "the gap after slot " + juce::String(index) + " survived the resize wrong");
        }

        beginTest("the locked slot's footprint follows the editor step");
        {
            // The reported defect. The locked slot's fixed width has exactly one job -- agreeing
            // with the tuning column above it -- and that column goes through layoutRow(), which
            // scales it. The slot did not, so the agreement held at the reference size and nowhere
            // else: a 200px slot under a 100px column at the ladder's floor.
            //
            // Asserted through getSlotBounds() rather than through the component's own bounds,
            // because what that function returns is the FOOTPRINT: below 1.0 the slot's logical
            // bounds are larger and carry a transform.
            for (const float requested : { 1.0f, 0.7f, 0.5f })
            {
                ScopedEditorScale scale(requested);

                DomainStateWatcher watcher(processor.getDomainStateRegistry());
                StubInsertLibrary library;
                EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                            processor.getParameterRegistry(),
                                            processor.getDomainStateRegistry(), watcher, library);
                strip.setBounds(0, 0, 1190, 76);

                const float step = ScopedEditorScale::current();
                const int expected = (int) std::round((float) lockedWidth * step)
                                         + EffectsStripComponent::sharedOutlineColumn;

                expectEquals(strip.getSlotBounds(EffectsStripComponent::lockedSlotIndex).getWidth(),
                             expected,
                             "the locked slot ignored the editor step of " + juce::String(step));
            }
        }

        beginTest("the insert slots absorb what the locked slot gives up");
        {
            // The consequence, and it is the correct one rather than a side effect to be corrected:
            // the five insert slots tile whatever is left, so a narrower locked slot leaves more.
            // The same thing the harmonic editor does above when the tuning panel shrinks.
            //
            // Tiling is re-asserted at every step, not just width growth -- an implementation that
            // scaled the locked slot without telling the division about it would widen the insert
            // slots and go ragged at the right edge, which is the failure a width check alone misses.
            std::array<int, EffectsStripComponent::slotCount> widthAtReference {};

            for (const float requested : { 1.0f, 0.7f, 0.5f })
            {
                ScopedEditorScale scale(requested);

                DomainStateWatcher watcher(processor.getDomainStateRegistry());
                StubInsertLibrary library;
                EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                            processor.getParameterRegistry(),
                                            processor.getDomainStateRegistry(), watcher, library);
                strip.setBounds(0, 0, 1190, 76);

                const float step = ScopedEditorScale::current();

                expectEquals(strip.getSlotBounds(EffectsStripComponent::slotCount - 1).getRight(),
                             strip.getContentBounds().getRight(),
                             "the right edge went ragged at step " + juce::String(step));

                for (int index = 1; index < EffectsStripComponent::slotCount; ++index)
                {
                    const int slotWidth = strip.getSlotBounds(index).getWidth();

                    if (step >= 1.0f)
                        widthAtReference[(size_t) index] = slotWidth;
                    else
                        expect(slotWidth > widthAtReference[(size_t) index],
                               "insert slot " + juce::String(index) + " did not widen at step "
                                   + juce::String(step));
                }
            }
        }

        beginTest("the locked slot's outlines land on the strip's border box");
        {
            // The pure static is swept against an overhang a test chose; this is the claim that a
            // real strip hands it the right one. Left and bottom only -- the top is one row further
            // out and has its own case, and the right edge belongs to the locked width.
            DomainStateWatcher watcher(processor.getDomainStateRegistry());
            StubInsertLibrary library;
            EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                        processor.getParameterRegistry(),
                                        processor.getDomainStateRegistry(), watcher, library);
            strip.setBounds(0, 0, 1190, 76);

            const auto locked = strip.getSlotBounds(EffectsStripComponent::lockedSlotIndex);
            const auto border = strip.getBorderBounds();

            expect(strip.getContentBounds() != border,
                   "the strip carries no padding, so this case cannot tell its two boxes apart");

            expectEquals(locked.getX(), border.getX(),
                         "the locked slot's left outline is not on the strip's border box");
            expectEquals(locked.getBottom(), border.getBottom(),
                         "the locked slot's bottom outline is not on the strip's border box");
        }

        beginTest("the locked slot's top row is outside the strip");
        {
            // The clipped-outline trick, stated as arithmetic because nothing else states it. The
            // slot is positioned one row above its parent's border box so JUCE's own
            // reduceClipRegion() throws that row away, which is how a PanelComponent drawing all
            // four outline edges with a single drawRect() ends up drawing three. Without this case
            // the overflow reads as an off-by-one and gets "fixed".
            DomainStateWatcher watcher(processor.getDomainStateRegistry());
            StubInsertLibrary library;
            EffectsStripComponent strip(ConfigKeys::EffectsStripComponent,
                                        processor.getParameterRegistry(),
                                        processor.getDomainStateRegistry(), watcher, library);
            strip.setBounds(0, 0, 1190, 76);

            // Asserted as "above zero's own side of the origin", NOT as `getBorderBounds().getY()
            // - clippedOutlineRow`. That form was written first and is worthless: getSlotBounds()
            // derives the slot's top from the same constant, so both sides of the comparison move
            // together and neutering the constant to 0 leaves it passing. Verified, not assumed.
            //
            // What actually has to be true is that the row falls outside the strip's OWN local
            // bounds, because that is what JUCE clips a child against -- being outside the border
            // box is not enough. So this also pins the strip to having no margin: give it one and
            // the escaped row lands back inside the parent, nothing clips it, and the locked slot
            // grows a second line under the divider with no other test to say so.
            expect(strip.getSlotBounds(EffectsStripComponent::lockedSlotIndex).getY() < 0,
                   "the locked slot's top row is inside the strip, so nothing clips it away");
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

    /**
        The overhang a real strip hands slotBoundsIn(): its own padding on three sides, plus the one
        row the locked slot is deliberately pushed outside its parent by.

        Derived from the same edge config the strip's content band is derived from rather than
        authored here, so a padding change moves this with the implementation instead of leaving a
        sweep asserting a number nothing uses any more.
    */
    static EffectsStripComponent::LockedSlotOverhang realOverhang()
    {
        const auto& padding = ConfigFactory::getInstance()
                                  .getEdgeConfig(ConfigKeys::EffectsStripComponent_Padding);

        return { padding.getLeft(),
                 padding.getTop() + EffectsStripComponent::clippedOutlineRow,
                 padding.getBottom() };
    }

    static HarmonicGlobalsComponent* lockedSlotOf(const juce::Component& parent)
    {
        for (auto* child : parent.getChildren())
            if (auto* slot = dynamic_cast<HarmonicGlobalsComponent*>(child))
                return slot;

        return nullptr;
    }

    /** The rightmost insert slot, which is the one the signal enters through. */
    static InsertSlotComponent* entryInsertSlotOf(const juce::Component& parent)
    {
        InsertSlotComponent* found = nullptr;

        for (auto* child : parent.getChildren())
            if (auto* slot = dynamic_cast<InsertSlotComponent*>(child))
                if (found == nullptr || slot->getX() > found->getX())
                    found = slot;

        return found;
    }
};

static EffectsStripLayoutTests effectsStripLayoutTests;
