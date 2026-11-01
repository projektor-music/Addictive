/*
  ==============================================================================

    EditableParameterTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>
#include <functional>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/MixConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/Inserts/InsertParameterEditable.h"
#include "Graphics/Components/InteractiveSlider/FaderComponent.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Mix/UI/MatrixCellComponent.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers the EditableParameter contract and both of its implementers.

    Split deliberately into two halves. runValueContract() holds the assertions **every**
    implementation has to satisfy and knows nothing about what stores the value; the cases around it
    are the ones true of only one adapter -- that the APVTS one forwards each read verbatim and that
    its gestures reach the parameter, that the domain-state one writes through the registry and that
    its gestures deliberately do nothing.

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

        beginTest("a fader's thumb stays inside its box at both ends of its travel");
        {
            AddictiveAudioProcessor processor;
            ApvtsEditableParameter editable(parameterFor(processor, ParameterConfigs::ampEnvDecayID));

            FaderComponent fader(ConfigKeys::ChannelStripFader, editable);
            fader.setBounds(0, 0, 22, 156);

            const float halfThumb = (float) ConfigFactory::getInstance().getFaderConfig(ConfigKeys::ChannelStripFader)
                                                                        .getThumbHeight() * 0.5f;

            expect(fader.thumbCentreFor(0.0f) + halfThumb <= 156.0f, "the thumb leaves the bottom edge");
            expect(fader.thumbCentreFor(1.0f) - halfThumb >= 0.0f, "the thumb leaves the top edge");
            expectWithinAbsoluteError(fader.thumbCentreFor(0.5f), 78.0f, 0.001f);
        }

        beginTest("a fader drag rises upward, Ctrl slows it, and a double-click resets as one gesture");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);

            ApvtsEditableParameter editable(decay);

            FaderComponent fader(ConfigKeys::ChannelStripFader, editable);
            fader.setBounds(0, 0, 22, 156);

            const auto dragUp = [&](const juce::ModifierKeys extra)
            {
                decay.setValueNotifyingHost(0.5f);

                const auto event = faderEvent(fader, { 11.0f, 80.0f }, { 11.0f, 60.0f },
                                              extra.withFlags(juce::ModifierKeys::leftButtonModifier));
                fader.mouseDrag(event);
                fader.mouseUp(event);

                return decay.getValue() - 0.5f;
            };

            const float plain = dragUp({});
            const float fine = dragUp(juce::ModifierKeys(juce::ModifierKeys::ctrlModifier));

            expect(plain > 0.0f, "dragging up did not raise the value");
            expect(fine > 0.0f && fine < plain, "Ctrl did not slow the drag");

            GestureSpy spy;
            decay.addListener(&spy);

            fader.mouseDoubleClick(faderEvent(fader, { 11.0f, 80.0f }, { 11.0f, 80.0f }, {}));

            decay.removeListener(&spy);

            expectEquals(spy.starts, 1);
            expectEquals(spy.ends, 1);
            expectWithinAbsoluteError(decay.getValue(), decay.getDefaultValue(), 0.0001f);
        }

        beginTest("a logarithmic insert parameter round-trips, and typed Hz land at their normalised value");
        {
            AddictiveAudioProcessor processor;
            auto* parameter = processor.getParameterRegistry().getAudioProcessorValueTreeState()
                                  .getParameter(ParameterConfigs::insertParamID(0, 0));

            InsertParameterEditable editable(*parameter, { "Cutoff", 0.5f, ParameterFormats::Unit::Hertz, 20.0f, 20000.0f, true, 0 });

            for (const float normalised : { 0.0f, 0.2f, 0.5f, 0.9f, 1.0f })
                expectWithinAbsoluteError(editable.convertTo0to1(editable.displayValue(normalised)), normalised, 0.0001f);

            // 1000 is 20 x 50, which is 20 x 1000^p at p = log(50) / log(1000).
            expectWithinAbsoluteError(editable.convertTo0to1(1000.0f), std::log(50.0f) / std::log(1000.0f), 0.0001f);
            expectEquals(editable.getNormalisableRange().end, 20000.0f);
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

        beginTest("the domain-state adapter satisfies the same shared contract");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto volume = registry.resolve(DomainStateConfigs::harmonicVolumeID);
            expect(volume.isValid(), "the harmonic volume entry did not resolve");

            DomainStateEditableParameter editable(registry, watcher, volume, 6,
                                                  DomainStateConfigs::harmonicVolumeDisplayName(6),
                                                  ParameterFormats::Unit::Normalised,
                                                  DomainStateConfigs::harmonicVolumeDecimals);

            // The entry is declared 0..1, so a normalised position and a plain value are the same
            // number here -- which is what lets the external write go straight through set().
            runValueContract(editable,
                             [&registry, volume](const float normalised) { registry.set(volume, 6, normalised); },
                             [&watcher] { pollWatcher(watcher); });
        }

        beginTest("a write through the domain-state adapter reaches the registry");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto volume = registry.resolve(DomainStateConfigs::harmonicVolumeID);

            DomainStateEditableParameter editable(registry, watcher, volume, 3,
                                                  DomainStateConfigs::harmonicVolumeDisplayName(3),
                                                  ParameterFormats::Unit::Normalised,
                                                  DomainStateConfigs::harmonicVolumeDecimals);

            editable.setValueNotifyingHost(0.4f);

            // Asserted against the registry rather than against the adapter, so a write that stopped
            // inside the adapter could not pass by reading itself back.
            expectWithinAbsoluteError(registry.get(volume, 3), 0.4f, 1.0e-6f);

            // And only that element: an adapter addresses one, however many the entry holds.
            expectWithinAbsoluteError(registry.get(volume, 4),
                                      DomainStateConfigs::harmonicVolumeDefault(4), 1.0e-9f);
        }

        beginTest("both adapters report the default their own storage declares");
        {
            AddictiveAudioProcessor processor;
            auto& decay = parameterFor(processor, ParameterConfigs::ampEnvDecayID);

            ApvtsEditableParameter hostEditable(decay);
            hostEditable.setValueNotifyingHost(hostEditable.convertTo0to1(250.0f));

            // Asked after a write, so an implementation reading the CURRENT value back would fail
            // here rather than pass by coincidence.
            expectWithinAbsoluteError(hostEditable.getDefaultValue(), decay.getDefaultValue(), 1.0e-6f);

            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto volume = registry.resolve(DomainStateConfigs::harmonicVolumeID);

            DomainStateEditableParameter stateEditable(registry, watcher, volume, 5,
                                                       DomainStateConfigs::harmonicVolumeDisplayName(5),
                                                       ParameterFormats::Unit::Normalised,
                                                       DomainStateConfigs::harmonicVolumeDecimals);

            stateEditable.setValueNotifyingHost(0.1f);

            // The entry is declared 0..1, so its plain default and its normalised one are the same
            // number -- which is what lets this be compared against the declaration directly.
            expectWithinAbsoluteError(stateEditable.getDefaultValue(),
                                      DomainStateConfigs::harmonicVolumeDefault(5), 1.0e-6f);
        }

        beginTest("the domain-state adapter's gesture calls deliberately do nothing");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto volume = registry.resolve(DomainStateConfigs::harmonicVolumeID);

            DomainStateEditableParameter editable(registry, watcher, volume, 0,
                                                  DomainStateConfigs::harmonicVolumeDisplayName(0),
                                                  ParameterFormats::Unit::Normalised,
                                                  DomainStateConfigs::harmonicVolumeDecimals);

            const auto versionBefore = registry.getVersion(volume);

            editable.beginChangeGesture();
            editable.endChangeGesture();

            // The version is the observable: there is no host here to record a gesture, so the only
            // way these could fail to be no-ops is by touching the entry.
            expect(registry.getVersion(volume) == versionBefore, "a gesture call moved the entry");
        }

        beginTest("harmonic names count partials from one where their elements count from zero");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto volume = registry.resolve(DomainStateConfigs::harmonicVolumeID);

            // Relocated from ParameterRegistryTests on 2026-08-28, when these stopped being
            // parameters. The rule outlived the parameters, so the assertion followed it.
            expectEquals(nameOf(registry, watcher, volume, 0), juce::String("Harmonic 1 Volume"));
            expectEquals(nameOf(registry, watcher, volume, 6), juce::String("Harmonic 7 Volume"));

            const int last = Constants::harmonicAmount - 1;
            expectEquals(nameOf(registry, watcher, volume, last),
                         "Harmonic " + juce::String(last + 1) + " Volume");

            // 0.54 / 7, because the element named "Harmonic 7" is the one at index 6. That the
            // arithmetic uses the displayed number rather than the element's is the check worth
            // having, and these are the two strings the parameter suite used to assert.
            expectEquals(textOf(registry, watcher, volume, 6), juce::String("0.077"));
            expectEquals(textOf(registry, watcher, volume, 0), juce::String("0.540"));
        }

        beginTest("the phase array names and prints by the same rules as the volume array");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto phase = registry.resolve(DomainStateConfigs::harmonicPhaseID);
            expect(phase.isValid(), "the harmonic phase entry did not resolve");

            // The other half of the relocated case. Named by the same one-based rule, and it has to
            // be asserted separately rather than assumed from volume: the two names are built by two
            // functions, which is exactly the pair that could drift.
            DomainStateEditableParameter first(registry, watcher, phase, 0,
                                               DomainStateConfigs::harmonicPhaseDisplayName(0),
                                               ParameterFormats::Unit::Normalised,
                                               DomainStateConfigs::harmonicPhaseDecimals);

            DomainStateEditableParameter second(registry, watcher, phase, 1,
                                                DomainStateConfigs::harmonicPhaseDisplayName(1),
                                                ParameterFormats::Unit::Normalised,
                                                DomainStateConfigs::harmonicPhaseDecimals);

            expectEquals(first.getName(256), juce::String("Harmonic 1 Phase"));
            expectEquals(second.getName(256), juce::String("Harmonic 2 Phase"));

            // The alternating default, which is the low-crest-factor construction rather than an
            // arbitrary pair of numbers -- so a change to it is a change to how the plugin sounds
            // on open, and should have to update this line deliberately.
            expectEquals(first.getTextForValue(first.getValue(), 0), juce::String("0.500"));
            expectEquals(second.getTextForValue(second.getValue(), 0), juce::String("0.000"));
        }

        beginTest("the two harmonic entries are independent, not two lanes of one");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto volume = registry.resolve(DomainStateConfigs::harmonicVolumeID);
            const auto phase = registry.resolve(DomainStateConfigs::harmonicPhaseID);

            const auto phaseVersionBefore = registry.getVersion(phase);

            DomainStateEditableParameter volumeEditable(registry, watcher, volume, 9,
                                                        DomainStateConfigs::harmonicVolumeDisplayName(9),
                                                        ParameterFormats::Unit::Normalised,
                                                        DomainStateConfigs::harmonicVolumeDecimals);

            volumeEditable.setValueNotifyingHost(0.8f);

            // The reason they are two entries rather than one strided one: a version counter belongs
            // to an entry, so this is what keeps a volume edit from telling the phase bank to
            // repaint all 512 of its bars.
            expect(registry.getVersion(phase) == phaseVersionBefore,
                   "a volume write moved the phase entry's version");
            expectWithinAbsoluteError(registry.get(phase, 9),
                                      DomainStateConfigs::harmonicPhaseDefault(9), 1.0e-9f);
        }

        beginTest("a whole-number adapter over a Float entry steps by one and snaps its writes");
        {
            DomainStateRegistry registry;
            DomainStateWatcher watcher { registry };

            const auto unison = registry.resolve(MixConfigs::unisonID);
            const auto top = (float) Constants::maxUnisonCount;

            DomainStateEditableParameter editable(registry, watcher, unison, 0, "Count", ParameterFormats::Unit::Normalised,
                                                  0, MixConfigs::unisonCountLane);
            editable.setDisplayRange({ 1.0f, top });
            editable.setWholeNumbers(true);

            expectEquals(editable.getNormalisableRange().interval, 1.0f);

            editable.setValueNotifyingHost((2.7f - 1.0f) / (top - 1.0f));

            expect(juce::exactlyEqual(registry.get(unison, 0, MixConfigs::unisonCountLane), 3.0f));
        }

        beginTest("an output cell resets to level 0 on every channel");
        {
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();
            DomainStateWatcher watcher { domainState };
            const auto& config = ConfigFactory::getInstance().getMixMatrixConfig(ConfigKeys::MixMatrix);

            for (int channel = 0; channel < Constants::outputBusCount; ++channel)
            {
                MatrixCellComponent cell(config, MatrixCellComponent::Kind::Output, 0, channel, processor.getParameterRegistry(),
                                         domainState, watcher, nullptr);

                expect(juce::exactlyEqual(cell.getResetDefault(), 0.5f), "channel " + juce::String(channel));
            }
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

    /**
        Drives enough watcher ticks that a watch at the divisor in use has had a gated one.

        Four, because that is the divisor DomainStateEditableParameter registers at -- among any four
        consecutive ticks exactly one passes the gate. Driven by hand rather than waited on: a unit
        test host runs no message loop, so the real timer never fires.
    */
    static void pollWatcher(DomainStateWatcher& watcher)
    {
        for (int i = 0; i < 4; ++i)
            watcher.timerCallback();
    }

    /** One element's adapter, built and thrown away -- these cases ask it a single question. */
    static DomainStateEditableParameter adapterFor(DomainStateRegistry& registry, DomainStateWatcher& watcher,
                                                   DomainStateRegistry::Handle handle, int element)
    {
        return { registry, watcher, handle, element,
                 DomainStateConfigs::harmonicVolumeDisplayName(element),
                 ParameterFormats::Unit::Normalised,
                 DomainStateConfigs::harmonicVolumeDecimals };
    }

    /** What element `element` is called on screen. */
    static juce::String nameOf(DomainStateRegistry& registry, DomainStateWatcher& watcher,
                               DomainStateRegistry::Handle handle, int element)
    {
        return adapterFor(registry, watcher, handle, element).getName(256);
    }

    /** What element `element` currently prints as. */
    static juce::String textOf(DomainStateRegistry& registry, DomainStateWatcher& watcher,
                               DomainStateRegistry::Handle handle, int element)
    {
        auto editable = adapterFor(registry, watcher, handle, element);

        return editable.getTextForValue(editable.getValue(), 0);
    }

    /** An event on `fader` at `position`, for a press that began at `downPosition`. */
    static juce::MouseEvent faderEvent(juce::Component& fader, const juce::Point<float> downPosition,
                                       const juce::Point<float> position, const juce::ModifierKeys mods)
    {
        const auto now = juce::Time::getCurrentTime();

        return { juce::Desktop::getInstance().getMainMouseSource(), position, mods, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                 &fader, &fader, now, downPosition, now, 1, false };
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
