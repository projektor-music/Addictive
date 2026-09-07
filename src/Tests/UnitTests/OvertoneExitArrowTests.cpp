/*
  ==============================================================================

    OvertoneExitArrowTests.cpp
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Generate/Overtone/OvertoneComponent.h"
#include "Generate/Overtone/TuningPanelComponent.h"
#include "Generate/Overtone/Units/EffectsStripComponent.h"
#include "Generate/Overtone/Units/HarmonicGlobalsComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Generate/Overtone/Units/HarmonicEditor.h"
#include "PluginProcessor.h"
#include "ScopedEditorScale.h"

//==============================================================================

/**
    Covers the generator's exit arrow: the static stroke that carries the signal out of the chain's
    locked slot and up into the tuning column.

    **Why it is OvertoneComponent's and not the strip's.** The strip drew this up-turn itself until
    2026-09-06, in a left gutter reserved for it. The arrow is STATIC -- it never dims, nothing in
    the chain alters it -- so it had no business among the strip's activeFlow/inactiveFlow pair,
    whose two colours exist entirely to express occupancy. And it spans two siblings, so only their
    parent can place it.

    **Every one of the arrow's numbers is in SCALED pixels, as of 2026-09-07.** This component
    flexes on both axes, so layoutRow() gives it no transform -- which means the four authored
    numbers it draws by hand were the only thing in its painting that did not shrink with the editor.
    The centring fixed itself once the locked slot's own footprint started scaling; the head, the
    spread, the gaps and the stroke did not, and are multiplied here instead.

    **The geometry is a function, not a side effect of painting.** getExitArrowBounds() exists so
    every claim here can be made without rendering anything, the same reason the strip's own
    division is a pure static. What cannot be asserted this way is how the arrow LOOKS -- whether
    the stroke weight reads as part of the same system as the chain's flow is an eye judgement, and
    the screenshot baselines are where that lives.

    **The case that matters most is the minimum height, and what it asserts reversed on 2026-09-07.**
    The arrow used to span two bands -- the tuning panel's slack and a band the locked slot reserved
    -- so that it survived the minimum height, where that slack is zero. Seen on screen it read as a
    line entering a box rather than a signal leaving one. It now lives in the tuning column's slack
    alone and is simply NOT DRAWN when there is too little of it, which the developer chose
    explicitly: the arrow is the first element to go as the window shortens.

    So the minimum-height case asserts an EMPTY arrow, and it is paired with a non-empty one at a
    taller size. Both halves are needed: an implementation that never draws an arrow at all passes
    the first on its own.
*/
class OvertoneExitArrowTests : public juce::UnitTest
{
public:
    OvertoneExitArrowTests() : juce::UnitTest("OvertoneComponent exit arrow", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        AddictiveAudioProcessor processor;

        beginTest("the arrow is empty before layout");
        {
            // The stated contract, and not a formality: OvertoneComponent is constructed long before
            // the editor gives it bounds, and a rectangle derived from a zero-sized strip would be
            // nonsense rather than empty if the arithmetic did not say so.
            Fixture fixture(processor);

            expect(fixture.generator->getExitArrowBounds().isEmpty(),
                   "the arrow had bounds before the generator was laid out");
        }

        beginTest("the arrow is horizontally centred on the locked slot");
        {
            // At arrowHeight rather than at the composition height, and that is not a convenience:
            // there is NO arrow at the composition height, because the tuning column has no slack
            // there. The generator has to be around 280 tall before one is drawn at all.
            Fixture fixture(processor);
            fixture.generator->setBounds(0, 0, compositionWidth, arrowHeight);

            const auto arrow = fixture.generator->getExitArrowBounds();
            const auto locked = fixture.lockedSlotBounds();

            expect(! arrow.isEmpty(), "the generator drew no arrow at height "
                                          + juce::String(arrowHeight));

            // Within a pixel, because both centres are integer divisions of widths that need not
            // share a parity.
            expect(std::abs(arrow.getCentreX() - locked.getCentreX()) <= 1,
                   "the arrow's centre is " + juce::String(arrow.getCentreX())
                       + " against the locked slot's " + juce::String(locked.getCentreX()));
        }

        beginTest("the arrow never enters the chain strip");
        {
            // The exact reversal of the case this replaces, which asserted the arrow reached INTO
            // the locked slot's reserved band. Swept down to the minimum, and an empty arrow is a
            // pass here rather than a skip -- not being drawn is one of the ways of not entering.
            //
            // This also subsumes the deleted "the arrow never overlaps a control": every control it
            // could have covered is inside the strip, so an arrow that never reaches the strip
            // cannot reach one. Keeping a case that passes for a reason other than the one it names
            // is worse than not having it.
            for (const int height : { 520, 420, 340, compositionHeight, minimumHeight })
            {
                Fixture fixture(processor);
                fixture.generator->setBounds(0, 0, compositionWidth, height);

                const auto arrow = fixture.generator->getExitArrowBounds();
                auto* strip = fixture.strip();

                if (strip == nullptr)
                {
                    expect(false, "the generator built no chain strip");
                    return;
                }

                if (arrow.isEmpty())
                    continue;

                expect(arrow.getBottom() <= strip->getY(),
                       "the arrow crosses into the chain strip at height " + juce::String(height)
                           + ": bottom " + juce::String(arrow.getBottom()) + " against a strip starting at "
                           + juce::String(strip->getY()));
            }

            expect(true);
        }

        beginTest("the arrow clears the divider by the configured gap");
        {
            // The divider row is the one directly above the strip, carrying the top row's panels'
            // bottom outlines. Asserted as an equality rather than as "at least a gap", because the
            // developer's complaint was that the arrow read as clipping into what is below it --
            // clearing it by an arbitrary amount is a different design from clearing it by this one.
            Fixture fixture(processor);
            fixture.generator->setBounds(0, 0, compositionWidth, arrowHeight);

            const auto arrow = fixture.generator->getExitArrowBounds();
            auto* strip = fixture.strip();

            expect(! arrow.isEmpty() && strip != nullptr,
                   "there is no arrow to measure at height " + juce::String(arrowHeight));

            if (arrow.isEmpty() || strip == nullptr)
                return;

            expectEquals(arrow.getBottom(), strip->getY() - 1 - arrowGap(),
                         "the arrow does not clear the divider by exactly one gap");
        }

        beginTest("the arrow clears the tuning unit by the same gap");
        {
            // The same gap at both ends, which is the reason getArrowGap() is one number rather than
            // two: an asymmetric pair reads as the arrow belonging to whichever end it sits nearer.
            //
            // The column's content bottom is converted through getLocalArea() rather than added to
            // the panel's getY(). Those two numbers live in DIFFERENT spaces once the panel carries
            // a transform: getContentBottom() is in the panel's own logical coordinates and getY()
            // is its pre-transform position in the generator's, so adding them is only correct at
            // step 1.0. The case this replaces did exactly that -- it restated the implementation's
            // own expression, so it agreed with the bug at every step and reported nothing.
            for (const float requested : { 1.0f, 0.7f, 0.5f })
            {
                ScopedEditorScale scale(requested);
                const float step = ScopedEditorScale::current();

                Fixture fixture(processor);
                fixture.generator->setBounds(0, 0, compositionWidth, arrowHeight);

                const auto arrow = fixture.generator->getExitArrowBounds();
                auto* tuning = fixture.tuningPanel();

                expect(! arrow.isEmpty() && tuning != nullptr,
                       "there is no arrow to measure at step " + juce::String(step));

                if (arrow.isEmpty() || tuning == nullptr)
                    continue;

                const int columnBottom = fixture.generator->getLocalArea(
                    tuning, juce::Rectangle<int>(0, tuning->getContentBottom(), 1, 1)).getY();

                expectEquals(arrow.getY(), columnBottom + (int) std::round((float) arrowGap() * step),
                             "the arrow does not start one gap below the tuning column's on-screen "
                             "slack, at step " + juce::String(step));
            }
        }

        beginTest("a downscaled generator has an arrow where a full-scale one has none");
        {
            // The picture is what found this. At the composition height the tuning column has no
            // slack at full scale, so there is no arrow -- but at half scale that column's two fixed
            // units shrink and roughly sixty pixels of slack open up, and the arrow was still absent.
            // Its top was being computed in the panel's un-transformed coordinates, which put it
            // below the divider, so the band came out negative.
            //
            // Asserted as a PAIR, because "empty at 1.0" is satisfied by an arrow that is never
            // drawn and "non-empty at 0.5" by one drawn in the wrong place.
            {
                Fixture full(processor);
                full.generator->setBounds(0, 0, compositionWidth, compositionHeight);

                expect(full.generator->getExitArrowBounds().isEmpty(),
                       "the composition height grew slack it does not have");
            }

            ScopedEditorScale scale(0.5f);

            Fixture downscaled(processor);
            downscaled.generator->setBounds(0, 0, compositionWidth, compositionHeight);

            const auto arrow = downscaled.generator->getExitArrowBounds();
            auto* tuning = downscaled.tuningPanel();

            expect(! arrow.isEmpty(),
                   "no arrow at half scale, where the tuning column's units shrink and free real slack");

            if (arrow.isEmpty() || tuning == nullptr)
                return;

            expect(arrow.getY() > tuning->getBoundsInParent().getY(),
                   "the arrow starts above the tuning column itself, so its top is in the wrong space");
        }

        beginTest("the arrow stays over the locked slot at every step");
        {
            // The reported bug. The arrow is centred on the locked slot's footprint, so 6.2 fixes
            // its POSITION for free -- but only if it really is reading a footprint, and only if the
            // slot really is being scaled. Asserted across the ladder rather than at the reference
            // size, since that is the one size at which it was never wrong.
            for (const float requested : { 1.0f, 0.7f, 0.5f })
            {
                ScopedEditorScale scale(requested);
                const float step = ScopedEditorScale::current();

                Fixture fixture(processor);
                fixture.generator->setBounds(0, 0, compositionWidth, arrowHeight);

                const auto arrow = fixture.generator->getExitArrowBounds();
                const auto locked = fixture.lockedSlotBounds();

                expect(! arrow.isEmpty(), "the generator drew no arrow at step " + juce::String(step));

                if (arrow.isEmpty())
                    continue;

                // Within a pixel, because both centres are integer divisions of widths that need not
                // share a parity.
                expect(std::abs(arrow.getCentreX() - locked.getCentreX()) <= 1,
                       "at step " + juce::String(step) + " the arrow's centre is "
                           + juce::String(arrow.getCentreX()) + " against the locked slot's "
                           + juce::String(locked.getCentreX()));
            }
        }

        beginTest("the arrow's gaps scale with the editor");
        {
            // The arrow's own four numbers are authored pixels drawn straight into this component's
            // untransformed coordinates -- it flexes on both axes, so layoutRow() gives it no
            // transform of its own. Nothing else would shrink them, so at the floor the arrow would
            // be twice the size it should be relative to everything around it.
            for (const float requested : { 1.0f, 0.7f, 0.5f })
            {
                ScopedEditorScale scale(requested);
                const float step = ScopedEditorScale::current();

                Fixture fixture(processor);
                fixture.generator->setBounds(0, 0, compositionWidth, arrowHeight);

                const auto arrow = fixture.generator->getExitArrowBounds();
                auto* strip = fixture.strip();

                expect(! arrow.isEmpty() && strip != nullptr,
                       "there is no arrow to measure at step " + juce::String(step));

                if (arrow.isEmpty() || strip == nullptr)
                    continue;

                expectEquals(arrow.getBottom(),
                             strip->getY() - 1 - (int) std::round((float) arrowGap() * step),
                             "the gap below the arrow is not the authored one scaled, at step "
                                 + juce::String(step));
            }
        }

        beginTest("the arrow never reaches the harmonic editor");
        {
            // The consequence the developer actually saw: an arrow centred on an unscaled 200px slot
            // sitting under a 100px tuning column is drawn over the harmonic editor's left edge.
            // Stated separately from the centring case because a future change could re-break this
            // without moving the centre -- widening the head would do it.
            ScopedEditorScale scale(0.5f);

            Fixture fixture(processor);
            fixture.generator->setBounds(0, 0, compositionWidth, arrowHeight);

            const auto arrow = fixture.generator->getExitArrowBounds();
            auto* editor = fixture.harmonicEditor();

            expect(editor != nullptr, "the generator built no harmonic editor");

            if (editor == nullptr || arrow.isEmpty())
                return;

            expect(! arrow.intersects(editor->getBoundsInParent()),
                   "the arrow " + arrow.toString() + " reaches into the harmonic editor "
                       + editor->getBoundsInParent().toString());
        }

        beginTest("the arrow disappears rather than shrinking to a chevron");
        {
            // Both halves are required. The minimum height is where the tuning column has no slack
            // at all, and the developer chose an absent arrow over one crossing into the chain: "I'm
            // OK with the arrow being the first element to go if the height is such that that is
            // required." But an implementation that never draws an arrow satisfies that on its own,
            // so the taller height is asserted alongside it.
            Fixture minimum(processor);
            minimum.generator->setBounds(0, 0, compositionWidth, minimumHeight);

            expect(minimum.generator->getExitArrowBounds().isEmpty(),
                   "the arrow survives the minimum height, so it is being drawn into the chain");

            Fixture roomy(processor);
            roomy.generator->setBounds(0, 0, compositionWidth, arrowHeight);

            const auto arrow = roomy.generator->getExitArrowBounds();

            expect(! arrow.isEmpty(),
                   "no arrow is drawn even at height " + juce::String(arrowHeight));
            expect(arrow.getHeight() >= arrowLength() * 2,
                   "the arrow is shorter than a head plus an equal stem, so it reads as a chevron");
        }
    }

private:
    // What the editor hands the generator at the reference window size, restated the same way the
    // screenshot runner restates it -- there is no editor here to ask.
    //
    // The arrow is EMPTY at this height. The tuning column's two units are fixed and top-anchored
    // and stop at y = 143 once the top row is tall enough to hold them, while the divider at this
    // height sits at y = 139 -- so there is no slack at all, let alone a gap at each end. The sweep
    // below keeps this height precisely because an absent arrow is a valid outcome that still has to
    // not cross into the chain.
    static constexpr int compositionWidth = 1200;
    static constexpr int compositionHeight = 221;

