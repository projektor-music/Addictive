/*
  ==============================================================================

    OvertoneRowDividerTests.cpp
    Created: 7 Sep 2026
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
#include "Graphics/Configs/ConfigFactory.h"
#include "PluginProcessor.h"
#include "ScopedEditorScale.h"

//==============================================================================

/**
    Covers the rule between the generator's top row and its chain strip.

    **The line existed everywhere except where it was needed.** Until 2026-09-07 the divider was
    whatever bottom outlines the top row's four panels happened to draw, and only two of them draw
    one: TuningPanel_OutlineMain resolves to ColorManager::Transparent, and HarmonicEditor derives
    BaseComponent rather than PanelComponent and draws no rectangle at all. So the line ran across
    the right two-thirds of the generator and stopped exactly above the locked slot -- which is the
    slot whose own top outline is deliberately clipped away, on the stated premise that this line
    would stand in for it. It had no top edge at all for a day.

    That premise is why the "sits directly above the chain strip" case matters more than it looks: it
    is not a cosmetic alignment claim, it is the locked slot's missing outline. If this rule stops
    being drawn on that row, the slot loses its top edge and nothing else in the suite reports it.

    **Geometry without rendering, the same split the strip's own division makes.** What cannot be
    asserted here is whether the line reads as continuous with the two panel outlines it joins --
    that is an eye judgement and lives in the screenshot baselines.
*/
class OvertoneRowDividerTests : public juce::UnitTest
{
public:
    OvertoneRowDividerTests() : juce::UnitTest("OvertoneComponent row divider", "Graphics") {}

    void runTest() override
    {
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        AddictiveAudioProcessor processor;

        beginTest("the divider is empty before layout");
        {
            // The generator is constructed long before the editor gives it bounds, and a rule
            // derived from a zero-height strip would be a rectangle at a negative row rather than
            // nothing at all.
            Fixture fixture(processor);

            expect(fixture.generator->getRowDividerBounds().isEmpty(),
                   "the divider had bounds before the generator was laid out");
        }

        beginTest("the divider spans the generator's whole content width");
        {
            // One rule with one owner, drawn across the full width including where a panel already
            // draws its own bottom edge. Overdrawing there is idempotent -- same colour, same row --
            // and the alternative, drawing only the missing segments, would put the line's
            // continuity at the mercy of four panels' colour keys.
            for (const int width : { 700, 900, 1200, 1600 })
            {
                Fixture fixture(processor);
                fixture.generator->setBounds(0, 0, width, dividerHeight);

                const auto divider = fixture.generator->getRowDividerBounds();
                const auto content = fixture.generator->getContentBounds();

                expect(! divider.isEmpty(), "no divider at width " + juce::String(width));

                expectEquals(divider.getX(), content.getX(),
                             "the divider's left edge is not the content's, at width " + juce::String(width));
                expectEquals(divider.getRight(), content.getRight(),
                             "the divider's right edge is not the content's, at width " + juce::String(width));
            }
        }

        beginTest("the divider sits directly above the chain strip");
        {
            // The locked slot's visible top edge, stated as arithmetic. That slot is placed one row
            // above its parent so JUCE clips its own top outline away; this rule is what stands in
            // for it, so "directly above the strip" is a correctness claim about a different
            // component's appearance rather than a tidy alignment.
            for (const int height : { 260, 380, 520, 700 })
            {
                Fixture fixture(processor);
                fixture.generator->setBounds(0, 0, dividerWidth, height);

                const auto divider = fixture.generator->getRowDividerBounds();
                auto* strip = fixture.strip();

                expect(strip != nullptr, "the generator built no chain strip");

                if (strip == nullptr)
                    return;

                expectEquals(divider.getBottom(), strip->getY(),
                             "the divider is not on the row directly above the strip, at height "
                                 + juce::String(height));
            }
        }

        beginTest("the divider covers the tuning column");
        {
            // The actual defect, and the one case that would have caught it. The line was present
            // across the right two-thirds of the generator the whole time; what was missing was this
            // span, because the tuning panel's outline colour is transparent and it draws nothing.
            Fixture fixture(processor);
            fixture.generator->setBounds(0, 0, dividerWidth, dividerHeight);

            const auto divider = fixture.generator->getRowDividerBounds();
            auto* tuning = fixture.tuningPanel();

            expect(tuning != nullptr, "the generator built no tuning column");

            if (tuning == nullptr)
                return;

            const auto column = tuning->getBoundsInParent();

            expect(divider.getX() <= column.getX(),
                   "the divider starts right of the tuning column's left edge: " + divider.toString()
                       + " against " + column.toString());
            expect(divider.getRight() >= column.getRight(),
                   "the divider stops left of the tuning column's right edge: " + divider.toString()
                       + " against " + column.toString());
        }

        beginTest("the divider is one row at every scale");
        {
            // The one number in the whole downscale fix that deliberately does NOT scale.
            // PanelComponent::getOutlineWidth() returns its authored config value with no step
            // applied, so panel outlines are one pixel at every scale -- a rule continuing them has
            // to be one pixel too, or it would visibly thicken relative to the boxes it joins as the
            // window shrinks. Asserted rather than assumed, because it reads like an oversight.
            for (const float requested : { 1.0f, 0.7f, 0.5f })
            {
                ScopedEditorScale scale(requested);

                Fixture fixture(processor);
                fixture.generator->setBounds(0, 0, dividerWidth, dividerHeight);

                expectEquals(fixture.generator->getRowDividerBounds().getHeight(), 1,
                             "the divider thickened at step " + juce::String(ScopedEditorScale::current()));
            }
        }
    }

private:
    // The reference window's generator width, and a height with room for both rows. Neither is a
    // magic size: every case that cares sweeps its own axis, and these stand in for the other one.
    static constexpr int dividerWidth = 1200;
    static constexpr int dividerHeight = 520;

    /**
        A generator built the way the editor builds one, with the references it holds kept alive.

        The same shape OvertoneExitArrowTests uses, and deliberately a copy rather than a shared
        header: the two suites cover different components' geometry, and a shared fixture would make
        either one's needs a constraint on the other.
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

        DomainStateWatcher watcher;
        std::unique_ptr<OvertoneComponent> generator;
    };
};

static OvertoneRowDividerTests overtoneRowDividerTests;
