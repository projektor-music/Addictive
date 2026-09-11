/*
  ==============================================================================

    ButtonTextToggleTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

/**
    Covers the latched state added to ButtonTextComponent, and -- since 2026-09-05 -- the opt-in that
    latching should have had from the start.

    The original suite asserted that a button nobody toggles behaves exactly as it did before, and it
    passed while that was false. It established the mechanism (an unset Select falls back to base) and
    then took for granted that no real config declared one, without ever reading a real config; all
    four do, so the navigation tabs and the header buttons latched visibly. The registration case
    below exists because of that: it reads the factory rather than a simulated config, which is the
    only shape of assertion that could have caught it.

    Two kinds of assertion, deliberately both. The state ones go through a probe subclass that
    republishes the protected currentState(), because what the latch actually changes is which colour
    ROLE resolves -- asserting that directly says what the feature is. The pixel ones render the
    component and compare, because a state answer nobody paints would pass every state assertion and
    still ship a button that never looks latched. The hover dim added 2026-09-03 needs both for the
    same reason from the other side: it is deliberately NOT a state, so only pixels can see it.

    Mouse events are synthesised rather than driven by a real pointer: the four handlers are public
    on juce::Component, so a constructed MouseEvent reaches exactly the code a real click does. That
    is the only way to test the press-beats-latch ordering at all in a headless run.
*/
class ButtonTextToggleTests : public juce::UnitTest
{
public:
    ButtonTextToggleTests() : juce::UnitTest("ButtonTextComponent toggle", "Graphics") {}

