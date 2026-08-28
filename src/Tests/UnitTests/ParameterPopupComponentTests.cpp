/*
  ==============================================================================

    ParameterPopupComponentTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Graphics/Components/TextEditor/TextEntryComponent.h"
#include "Graphics/Units/ParameterPopupComponent.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers what happens between the user's keystrokes and the parameter: seeding, parsing, clamping,
    refusing, and dismissal.

    The popup edits an EditableParameter, so every case here wraps a real host parameter in an
    ApvtsEditableParameter and asserts against the parameter afterwards -- which is what proves the
    write actually reaches the parameter rather than stopping in the adapter.

    Driven through the popup's own child components and its public callbacks rather than through a
    test-only seam. `onReturnKey` is a plain std::function on juce::TextEditor, so invoking it is
    exactly what a Return key would do -- **without needing keyboard focus, which a headless app
    cannot grant.** That is the whole reason this suite can exist at all, and it is also its limit:
    it proves what happens once a key arrives, never that the key arrives.

    Not covered, and not coverable here: the raise gesture. `ParameterEditable::raiseParameterPopup()`
    deliberately refuses when a component is its own top-level component, which is exactly how a
    harness renders one -- so right-click, positioning and window clamping are all manual checks.
*/
class ParameterPopupComponentTests : public juce::UnitTest
{
public:
    ParameterPopupComponentTests() : juce::UnitTest("ParameterPopupComponent", "Graphics") {}

    void runTest() override
    {
        beginTest("it opens showing the value the parameter already has");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);
            ApvtsEditableParameter editable(decay);

            ParameterPopupComponent popup(ConfigKeys::ParameterPopup, editable, nullptr);

            // The same text the parameter itself would print, rather than a second formatting of the
            // same number -- which is the whole point of the parameter owning its presentation.
            expectEquals(fieldOf(popup).getText(), decay.getText(decay.getValue(), 0));
        }

        beginTest("Enter commits a plain number");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);
            ApvtsEditableParameter editable(decay);

            ParameterPopupComponent popup(ConfigKeys::ParameterPopup, editable, nullptr);
            expect(commitText(popup, "250"), "Enter did not dismiss on a valid number");

            expectWithinAbsoluteError(denormalised(decay), 250.0f, 0.01f);
        }

        beginTest("a value retyped with its unit means the same as one without");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);
            ApvtsEditableParameter editable(decay);

            // The case this exists for: the fields print their unit now, so retyping what you just
            // read has to work.
            for (const auto& text : { "250", "250ms", "250 ms", "  250 ms  " })
            {
                ParameterPopupComponent popup(ConfigKeys::ParameterPopup, editable, nullptr);
                expect(commitText(popup, text), juce::String("did not commit: ") + text);

                expectWithinAbsoluteError(denormalised(decay), 250.0f, 0.01f);
                setDefault(decay);
            }
        }

        beginTest("an out-of-range value clamps rather than being refused");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);
            ApvtsEditableParameter editable(decay);

            ParameterPopupComponent popup(ConfigKeys::ParameterPopup, editable, nullptr);

            // Clamping is what dragging already does, so typed and dragged input behave alike.
            expect(commitText(popup, "20000"), "an out-of-range value should still commit");
            expectWithinAbsoluteError(denormalised(decay), ParameterConfigs::ampEnvTimeMaxMs, 0.01f);
        }

        beginTest("text that cannot be parsed leaves the value alone and the popup open");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);
            ApvtsEditableParameter editable(decay);

            for (const auto& text : { "abc", "", "1.2.3" })
            {
                ParameterPopupComponent popup(ConfigKeys::ParameterPopup, editable, nullptr);
                const float before = denormalised(decay);

                expect(! commitText(popup, text), juce::String("should not have dismissed: ") + text);
                expectWithinAbsoluteError(denormalised(decay), before, 0.01f);

                // The text stays exactly as typed: it is the only evidence the user has that the
                // input did not land.
                expectEquals(fieldOf(popup).getText(), juce::String(text));
            }
        }

        beginTest("a note value commits as a one-shot duration at the fallback tempo");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);
            ApvtsEditableParameter editable(decay);

            // No tempo source, so 120 BPM is what a note value resolves against. The parameter stays
            // an ordinary free-running time afterwards -- nothing here makes it tempo-synced.
            ParameterPopupComponent popup(ConfigKeys::ParameterPopup, editable, nullptr);
            expect(commitText(popup, "1/8"));

            expectWithinAbsoluteError(denormalised(decay), 250.0f, 0.01f);
        }

        beginTest("a note value is refused on a parameter that is not a duration");
        {
            AddictiveAudioProcessor processor;
            auto& sustain = parameterFor(processor, ParameterConfigs::ampEnvSustainID);
            ApvtsEditableParameter editable(sustain);

            ParameterPopupComponent popup(ConfigKeys::ParameterPopup, editable, nullptr);
            const float before = denormalised(sustain);

            // Refused rather than read as its numerator -- and a refusal must not answer with the
            // range floor, which on sustain is silence.
            expect(! commitText(popup, "1/8"));
            expectWithinAbsoluteError(denormalised(sustain), before, 0.01f);
        }

        beginTest("Escape dismisses without committing");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);
            ApvtsEditableParameter editable(decay);

            ParameterPopupComponent popup(ConfigKeys::ParameterPopup, editable, nullptr);
            const float before = denormalised(decay);

            bool dismissed = false;
            popup.onDismiss = [&dismissed] { dismissed = true; };

            fieldOf(popup).setText("9999", juce::dontSendNotification);
            fieldOf(popup).onEscapeKey();

            expect(dismissed, "Escape did not dismiss");
            expectWithinAbsoluteError(denormalised(decay), before, 0.01f);
        }

        beginTest("clicking away commits, rather than cancelling");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);
            ApvtsEditableParameter editable(decay);

            ParameterPopupComponent popup(ConfigKeys::ParameterPopup, editable, nullptr);

            bool dismissed = false;
            popup.onDismiss = [&dismissed] { dismissed = true; };

            fieldOf(popup).setText("125", juce::dontSendNotification);
            fieldOf(popup).onFocusLost();

            expect(dismissed, "focus loss did not dismiss");
            expectWithinAbsoluteError(denormalised(decay), 125.0f, 0.01f);
        }

        beginTest("a parameter with no unit takes a plain number");
        {
            AddictiveAudioProcessor processor;
            auto& curve = parameterFor(processor, ParameterConfigs::ampEnvAttackTensionID);
            ApvtsEditableParameter editable(curve);

            ParameterPopupComponent popup(ConfigKeys::ParameterPopup, editable, nullptr);
            expect(commitText(popup, "0.750"));

            expectWithinAbsoluteError(denormalised(curve), 0.75f, 0.001f);
        }

        beginTest("an integer parameter commits through the same path");
        {
            AddictiveAudioProcessor processor;
            auto& cent = parameterFor(processor, ParameterConfigs::centID);
            ApvtsEditableParameter editable(cent);

            ParameterPopupComponent popup(ConfigKeys::ParameterPopup, editable, nullptr);
            expect(commitText(popup, "-37 ct"));

            expectWithinAbsoluteError(denormalised(cent), -37.0f, 0.01f);
        }
    }

