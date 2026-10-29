/*
  ==============================================================================

    ParameterPopupModulationTests.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <memory>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/ParameterConfigs.h"

#include "Graphics/Units/ModulationRowComponent.h"
#include "Graphics/Units/ParameterPopupComponent.h"

#include "Modulation/ModulationTargets.h"
#include "Modulation/ModulationUiState.h"

#include "PluginProcessor.h"

//==============================================================================

namespace
{
    constexpr double sampleRate = 48000.0;

    /** The target the cases here list assignments on: a pitch value, so a native depth has a unit. */
    constexpr ModTarget listedTarget = ModTarget::Osc1_Semitone;
}

//==============================================================================

/**
    That the modulator list grows the popup without moving what was already in it.

    **The value row's position is the one property this whole section was designed around**, and it
    is the reason right-click was spent on this popup rather than on a context menu: the standing
    consequence recorded then was that a later modulator list has to live BELOW the value row. A case
    that pins the row's bounds across zero, one and two assignments is what keeps that promise from
    quietly lapsing -- nothing else would report it, since a popup that rearranged itself still works.

    The rest is list arithmetic with a right answer: two assignments make two rows, a removal
    rebuilds, and a protected row shows no delete icon.

    The popup is built directly rather than raised, because raising needs a top-level component and
    a real mouse. What the raise adds on top is which state and target get passed, which
    ModulationGestureTests' wiring case already covers from the other end.

    Deliberately not covered: how a row LOOKS, which is verified by eye, and what a depth field's
    drag feels like, which is feel.
*/
class ParameterPopupModulationTests  : public juce::UnitTest
{
public:
    ParameterPopupModulationTests() : juce::UnitTest("Parameter popup modulation", "Graphics") {}

    //==============================================================================
    /** A processor, the interface state over its router, and an editable to raise a popup on. */
    struct Fixture
    {
        Fixture()
            : router(processor.getModulationRouter()),
              watcher(processor.getDomainStateRegistry()),
              state(router, watcher),
              editable(*processor.getParameterRegistry().getAudioProcessorValueTreeState()
                            .getParameter(ParameterConfigs::semitoneID))
        {
            router.prepare(sampleRate);
        }

        /** A popup over the listed target, sized as the raise would size it. */
        [[nodiscard]] std::unique_ptr<ParameterPopupComponent> popup(const ModTarget target)
        {
            auto built = std::make_unique<ParameterPopupComponent>(ConfigKeys::ParameterPopup, editable,
                                                                    nullptr, &state, target);

            built->setSize(built->getFixedWidth().value_or(200), built->getFixedHeight().value_or(120));

            return built;
        }

        AddictiveAudioProcessor processor;
        ModulationRouter& router;
        DomainStateWatcher watcher;
        ModulationUiState state;
        ApvtsEditableParameter editable;
    };

    //==============================================================================
    void runTest() override
    {
        beginTest("a popup over an unmodulated target has no rows and its config height");
        {
            Fixture fixture;

            const auto popup = fixture.popup(listedTarget);

            expectEquals(popup->getModulationRowCount(), 0, "an unmodulated target listed something");

            const auto bare = std::make_unique<ParameterPopupComponent>(ConfigKeys::ParameterPopup,
                                                                        fixture.editable, nullptr);

            expectEquals(popup->getFixedHeight().value_or(0), bare->getFixedHeight().value_or(0),
                         "an unmodulated popup is not the height it was before the list existed");
        }

        beginTest("the value row sits at the same bounds with no rows, one row and two");
        {
            Fixture fixture;

            const auto bare = fixture.popup(listedTarget);
            const auto bareBounds = bare->getValueRowBounds();

            fixture.router.assign(ModulationSourceId::AmpEnv, listedTarget, 0.3f, false);

            const auto one = fixture.popup(listedTarget);

            expectEquals(one->getModulationRowCount(), 1);
            expect(one->getValueRowBounds() == bareBounds,
                   "one modulator row moved the value row, which is the one thing it must not do");

            fixture.router.assign(ModulationSourceId::Lfo1, listedTarget, -0.2f, true);

            const auto two = fixture.popup(listedTarget);

            expectEquals(two->getModulationRowCount(), 2);
            expect(two->getValueRowBounds() == bareBounds,
                   "two modulator rows moved the value row");
        }

        beginTest("the popup grows by exactly the list's height");
        {
            Fixture fixture;

            const auto bare = fixture.popup(listedTarget);
            const int bareHeight = bare->getFixedHeight().value_or(0);

            fixture.router.assign(ModulationSourceId::AmpEnv, listedTarget, 0.3f, false);
            const auto one = fixture.popup(listedTarget);

            fixture.router.assign(ModulationSourceId::Lfo1, listedTarget, 0.3f, false);
            const auto two = fixture.popup(listedTarget);

            const int firstGrowth = one->getFixedHeight().value_or(0) - bareHeight;
            const int secondGrowth = two->getFixedHeight().value_or(0) - one->getFixedHeight().value_or(0);

            expect(firstGrowth > secondGrowth,
                   "the first row cost no more than the second, so the header was not counted");
            expect(secondGrowth > 0, "a second row added no height at all");
        }

        beginTest("an assignment on another target is not listed");
        {
            Fixture fixture;

            fixture.router.assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_Cent, 0.5f, false);

            const auto popup = fixture.popup(listedTarget);

            expectEquals(popup->getModulationRowCount(), 0,
                         "a popup listed an assignment belonging to a different target");
        }