    void runTest() override
    {
        // The same bootstrap order PluginEditor's constructor uses. A component built outside an
        // editor has to do this itself before anything reads a colour or a font.
        FontManager::getInstance();
        ColorManager::getInstance();
        ColorManager::getInstance().loadFromString(
            juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

        beginTest("a new button is not latched, and rests in no interaction state");
        {
            ProbeButton button;

            expect(! button.getToggleState());
            expect(! button.currentState().has_value(), "a resting, unlatched button has no state");
        }

        beginTest("latching resolves Select at rest, and unlatching gives the rest state back");
        {
            ProbeButton button;

            button.setToggleState(true, juce::dontSendNotification);
            expect(button.getToggleState());
            expect(button.currentState() == StateColorConfig::State::Select);

            button.setToggleState(false, juce::dontSendNotification);
            expect(! button.getToggleState());
            expect(! button.currentState().has_value(), "unlatching left a state behind");
        }

        beginTest("onToggle fires on a real change and reports the new value");
        {
            ProbeButton button;

            std::vector<bool> reported;
            button.onToggle = [&reported](bool on) { reported.push_back(on); };

            button.setToggleState(true, juce::sendNotification);
            button.setToggleState(false, juce::sendNotification);

            expectEquals((int) reported.size(), 2);

            if (reported.size() == 2)
            {
                expect(reported[0], "the first callback did not report the new state");
                expect(! reported[1]);
            }
        }

        beginTest("setting the state it already holds does nothing at all");
        {
            // The property an external refresh leans on: something polling a value the button
            // mirrors can push it in unconditionally, every tick, without generating a change event
            // or a repaint. Without this a poller would feed the button's own writes straight back.
            ProbeButton button;

            int calls = 0;
            button.onToggle = [&calls](bool) { ++calls; };

            button.setToggleState(false, juce::sendNotification);
            expectEquals(calls, 0, "setting false on an already-false button reported a change");

            button.setToggleState(true, juce::sendNotification);
            button.setToggleState(true, juce::sendNotification);
            expectEquals(calls, 1, "setting true twice reported two changes");
        }

        beginTest("dontSendNotification sets the state without reporting it");
        {
            ProbeButton button;

            int calls = 0;
            button.onToggle = [&calls](bool) { ++calls; };

            button.setToggleState(true, juce::dontSendNotification);

            expect(button.getToggleState(), "the state was not set");
            expectEquals(calls, 0, "dontSendNotification still called back");
        }

        beginTest("a click flips the latch and reports it, and the owner's onClick still runs");
        {
            ProbeButton button;
            button.setBounds(0, 0, 80, 24);

            std::vector<bool> reported;
            bool sawClick = false;

            button.onToggle = [&reported](bool on) { reported.push_back(on); };

            // The ordering the clicked() hook exists for: an owner's handler must see the state the
            // click produced, not the one it is leaving.
            bool stateSeenByOwner = false;
            button.onClick = [&button, &sawClick, &stateSeenByOwner]
            {
                sawClick = true;
                stateSeenByOwner = button.getToggleState();
            };

            click(button);

            expect(sawClick, "onClick was not invoked");
            expect(button.getToggleState(), "the click did not latch the button");
            expect(stateSeenByOwner, "onClick ran before the latch was updated");
            expectEquals((int) reported.size(), 1);

            click(button);
            expect(! button.getToggleState(), "a second click did not unlatch");
            expectEquals((int) reported.size(), 2);
        }

        beginTest("a toggled-on button still resolves Select while hovered");
        {
            // The finding, stated as a state assertion. Hovering used to replace Select with Hover,
            // so the button stopped showing it was on for exactly as long as the pointer was on it.
            // This component no longer reports Hover at all -- the dim in paint() carries it
            // instead, on top of the state rather than in place of it.
            ProbeButton button;
            button.setBounds(0, 0, 80, 24);

            button.setToggleState(true, juce::dontSendNotification);
            expect(button.currentState() == StateColorConfig::State::Select, "latched at rest");

            button.mouseEnter(eventFor(button));
            expect(button.currentState() == StateColorConfig::State::Select,
                   "hovering a latched button hid that it was latched");

            button.mouseDown(eventFor(button));
            expect(button.currentState() == StateColorConfig::State::Select, "a press still resolves Select");

            button.mouseUp(eventFor(button));
            button.mouseExit(eventFor(button));

            // The click above also unlatched it, so rest is now genuinely rest.
            expect(! button.getToggleState());
            expect(! button.currentState().has_value());
        }

        beginTest("a toggled-off button resolves rest while hovered");
        {
            // The other half: hover is not a state on this component in either direction. The
            // button still looks different under the pointer -- that is the dim, tested in pixels
            // below -- but the skin's Hover entry is dead here, which is what the contract says.
            ProbeButton button;
            button.setBounds(0, 0, 80, 24);

            button.mouseEnter(eventFor(button));
            expect(! button.currentState().has_value(),
                   "an unlatched hovered button reported a state");

            button.mouseDown(eventFor(button));
            expect(button.currentState() == StateColorConfig::State::Select,
                   "a press must still resolve Select");

            button.mouseExit(eventFor(button));
        }

        beginTest("the hover dim reaches the pixels, and the latch stays readable underneath it");
        {
            // The half no state assertion can reach. hoverAdjusted() wired to nothing would pass
            // every case above and ship a button with no hover feedback at all.
            //
            // The last assertion is the developer's finding in pixels: a hovered latched button and
            // a hovered unlatched one have to remain different pictures. They were identical before
            // this change, because both resolved Hover.
            ProbeButton off;
            ProbeButton on;
            on.setToggleState(true, juce::dontSendNotification);

            const auto offResting = render(off);
            const auto onResting = render(on);

            off.mouseEnter(eventFor(off));
            on.mouseEnter(eventFor(on));

            const auto offHovered = render(off);
            const auto onHovered = render(on);

            expect(! imagesMatch(offResting, offHovered), "hovering an unlatched button changed nothing");
            expect(! imagesMatch(onResting, onHovered), "hovering a latched button changed nothing");
            expect(! imagesMatch(offHovered, onHovered),
                   "a hovered latched button looks identical to a hovered unlatched one");

            off.mouseExit(eventFor(off));
            on.mouseExit(eventFor(on));
        }

        beginTest("the latch reaches the pixels, and leaves none behind when cleared");
        {
            // OutputToggleButton is used because all three of its roles define a Select colour
            // distinct from base. A config without one would render identically latched or not --
            // which is the guarantee the last case covers, not this one.
            ProbeButton latched;
            ProbeButton plain;

            const auto rest = render(plain);

            expect(imagesMatch(rest, render(latched)), "two untouched buttons rendered differently");

            latched.setToggleState(true, juce::dontSendNotification);
            expect(! imagesMatch(rest, render(latched)), "latching changed nothing on screen");

            latched.setToggleState(false, juce::dontSendNotification);
            expect(imagesMatch(rest, render(latched)), "unlatching left a visible residue");
        }

        beginTest("clicking a momentary button does not latch it, and onClick still runs");
        {
            // The regression. Every click used to latch, and because TabButton declares a Select
            // colour on all three roles, the four navigation tabs latched VISIBLY -- a tab stayed
            // highlighted after a second click that had not changed tabs.
            MomentaryProbe button;

            int toggles = 0;
            int clicks = 0;
            button.onToggle = [&toggles](bool) { ++toggles; };
            button.onClick = [&clicks] { ++clicks; };

            const auto rest = render(button);

            click(button);
            expect(! button.getToggleState(), "a click latched a momentary button");
            expectEquals(clicks, 1, "the owner's onClick did not run");
            expectEquals(toggles, 0, "a momentary button reported a toggle");
            expect(! button.currentState().has_value(), "a clicked momentary button kept a state");
            expect(imagesMatch(rest, render(button)), "a click left a visible latch on a momentary button");

            click(button);
            expect(! button.getToggleState(), "a second click latched a momentary button");
            expectEquals(clicks, 2);
            expect(imagesMatch(rest, render(button)));
        }

        beginTest("setToggleState still works on a momentary button");
        {
            // The gate is on the CLICK only. An owner calling deliberately is not the thing that
            // went wrong, and narrowing the fix past the actual defect would remove a capability
            // nothing asked to lose.
            MomentaryProbe button;

            button.setToggleState(true, juce::dontSendNotification);
            expect(button.getToggleState(), "setToggleState was gated along with the click");
            expect(button.currentState() == StateColorConfig::State::Select);
        }

        beginTest("every registered button config declares the latching it actually wants");
        {
            // The case that would have caught the bug, and the one the original suite was missing:
            // it tested the mechanism against a SIMULATED config rather than against the real
            // registrations. Reads the factory, so a new button kind defaulting wrongly fails here.
            auto& factory = ConfigFactory::getInstance();

            const auto latches = [&factory](ConfigKeys::ButtonTextType key)
            {
                return factory.getButtonTextConfig(key).isLatching();
            };

            expect(! latches(ConfigKeys::TabButton), "the navigation tabs are momentary, not toggles");
            expect(! latches(ConfigKeys::CloseButton), "a close button is momentary");
            expect(! latches(ConfigKeys::MinimizeButton), "a minimize button is momentary");

            expect(latches(ConfigKeys::OutputToggleButton), "mute/invert must latch");
            expect(latches(ConfigKeys::MusicalScaleToggleButton), "the scale switches must latch");
        }

        beginTest("a role whose Select falls back to base renders identically either way");
        {
            // The StateColorConfig fallback itself: an unset state resolves to base, so a config
            // that never declared Select paints the same latched as unlatched.
            //
            // This case used to be titled as the reason no existing button needed to opt out. That
            // reasoning was wrong -- all four button configs DO declare Select, which is exactly why
            // the tabs and header buttons latched. The mechanism below is real; what it does not
            // establish is anything about the real registrations, which the case above now covers.
            auto& colors = ColorManager::getInstance();

            const auto originalSelected = colors.get(ColorManager::Selected);
            const auto originalWhite = colors.get(ColorManager::White);

            // Forced equal to what TabButton's Background and Text roles use at rest, which
            // reproduces a config that simply never declared a Select colour.
            colors.set(ColorManager::Selected, colors.get(ColorManager::Background_2));
            colors.set(ColorManager::White, colors.get(ColorManager::Text_alt));

            // MomentaryProbe, not ProbeButton: this needs a config whose three roles ALL collapse to
            // base once the two colours above are forced equal. TabButton's outline already selects
            // its own base colour; OutputToggleButton's selects Color_1, which would stay distinct
            // and make this case fail for a reason that has nothing to do with what it tests.
            // setToggleState is deliberately not gated by latching, so a momentary probe can still
            // be put into the latched state here.
            MomentaryProbe button;
            const auto rest = render(button);

            button.setToggleState(true, juce::dontSendNotification);
            expect(imagesMatch(rest, render(button)),
                   "a Select that resolves to base still changed the button's appearance");

            colors.set(ColorManager::Selected, originalSelected);
            colors.set(ColorManager::White, originalWhite);
        }
    }

private:
    static constexpr int width = 80;
    static constexpr int height = 24;

    /**
        A ButtonTextComponent with its protected state accessor republished.

        The alternative was asserting the latch only through pixels, which says whether SOMETHING
        changed but not which colour role resolved -- and the role is what the feature is.
    */
    struct ProbeButton : ButtonTextComponent
    {
        // OutputToggleButton because it is a config that actually DECLARES itself latching. This was
        // TabButton until 2026-09-05, which is part of why the every-click-latches bug survived its
        // own test suite: the suite exercised the latch through the one config that must not have it.
        ProbeButton() : ButtonTextComponent(ConfigKeys::OutputToggleButton, "TOGGLE")
        {
            setBounds(0, 0, width, height);
        }

        using ButtonTextComponent::currentState;
    };

    /** The same probe over a MOMENTARY config, for the cases about what a plain button must not do. */
    struct MomentaryProbe : ButtonTextComponent
    {
        MomentaryProbe() : ButtonTextComponent(ConfigKeys::TabButton, "Generate")
        {
            setBounds(0, 0, width, height);
        }

        using ButtonTextComponent::currentState;
    };

    /** A synthetic event over `component`'s centre. Every field but the target is a neutral default. */
    static juce::MouseEvent eventFor(juce::Component& component)
    {
        const auto centre = component.getLocalBounds().getCentre().toFloat();

        return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),
                                centre, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                &component, &component, juce::Time::getCurrentTime(),
                                centre, juce::Time::getCurrentTime(), 1, false);
    }

    /** A full press and release, which is what the base turns into clicked() and then onClick. */
    static void click(juce::Component& component)
    {
        component.mouseDown(eventFor(component));
        component.mouseUp(eventFor(component));
    }

    static juce::Image render(juce::Component& component)
    {
        return component.createComponentSnapshot(component.getLocalBounds())
                        .convertedToFormat(juce::Image::ARGB);
    }

    /** Exact equality, pixel for pixel. Two renders of one component are deterministic. */
    static bool imagesMatch(const juce::Image& a, const juce::Image& b)
    {
        if (a.getWidth() != b.getWidth() || a.getHeight() != b.getHeight())
            return false;

        for (int y = 0; y < a.getHeight(); ++y)
            for (int x = 0; x < a.getWidth(); ++x)
                if (a.getPixelAt(x, y) != b.getPixelAt(x, y))
                    return false;

        return true;
    }
};

static ButtonTextToggleTests buttonTextToggleTests;