    // The height at which the top row is exactly 120px and the tuning panel therefore has NO slack
    // at all. The whole reason the locked slot reserves a band, and the one height where an arrow
    // drawn only in that slack disappears.
    static constexpr int minimumHeight = 200;

    // A height with enough tuning-column slack to hold a real arrow. Stated separately from the
    // composition height because the two answer different questions: the composition height is what
    // the editor actually hands the generator, and this is a size at which there is something to
    // measure. If they ever coincide this constant is still the honest one to assert against.
    static constexpr int arrowHeight = 520;

    static int arrowGap()
    {
        return ConfigFactory::getInstance()
            .getOvertoneConfig(ConfigKeys::OvertoneComponent).getArrowGap();
    }

    static int arrowLength()
    {
        return ConfigFactory::getInstance()
            .getOvertoneConfig(ConfigKeys::OvertoneComponent).getArrowLength();
    }

    /**
        A generator built the way the editor builds one, with the references it holds kept alive.

        Every reference OvertoneComponent takes must outlive it, and three of them are owned here
        rather than by the processor -- so the fixture is a struct rather than a local, and each case
        builds its own so a resize in one cannot reach another.
    */
    struct Fixture
    {
        explicit Fixture(AddictiveAudioProcessor& processor)
            : watcher(processor.getDomainStateRegistry())
        {
            generator = std::make_unique<OvertoneComponent>(ConfigKeys::OvertoneComponent,
                                                            processor.getParameterRegistry(),
                                                            processor.getDomainStateRegistry(),
                                                            watcher,
                                                            processor.getGeneratorOutputTap());
        }

