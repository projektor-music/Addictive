/*
  ==============================================================================

    PluginProcessor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Generate/Overtone/OvertoneEngine.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Parameters/ParameterScope.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Effects/Engine/EffectsEngine.h"
#include "Effects/Patch/EffectsPatch.h"
#include "Modulation/Ahdsr/EnvelopeSource.h"
#include "Modulation/Lfo/LfoOscillator.h"
#include "Modulation/ModWheel/ModWheelSource.h"
#include "Modulation/ModulationRouter.h"
#include "Generate/GeneratorRoster.h"
#include "Modulation/ModulatorRoster.h"
#include "Core/Timing/TempoSource.h"
#include "Core/Util/Constants.h"
#include "Core/Logging/LogHistory.h"
#include "Core/Presets/GlobalPresetTarget.h"
#include "Core/Presets/PresetSession.h"
#include "Keyboard/KeyboardInput.h"

//==============================================================================
/**
    The plugin itself: owns the parameter registry, the domain-state registry, the modulation router,
    the audio engine, and the plugin's state.

    Ownership runs one way and is fixed at construction. The registry is built first and the engine
    holds a reference to it, so the declaration order of those two members is load-bearing --
    reversing it would hand the engine a registry that does not exist yet. The tempo source sits
    above both for the same reason: the registry hands a reference to it to every envelope-time
    parameter, so it is the longest-lived of the three. The router sits between the registries and the
    engine, since it resolves against both and the engine resolves against it.

    Everything the editor and the engine share, they share through the registry rather than through
    each other. The editor is created on demand and may not exist; nothing here assumes it does.

    Threading: prepareToPlay() and processBlock() belong to the host's audio thread, and the state
    functions to whatever thread the host calls them on -- which is not guaranteed to be either.
*/
class AddictiveAudioProcessor : public juce::AudioProcessor,
                                private VoicePool::Listener
{
public:
    /**
        Builds the bus layout, then the parameter registry, then the engine on top of it.

        Allocates heavily -- the registry constructs over a thousand parameters here. Does not size
        the engine's voice pool; prepareToPlay() does that, so the processor cannot render until the
        host has called it.
    */
    AddictiveAudioProcessor();

    //==============================================================================
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    //==============================================================================
    /**
        Returns both halves of the plugin's state to their declared defaults -- the init preset.

        Message thread only. Domain state first, parameters second, for the same reason
        setStateInformation() uses that order: a parameter write is sent onward immediately, so
        anything listening would otherwise see new parameters against old domain state.

        Not a JUCE override and not part of any host protocol. Nothing about session persistence
        changes: the standalone build's own state restore is JUCE's StandalonePluginHolder writing
        to a settings file, and is deliberately left in place.
    */
    void resetToDefaultState();

    /**
        Restores one component's parameters and domain-state entries to their defaults.

        Same ordering as resetToDefaultState() and setStateInformation(), and for the same reason:
        domain state first, parameters second. What only this class knows is that the plugin has two
        halves and which order they go back in.

        Message thread only, like resetToDefaultState().

        @param scope which component to reset.
    */
    void resetScopeToDefaultState(ParameterScope scope);

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    /**
        The registry every parameter read goes through.

        Owned by this processor and valid only for as long as it is. Callers cache references and raw
        atomic pointers out of it, so nothing holding one may outlive the processor.
    */
    ParameterRegistry& getParameterRegistry();

    /**
        The registry holding every value the host cannot automate but a preset must still carry.

        Owned by this processor and valid only for as long as it is, exactly like the parameter
        registry above. Callers resolve handles out of it and keep them, so nothing holding one may
        outlive the processor.
    */
    DomainStateRegistry& getDomainStateRegistry();

    /** The effects patch, whose every edit goes through it; valid only for as long as this processor is. */
    [[nodiscard]] EffectsPatch& getEffectsPatch() noexcept;

    /** Which preset each browser shows; valid only for as long as this processor is. */
    [[nodiscard]] PresetSession& getPresetSession() noexcept;

    /** The whole-plugin preset target, which host save and load go through; valid only for as long as this processor is. */
    [[nodiscard]] GlobalPresetTarget& getGlobalPresetTarget() noexcept;

    /** The engine rendering the effects patch; valid only for as long as this processor is. */
    [[nodiscard]] EffectsEngine& getEffectsEngine() noexcept;

    /**
        The one modulation router, for the engine that advances it and the UI that assigns through it.

        Exposed rather than kept private because an assignment is made from the interface and read by
        the engine, and neither owns it -- the same arrangement both registries already have.
    */
    ModulationRouter& getModulationRouter();

    /**
        The generator's output, published for display.

        A narrow accessor rather than one exposing the engine, which is decision 5's typed path made
        concrete: a tap sits at a fixed, architecturally significant point, so a consumer reaches it
        by name rather than through a registry it could typo an id into. Const, because a caller that
        could push would break the tap's single-producer invariant.

        Valid for as long as this processor is. Holds silence until prepareToPlay() has run.
    */
    [[nodiscard]] const AudioTap& getGeneratorOutputTap() const noexcept;

    /**
        The drawable LFO, for the card that draws its playhead.

        Exposed const for the reason the generator's tap is: the interface reads a phase off it and
        must not be able to drive it, since the render is its only writer. Valid for as long as this
        processor is.
    */
    [[nodiscard]] const LfoOscillator& getLfoOscillator(int instance = 0) const noexcept;

    /** Which modulators the patch holds, for the rack and the surfaces following it. Valid for as long as this processor is. */
    [[nodiscard]] ModulatorRoster& getModulatorRoster() noexcept;

    /** Which generators the patch holds. Valid for as long as this processor is. */
    [[nodiscard]] GeneratorRoster& getGeneratorRoster() noexcept;

    /** The on-screen and computer-keyboard note input, for the keyboard strip. Valid for as long as this processor is. */
    [[nodiscard]] KeyboardInput& getKeyboardInput() noexcept;


    /**
        The tempo and transport cache, for a harness that has no host to report one.

        Non-const, unlike the registry's own accessor, because the only caller writes to it:
        TempoSource::setFixedTransport() latches, so a render driven by the offline runner cannot
        have its transport overwritten by a stray playhead afterwards. Nothing in the plugin's own
        paths calls it -- the playhead is the source of truth wherever there is one.
    */
    [[nodiscard]] TempoSource& getTempoSource() noexcept;

    /** This instance's log. Valid for as long as the processor is. */
    [[nodiscard]] LogHistory& getLogHistory() noexcept;

    /**
        The console's command history, kept here so it survives the console and the editor being rebuilt.

        Message thread only.
    */
    [[nodiscard]] juce::StringArray& getConsoleCommandHistory() noexcept;

private:
    /** Starts the generator on pool voice `voice`. */
    void voiceStarted(int voice, float velocity, int continueFromVoice) override;

    /** Retunes the generator after the pool moved `voice`. */
    void voiceMoved(int voice) override;

    /** Overwrites `buffer` with the generator's output and consumes `midiMessages`. */
    void renderGenerators(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages);

    /** Renders every active voice over `numSamples` samples into `output`, overwriting it. */
    void renderSegment(double* output, int numSamples);

    // FIRST among the members, so it is constructed before and destroyed after everything that might log.
    LogHistory logHistory;

    juce::StringArray consoleCommandHistory;

    // Cached from processBlock() and read from the message thread, where a typed note value is
    // resolved against it. Declared above the registry deliberately: the registry's envelope-time
    // parameters hold a reference to it, so it must be constructed first and destroyed last, and
    // nothing but this declaration order enforces that.
    TempoSource tempoSource;
    ParameterRegistry registry;

    // Declared above the engine deliberately, and this was NOT always true: it sat last, with a
    // comment saying its position carried no meaning, for as long as nothing held a reference to
    // it. The engine now resolves two domain-state handles in its own constructor, so the registry
    // has to be fully built before the engine is, and nothing but this declaration order enforces
    // that -- the same rule TempoSource is above the parameter registry for.
    DomainStateRegistry domainState;

    // Directly below both registries, because it resolves its handles against them in its own constructor.
    EffectsPatch effectsPatch;

    // Between the registries and the engine, and that is the whole of its ordering rule: it resolves
    // every target against both registries in its own constructor, and the engine resolves its
    // modulated reads against IT in turn.
    ModulationRouter modulationRouter;

    // Directly below the router, which it writes through.
    ModulatorRoster modulatorRoster;

    // Directly below the router, which it writes through.
    GeneratorRoster generatorRoster;

    // Built in the constructor body, like envelopeSources below.
    std::array<std::unique_ptr<LfoOscillator>, Constants::modulatorInstanceCap> lfoOscillators;

    // Registered with the router beside the LFO, and resolved against both registries the same way.
    ModWheelSource modWheelSource;

    // Built in the constructor body, since an array of non-copyable sources cannot be initialised from a loop in the member list.
    std::array<std::unique_ptr<EnvelopeSource>, Constants::modulatorInstanceCap> envelopeSources;

    // Below everything it resolves against, and above the engine that renders its voices.
    VoicePool voicePool;

    OvertoneEngine overtoneEngine;

    // Below the generator, because it reads the generator's last-triggered note.
    EffectsEngine effectsEngine;

    PresetSession presetSession;

    // Below both registries and the session, which it holds by reference.
    GlobalPresetTarget globalPresetTarget;

    // Samples left before the next modulation chunk, carried ACROSS blocks rather than reset per block,
    // which anchors the grid to the render rather than to the host's buffer: resetting it would make a
    // 64-sample buffer advance modulation twice as often as a 128-sample one.
    int samplesUntilNextChunk = 0;

    int samplesSinceLastPeriodicRetune = 0;

    // Scratch for one segment, sized to the longest one possible, so the audio thread never allocates.
    std::array<double, Constants::modulationChunkSamples> segmentOutput {};
    std::array<double, Constants::modulationChunkSamples> voiceOutput {};
    std::array<float, Constants::modulationChunkSamples> envelopeGains {};

    // One sub-block's slice of the host's MIDI, sized in prepareToPlay() so the audio thread never allocates.
    juce::MidiBuffer subBlockMidi;

    // Queued from the keyboard strip on the message thread and merged into each block before the engine reads it.
    KeyboardInput keyboardInput;

    // The keyboard strip's wheels, which a host's pitch wheel and CC1 write. Looked up once in the constructor.
    juce::RangedAudioParameter* pitchBendParameter = nullptr;
    juce::RangedAudioParameter* modWheelParameter = nullptr;

    /** Rebuilds the effects graph now when called on the message thread; elsewhere the engine's timer does it. */
    void reconcileEffectsIfOnMessageThread();

    /** Writes the block's last host pitch-wheel and CC1 values into the two wheel params, so a hardware wheel moves the on-screen one. */
    void applyHostWheels(const juce::MidiBuffer& midi);

    // Samples rendered since prepareToPlay(), which is what anchors the modulation chunk grid to the
    // RENDER rather than to the host's buffer. Audio thread only.
    juce::int64 samplesRendered = 0;

    // Whether the previous block had a non-finite sample, so a run of them logs once. Audio thread only.
    bool outputWasNonFinite = false;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AddictiveAudioProcessor)
};