private:
    /** The parameter registered under `parameterID`, as a RangedAudioParameter. */
    juce::RangedAudioParameter& parameterFor(AddictiveAudioProcessor& processor, const juce::String& parameterID)
    {
        auto* parameter = processor.getParameterRegistry().getAudioProcessorValueTreeState().getParameter(parameterID);
        expect(parameter != nullptr, "no parameter registered under " + parameterID);

        return *parameter;
    }

    /**
        The popup's editable field, found by walking its children.

        Deliberately not a getter on the popup: a public accessor existing only for a test is a seam
        in production code, where the component tree is already public API.
    */
    TextEntryComponent& fieldOf(ParameterPopupComponent& popup)
    {
        for (int i = 0; i < popup.getNumChildComponents(); ++i)
            if (auto* field = dynamic_cast<TextEntryComponent*>(popup.getChildComponent(i)))
                return *field;

        // Never reached in a passing run; the popup always builds exactly one.
        expect(false, "the popup has no TextEntryComponent child");

        return *dynamic_cast<TextEntryComponent*>(popup.getChildComponent(0));
    }

    /** Types `text` and fires Return, returning whether the popup asked to be dismissed. */
    bool commitText(ParameterPopupComponent& popup, const juce::String& text)
    {
        bool dismissed = false;
        popup.onDismiss = [&dismissed] { dismissed = true; };

        fieldOf(popup).setText(text, juce::dontSendNotification);
        fieldOf(popup).onReturnKey();

        return dismissed;
    }

    /** A parameter's value in its own units, rather than the normalised 0..1 the popup writes. */
    static float denormalised(juce::RangedAudioParameter& parameter)
    {
        return parameter.convertFrom0to1(parameter.getValue());
    }

    /** Puts a parameter back at its default, so a sweep's next case starts where the first did. */
    static void setDefault(juce::RangedAudioParameter& parameter)
    {
        parameter.setValueNotifyingHost(parameter.getDefaultValue());
    }
};

static ParameterPopupComponentTests parameterPopupComponentTests;
