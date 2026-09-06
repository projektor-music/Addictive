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
#include "Generate/Overtone/Units/EffectsStripComponent.h"
#include "Generate/Overtone/Units/HarmonicGlobalsComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers the generator's exit arrow: the static stroke that carries the signal out of the chain's
    locked slot and up into the tuning column.

    **Why it is OvertoneComponent's and not the strip's.** The strip drew this up-turn itself until
    2026-09-06, in a left gutter reserved for it. The arrow is STATIC -- it never dims, nothing in
    the chain alters it -- so it had no business among the strip's activeFlow/inactiveFlow pair,
    whose two colours exist entirely to express occupancy. And it spans two siblings, so only their
    parent can place it.

    **The geometry is a function, not a side effect of painting.** getExitArrowBounds() exists so
    every claim here can be made without rendering anything, the same reason the strip's own
    division is a pure static. What cannot be asserted this way is how the arrow LOOKS -- whether
    the stroke weight reads as part of the same system as the chain's flow is an eye judgement, and
    the screenshot baselines are where that lives.

    **The case that matters most is the minimum height.** The arrow spans two empty bands: the
    tuning panel's slack, and the locked slot's reserved top band. At the minimum window height the
    tuning panel has NO slack at all -- its two units are fixed and top-anchored -- so an arrow that
    lived only in that slack would vanish exactly when the window is smallest. The reserved band is
    the only space that exists at every size, which is why the slot's reservation and this arrow are
    one design rather than two.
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
            Fixture fixture(processor);
            fixture.generator->setBounds(0, 0, compositionWidth, compositionHeight);

            const auto arrow = fixture.generator->getExitArrowBounds();
            const auto locked = fixture.lockedSlotBounds();

            expect(! arrow.isEmpty(), "the generator drew no arrow at the composition size");

            // Within a pixel, because both centres are integer divisions of widths that need not
            // share a parity.
            expect(std::abs(arrow.getCentreX() - locked.getCentreX()) <= 1,
                   "the arrow's centre is " + juce::String(arrow.getCentreX())
                       + " against the locked slot's " + juce::String(locked.getCentreX()));
        }

        beginTest("the arrow reaches the locked slot's reserved band at every height");
        {
            // Swept down to the minimum, where the tuning panel's slack is zero. This is the case
            // that fails if the arrow is drawn only in that slack.
            for (const int height : { 520, 420, 340, compositionHeight, minimumHeight })
            {
                Fixture fixture(processor);
                fixture.generator->setBounds(0, 0, compositionWidth, height);

                const auto arrow = fixture.generator->getExitArrowBounds();
                const auto locked = fixture.lockedSlotBounds();

                if (arrow.isEmpty())
                {
                    expect(false, "the generator drew no arrow at height " + juce::String(height));
                    continue;
                }

                expect(arrow.getBottom() > locked.getY(),
                       "the arrow stops above the locked slot at height " + juce::String(height));

                // Inside the reserved band, which is measured from the slot's own top. Anything
                // lower would be over a control; anything higher would not reach the slot at all.
                expect(arrow.getBottom() <= locked.getY() + bandHeight() + paddingSlack,
                       "the arrow reaches past the reserved band at height " + juce::String(height)
                           + ": bottom " + juce::String(arrow.getBottom()) + " against a band ending near "
                           + juce::String(locked.getY() + bandHeight()));

                expect(arrow.getHeight() > 0, "the arrow has no height at " + juce::String(height));
            }
        }

        beginTest("the arrow never overlaps a control");
        {
            // Depends entirely on the locked slot reserving its top band, and is what pins the two
            // together: the band exists so this can be true, and nothing else asserts that it is.
            for (const int height : { 520, 420, 340, compositionHeight, minimumHeight })
            {
                Fixture fixture(processor);
                fixture.generator->setBounds(0, 0, compositionWidth, height);

                const auto arrow = fixture.generator->getExitArrowBounds();

                if (arrow.isEmpty())
                    continue;

                auto* locked = fixture.lockedSlot();

                if (locked == nullptr)
                {
                    expect(false, "the strip built no locked slot");
                    return;
                }

                for (const auto* child : locked->getChildren())
                {
                    const auto childBounds = fixture.generator->getLocalArea(locked, child->getBounds());

                    if (arrow.intersects(childBounds))
                    {
                        expect(false, "the arrow covers a control at height " + juce::String(height)
                                          + ": arrow " + arrow.toString() + " against child "
                                          + childBounds.toString());
                        return;
                    }
                }
            }

            expect(true);
        }
    }

private:
    // What the editor hands the generator at the reference window size, restated the same way the
    // screenshot runner restates it -- there is no editor here to ask.
    static constexpr int compositionWidth = 1200;
    static constexpr int compositionHeight = 221;

    // The height at which the top row is exactly 120px and the tuning panel therefore has NO slack
    // at all. The whole reason the locked slot reserves a band, and the one height where an arrow
    // drawn only in that slack disappears.
    static constexpr int minimumHeight = 200;

    // The locked slot's padding sits above its reserved band, so the band's lower edge is that much
    // further down than the band height alone suggests. Read as slack rather than resolved, because
    // the padding is BaseComponent's own arithmetic and is not exposed.
    static constexpr int paddingSlack = 8;

    static int bandHeight()
    {
        return ConfigFactory::getInstance()
            .getHarmonicGlobalsConfig(ConfigKeys::HarmonicGlobalsComponent)
            .getFlowBandHeight();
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

        /** The locked slot's rectangle in the GENERATOR's coordinates, which is where the arrow is. */
        [[nodiscard]] juce::Rectangle<int> lockedSlotBounds() const
        {
            auto* slot = lockedSlot();

            if (slot == nullptr)
                return {};

            return generator->getLocalArea(slot->getParentComponent(), slot->getBounds());
        }

        DomainStateWatcher watcher;
        std::unique_ptr<OvertoneComponent> generator;
    };
};

static OvertoneExitArrowTests overtoneExitArrowTests;
