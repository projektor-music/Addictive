/*
  ==============================================================================

    EditableParameterTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include <functional>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers the EditableParameter contract, and ApvtsEditableParameter as its first implementer.

    Split deliberately into two halves. runValueContract() holds the assertions **every**
    implementation has to satisfy and knows nothing about what stores the value; the cases around it
    are the ones that are only true of an adapter over a real host parameter -- that each read
    forwards to the parameter verbatim, and that gestures reach it.

    The shared half takes two callbacks rather than a parameter: one to move the value without going
    through the editable, and one to let a polled implementation catch up. That is what lets a second
    adapter be run through exactly these assertions instead of a paraphrase of them.
*/
class EditableParameterTests : public juce::UnitTest
{
public:
    EditableParameterTests() : juce::UnitTest("EditableParameter", "Core") {}

    void runTest() override
    {
        beginTest("the APVTS adapter satisfies the shared contract");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);

            ApvtsEditableParameter editable(decay);

            // The external write goes through the parameter itself, which is what "somewhere other
            // than this editable" means for a host parameter -- host automation and preset loads
            // both land there. Nothing to settle afterwards: a JUCE parameter tells its listeners
            // as it is written.
            runValueContract(editable,
                             [&decay](const float normalised) { decay.setValueNotifyingHost(normalised); },
                             [] {});
        }

        beginTest("every read forwards to the parameter verbatim");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);

            ApvtsEditableParameter editable(decay);

            expectEquals(editable.getName(256), decay.getName(256));
            expectEquals(editable.getLabel(), decay.getLabel());
            expectEquals(editable.getValue(), decay.getValue());
            expectEquals(editable.getTextForValue(0.5f, 0), decay.getText(0.5f, 0));
            expectEquals(editable.convertTo0to1(250.0f), decay.convertTo0to1(250.0f));

            const auto range = editable.getNormalisableRange();
            expectEquals(range.start, decay.getNormalisableRange().start);
            expectEquals(range.end, decay.getNormalisableRange().end);
        }

        beginTest("the gesture calls reach the parameter");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);

            GestureSpy spy;
            decay.addListener(&spy);

            ApvtsEditableParameter editable(decay);
            editable.beginChangeGesture();
            editable.endChangeGesture();

            decay.removeListener(&spy);

            // One open and one close, in that order: a DAW recording automation reads a stray
            // unmatched gesture as a stuck write.
            expectEquals(spy.starts, 1);
            expectEquals(spy.ends, 1);
        }

        beginTest("a value written through the editable lands in the parameter's own units");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);

            ApvtsEditableParameter editable(decay);
            editable.setValueNotifyingHost(editable.convertTo0to1(250.0f));

            // The round trip the popup actually performs -- plain units in, plain units back out.
            expectWithinAbsoluteError(decay.convertFrom0to1(decay.getValue()), 250.0f, 0.01f);
        }
    }

private:
    // Aliased rather than spelled out at the signature: a std::function type carries parentheses of
    // its own, and a parameter list containing them cannot be read back by the comment checker.
    using ExternalWrite = std::function<void(float)>;
    using Settle = std::function<void()>;

    /** Counts the changes it is told about, so a case can assert on how many arrived. */
    struct CountingListener  : public EditableParameter::Listener
    {
        void editableValueChanged() override { ++changes; }

        int changes = 0;
    };

    /** Counts host change gestures, to prove the editable's gesture calls are not swallowed. */
    struct GestureSpy  : public juce::AudioProcessorParameter::Listener
    {
        void parameterValueChanged(int, float) override {}

        void parameterGestureChanged(int, const bool gestureIsStarting) override
        {
            if (gestureIsStarting)
                ++starts;
            else
                ++ends;
        }

        int starts = 0;
        int ends = 0;
    };

    /**
        The assertions every EditableParameter has to satisfy, whatever stores its value.

        Leaves the value at its midpoint, so a caller can run further cases afterwards without first
        putting the editable back.

        @param editable        The implementation under test.
        @param writeExternally Moves the value to a normalised 0..1 position **without** going
                               through `editable` -- host automation, a preset load, a direct write
                               to the underlying store.
        @param settle          Runs whatever an implementation needs in order to notice an external
                               write. An implementation that is told passes an empty lambda; a
                               polled one passes its poll here.
    */
    void runValueContract(EditableParameter& editable,
                          const ExternalWrite& writeExternally,
                          const Settle& settle)
    {
        expect(editable.getName(256).isNotEmpty(), "an editable with no name cannot be identified in a popup");

        const auto range = editable.getNormalisableRange();
        expect(range.end > range.start, "the range is empty");

        // The two endpoints are what the popup prints as its range line, so a mapping that did not
        // put them at 0 and 1 would print a line disagreeing with the field above it.
        expectWithinAbsoluteError(editable.convertTo0to1(range.start), 0.0f, 0.0001f);
        expectWithinAbsoluteError(editable.convertTo0to1(range.end), 1.0f, 0.0001f);

        expect(editable.getTextForValue(0.5f, 0).isNotEmpty(), "a value with no text cannot be seeded into a field");

        CountingListener listener;
        editable.addChangeListener(&listener);

        // A write through the editable does not come back: the caller already knows what it wrote,
        // and on the popup the text it would reseed is the text the user is still typing.
        editable.beginChangeGesture();
        editable.setValueNotifyingHost(0.25f);
        editable.endChangeGesture();
        settle();

        expectWithinAbsoluteError(editable.getValue(), 0.25f, 0.01f);
        expectEquals(listener.changes, 0, "a write through the editable echoed back to its own listener");

        writeExternally(0.75f);
        settle();

        expectWithinAbsoluteError(editable.getValue(), 0.75f, 0.01f);
        expect(listener.changes > 0, "a change made elsewhere did not reach the listener");

        const int heardWhileSubscribed = listener.changes;

        editable.removeChangeListener(&listener);

        writeExternally(0.5f);
        settle();

        expectEquals(listener.changes, heardWhileSubscribed, "a removed listener was still called");
    }

    /** The parameter registered under `parameterID`, as a RangedAudioParameter. */
    juce::RangedAudioParameter& parameterFor(AddictiveAudioProcessor& processor, const juce::String& parameterID)
    {
        auto* parameter = processor.getParameterRegistry().getAudioProcessorValueTreeState().getParameter(parameterID);
        expect(parameter != nullptr, "no parameter registered under " + parameterID);

        return *parameter;
    }
};

static EditableParameterTests editableParameterTests;