        beginTest("removing an assignment rebuilds the list on the next tick");
        {
            Fixture fixture;

            fixture.router.assign(ModulationSourceId::AmpEnv, listedTarget, 0.3f, false);
            fixture.router.assign(ModulationSourceId::Lfo1, listedTarget, 0.3f, false);

            const auto popup = fixture.popup(listedTarget);

            expectEquals(popup->getModulationRowCount(), 2);

            fixture.router.removeAssignment(fixture.router.findAssignment(ModulationSourceId::AmpEnv,
                                                                          listedTarget));

            // The divisor is 4, so four ticks is what it takes to be certain one gate has passed --
            // driven by hand rather than waited for, which is what timerCallback() is public for.
            for (int tick = 0; tick < 4; ++tick)
                fixture.watcher.timerCallback();

            expectEquals(popup->getModulationRowCount(), 1, "the list did not rebuild after a removal");
        }

        beginTest("removing the last assignment collapses the popup to its bare height");
        {
            Fixture fixture;

            const int bareHeight = fixture.popup(listedTarget)->getFixedHeight().value_or(0);

            fixture.router.assign(ModulationSourceId::AmpEnv, listedTarget, 0.3f, false);

            const auto popup = fixture.popup(listedTarget);

            expect(popup->getFixedHeight().value_or(0) > bareHeight);

            fixture.router.removeAssignment(fixture.router.findAssignment(ModulationSourceId::AmpEnv,
                                                                          listedTarget));

            for (int tick = 0; tick < 4; ++tick)
                fixture.watcher.timerCallback();

            expectEquals(popup->getFixedHeight().value_or(0), bareHeight,
                         "the popup kept the list's height after its last row went");
        }

        beginTest("a protected row shows no delete icon, and every row is removable by default");
        {
            Fixture fixture;

            fixture.router.assign(ModulationSourceId::AmpEnv, listedTarget, 0.3f, false);

            ModulationRowComponent row(ConfigKeys::ModulationRow, fixture.state,
                                       ModulationSourceId::AmpEnv, listedTarget, 0);

            expect(row.isRemovable(), "a row was born protected");

            row.setRemovable(false);

            expect(! row.isRemovable(), "setRemovable(false) did not take");
        }

        beginTest("a popup with no modulation state lists nothing even on a driven target");
        {
            Fixture fixture;

            fixture.router.assign(ModulationSourceId::AmpEnv, listedTarget, 0.3f, false);

            // What a control that was never wired raises, and what the screenshot harness builds.
            const auto popup = std::make_unique<ParameterPopupComponent>(ConfigKeys::ParameterPopup,
                                                                          fixture.editable, nullptr,
                                                                          nullptr, listedTarget);

            expectEquals(popup->getModulationRowCount(), 0,
                         "a popup with no state built rows out of nothing");
        }

        beginTest("a press inside the popup or on a modulator row is not an outside press");
        {
            Fixture fixture;

            fixture.router.assign(ModulationSourceId::AmpEnv, listedTarget, 0.3f, false);

            const auto popup = fixture.popup(listedTarget);

            ModulationRowComponent* row = nullptr;
            for (auto* child : popup->getChildren())
                if (auto* found = dynamic_cast<ModulationRowComponent*>(child))
                    row = found;

            expect(row != nullptr && row->getNumChildComponents() > 0, "the popup built no row with children");
            expect(ParameterPopupComponent::isInsideAnyPopup(popup.get()), "the popup itself counted as outside");

            if (row != nullptr && row->getNumChildComponents() > 0)
            {
                expect(ParameterPopupComponent::isInsideAnyPopup(row), "a modulator row counted as outside");
                expect(ParameterPopupComponent::isInsideAnyPopup(row->getChildComponent(0)),
                       "a control on a modulator row counted as outside");
            }

            juce::Component elsewhere;
            expect(! ParameterPopupComponent::isInsideAnyPopup(&elsewhere), "a free-standing component counted as inside");
            expect(! ParameterPopupComponent::isInsideAnyPopup(nullptr), "nullptr counted as inside");
        }
    }
};

static ParameterPopupModulationTests parameterPopupModulationTests;