        /** The chain strip, found by type -- the generator holds exactly one. */
        [[nodiscard]] EffectsStripComponent* strip() const
        {
            for (auto* child : generator->getChildren())
                if (auto* found = dynamic_cast<EffectsStripComponent*>(child))
                    return found;

            return nullptr;
        }

        /** The tuning column, found by type -- the generator holds exactly one. */
        [[nodiscard]] TuningPanelComponent* tuningPanel() const
        {
            for (auto* child : generator->getChildren())
                if (auto* found = dynamic_cast<TuningPanelComponent*>(child))
                    return found;

            return nullptr;
        }

        /** The locked slot, found by type under the strip -- again exactly one. */
        [[nodiscard]] HarmonicGlobalsComponent* lockedSlot() const
        {
            auto* bar = strip();

            if (bar == nullptr)
                return nullptr;

            for (auto* child : bar->getChildren())
                if (auto* found = dynamic_cast<HarmonicGlobalsComponent*>(child))
                    return found;

            return nullptr;
        }

        /** The harmonic editor, found by type -- the generator holds exactly one. */
        [[nodiscard]] HarmonicEditor* harmonicEditor() const
        {
            for (auto* child : generator->getChildren())
                if (auto* found = dynamic_cast<HarmonicEditor*>(child))
                    return found;

            return nullptr;
        }

        /**
            The locked slot's rectangle in the GENERATOR's coordinates, which is where the arrow is.

            getBoundsInParent(), not getBounds(): the slot declares a fixed width, so below a step of
            1.0 its logical bounds are larger than what it occupies and a transform does the
            shrinking. getBounds() there is the size it lays its own interior out at, not the
            rectangle on screen the arrow has to be centred on.
        */
        [[nodiscard]] juce::Rectangle<int> lockedSlotBounds() const
        {
            auto* slot = lockedSlot();

            if (slot == nullptr)
                return {};

            return generator->getLocalArea(slot->getParentComponent(), slot->getBoundsInParent());
        }

        DomainStateWatcher watcher;
        std::unique_ptr<OvertoneComponent> generator;
    };
};

static OvertoneExitArrowTests overtoneExitArrowTests;
