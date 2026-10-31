/*
  ==============================================================================

    VoicePool.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <optional>
#include <vector>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Modulation/Ahdsr/AhdsrEnvelope.h"
#include "Modulation/Ahdsr/AmpEnvelopeSource.h"
#include "Modulation/ModulationRouter.h"

//==============================================================================
/**
    The fixed pool of notes every generator renders against, so a voice index names one note everywhere.

    prepare() allocates and runs off the audio thread; everything else is audio thread and allocates nothing.

    Voice lifetime, which is not the obvious one: a voice is sounding from note-on until its envelope
    reaches Idle, NOT until note-off. noteOff() only begins the release. So isActive stays true through
    the whole release tail, and stepEnvelope() is what finally clears it. A second flag, isHeld, is what
    distinguishes "still held down" from "released and ringing out" -- see Voice::midiNote for why every
    pitch lookup has to test it.

    Deliberately not handled: velocity is ignored -- a known gap, not a design decision.
*/
class VoicePool
{
public:
    /** One note's lifetime; harmonic state lives in each generator, at the same index. */
    struct Voice
    {
        /**
            The pitch this slot was last started on. Stale on a retired slot by design: the
            slot keeps this untouched, because a finished voice's pitch is what voice stealing,
            legato and same-note restrike need to know.

            So this must never be matched on its own. Which flags a lookup tests alongside it
            depends on what the lookup is for, and the two are not interchangeable:
            - **isActive && midiNote** finds every voice still producing sound, releasing ones
              included -- what a retune wants.
            - **isActive && isHeld && midiNote** finds only voices still held down -- what a
              note-off wants. Testing isActive alone here would let a second note-off land on a
              voice already releasing, cutting its tail off and leaving the genuinely held
              voice sounding forever.
        */
        int midiNote = 0;

        /** The pitch the note sounds at now, in MIDI semitones; differs from midiNote only while gliding. */
        double pitch = 0.0;

        /** How far `pitch` moves toward midiNote per sample, in semitones. */
        double glideRate = 0.0;

        /**
            This slot's position in the pool, which is the voice index the router knows it by.

            Stored rather than derived from the slot's address, because a note-on default-assigns over
            the slot and every read of it afterwards would otherwise have to know where the pool
            begins. Set once per note-on and never stale, since the slot's position cannot move.
        */
        int voiceIndex = 0;

        /**
            The slot is producing sound, INCLUDING while it releases. Cleared only by
            stepEnvelope(), when the envelope reaches Idle.
        */
        bool isActive = false;

        /**
            The note has not received its note-off yet.

            Meaningful only while isActive: a retired slot's value is stale like midiNote's.
            isActive && !isHeld is exactly "releasing", which is what voice stealing prefers to
            take and what a note-off must not match.
        */
        bool isHeld = false;

        /**
            This voice's amplitude envelope. Per-voice because the stage it is in is per-voice,
            even though the eight parameters driving it are global -- which is why the settings
            are passed to nextSample() rather than stored in here.
        */
        AhdsrEnvelope envelope;

        std::uint64_t noteOnSequence = 0;
    };

    /** Told of what the pool does to a voice, on the audio thread. */
    class Listener
    {
    public:
        virtual ~Listener() = default;

        /** `voice` starts; `continueFromVoice` is the voice it takes over, or -1. */
        virtual void voiceStarted(int voice, float velocity, int continueFromVoice) = 0;

        /** `voice` moved to a new pitch without restarting. */
        virtual void voiceMoved(int voice) = 0;

        /** `voice`'s envelope reached Idle, so it stopped sounding. */
        virtual void voiceRetired(int /*voice*/) {}
    };

    /** Resolves every handle; all three references must outlive this. */
    VoicePool(ParameterRegistry& registry, DomainStateRegistry& domainState, ModulationRouter& router);

    /** Allocates `maxNotes` voices, which is both the polyphony ceiling and the size the pool keeps. Off the audio thread. */
    void prepare(double sampleRate, int maxNotes);

    /** Silences every voice, keeping the pool size. */
    void clear();

    /** The one listener, set before prepare(). */
    void setListener(Listener* newListener) noexcept { listener = newListener; }

    /**
        Starts a note, taking a free voice or stealing the oldest-triggered one.

        In mono with Legato on, a key arriving while the voice is held moves that voice instead of
        starting one, so its envelope and modulators run on.
    */
    void noteOn(int noteNumber, float velocity);

    /**
        Begins the release of exactly one voice: the oldest-triggered one still HELD on
        `noteNumber`.

        It does not stop the voice. The slot keeps sounding -- and keeps isActive -- for the
        whole release tail, and only stepEnvelope() retires it once the envelope reaches Idle.

        One pitch can occupy several slots, because noteOn() does not check whether it is
        already sounding. Each note-off therefore pairs with the earliest note-on it has not
        already answered, leaving any later voices on that pitch untouched. A pitch with no
        held voice is a no-op -- including when a slot is still ringing out its release on that
        same note number, which is exactly why the match tests isHeld and not just isActive.

        In mono, releasing the sounding key while another is held hands the voice to the most
        recently pressed of them instead -- sliding there with Legato on, retriggering with it off.
    */
    void noteOff(int noteNumber);

    /** Advances the anchor's parameters, the router and glides at a chunk boundary, publishing envelope levels first. */
    void advanceChunk(int chunkLength);

    /**
        Re-reads the eight envelope parameters; once per block.

        Not per sample or per voice: the parameters are global while the envelopes are per-voice, so
        one resolution per block serves every voice.
    */
    void refreshEnvelopeSettings();

    /** Fills `gains` with `voice`'s next `numSamples` envelope levels and retires it when the envelope reaches Idle, zero after that sample. */
    void stepEnvelope(int voice, float* gains, int numSamples) noexcept;

    /** Pointers to every voice, in pool order. */
    [[nodiscard]] Voice& voice(int index) noexcept { return voices[(size_t) index]; }
    [[nodiscard]] const Voice& voice(int index) const noexcept { return voices[(size_t) index]; }
    [[nodiscard]] int size() const noexcept { return (int) voices.size(); }

    /** The pitch wheel's semitones at this chunk. */
    [[nodiscard]] double getBendSemitones() const noexcept { return currentBendSemitones; }

    /** How many notes this block had to cut short because every voice was busy; zeroed by beginBlock(). Audio thread only. */
    [[nodiscard]] int getStealCountThisBlock() const noexcept { return stealCountThisBlock; }

    /** Starts a block's steal count. */
    void beginBlock() noexcept { stealCountThisBlock = 0; }

    /** The most recent note-on's MIDI note, 60 before any; written on the audio thread, readable from any. */
    [[nodiscard]] const std::atomic<int>& getLastTriggeredNote() const noexcept { return lastTriggeredNote; }

    /** The source the anchor envelope's levels are published to, for the processor to register. */
    [[nodiscard]] AmpEnvelopeSource& getAmpEnvelopeSource() noexcept { return ampEnvelopeSource; }

    /**
        The semitones a pitch-wheel position adds, scaling up and down separately.

        @param bend      the wheel, -1..1.
        @param upRange   semitones at bend 1.
        @param downRange semitones at bend -1, as a positive number.
    */
    [[nodiscard]] static double bendSemitones(float bend, int upRange, int downRange) noexcept;

    /**
        How many semitones per sample a glide moves, always positive; 0 when there is nothing to glide.

        @param fromPitch  where the glide starts, in MIDI semitones.
        @param toPitch    where it ends.
        @param glideMs    the glide time; per octave when `scaled`.
        @param scaled     whether the time applies per octave rather than to the whole glide.
        @param sampleRate samples per second.
    */
    [[nodiscard]] static double glideRatePerSample(double fromPitch, double toPitch, float glideMs,
                                                   bool scaled, double sampleRate) noexcept;

    /**
        The pitch a new note glides from, or std::nullopt when it does not glide.

        Always glides from the previous note even after it has finished sounding; Overlap only when a
        key was held as the new note arrived.

        @param glideOn         whether the glide time is above zero and a previous note exists.
        @param overlapOnly     whether the glide-overlap switch reads Overlap.
        @param overHeldKey     whether another key was held when this note arrived.
        @param previousActive  whether the previous note's voice is still sounding.
        @param previousPitch   that voice's current, possibly mid-glide, pitch.
        @param previousNote    that voice's MIDI note, used once it has stopped sounding.
    */
    [[nodiscard]] static std::optional<double> glideOrigin(bool glideOn, bool overlapOnly, bool overHeldKey,
                                                           bool previousActive, double previousPitch,
                                                           int previousNote) noexcept;

    /** `pitch` moved toward `target` by `rate * samples`, stopping exactly on the target. */
    [[nodiscard]] static double advanceGlide(double pitch, double target, double rate, int samples) noexcept;

private:
    /**
        Returns a slot to use for a new note, in a three-step order of preference: the first
        inactive slot, else the oldest-triggered slot that is only **releasing**, else the
        oldest-triggered slot of all.

        The middle step is the one worth stating. Stealing a note the user is still holding
        down is a far more audible failure than cutting short one that is already fading out,
        so a releasing voice is always taken first however old the held ones are.

        Searches and steals only among the first voiceLimit() slots, so a lowered voice count lets the
        slots above it finish rather than cutting them.

        The returned reference is not reset -- the caller owns clearing it. Undefined behaviour
        if the pool is empty, i.e. before prepare(). `noteNumber` is ignored; it is kept
        because a smarter policy would want it.
    */
    Voice& allocateNote(int noteNumber);

    /** How many slots a note may use: the voice-count entry, clamped to 1..the pool's size. */
    [[nodiscard]] int voiceLimit() const noexcept;

    /** Whether Legato is on and the pool is mono. */
    [[nodiscard]] bool monoLegato() const noexcept;

    /** Whether the Legato switch is on, at any voice count. */
    [[nodiscard]] bool legatoOn() const noexcept;

    /** The held, sounding voice started most recently, or -1 when no key is held. */
    [[nodiscard]] int mostRecentHeldVoice() const noexcept;

    /** The most recently pressed key still held, or -1. */
    [[nodiscard]] int mostRecentHeldKey() const noexcept;

    /** Moves the sounding mono voice to `noteNumber` without restarting its envelope or its modulators. */
    void legatoTo(int noteNumber);

    /**
        noteOn()'s former body: takes a slot within voiceLimit() and starts `noteNumber`.

        `continueFromVoice`, when not -1, is the voice whose envelope and modulators this note takes over.
    */
    void startNote(int noteNumber, float velocity, int continueFromVoice = -1);

    /** The pitch a note starting now glides from, or std::nullopt when it should not glide. */
    [[nodiscard]] std::optional<double> glideStartPitch(bool overHeldKey) const noexcept;

    /** Sets `note`'s pitch and glide rate for a note arriving on its midiNote, then makes it the latest started voice. */
    void beginPitch(Voice& note, std::optional<double> glideFrom);

    /**
        The anchor envelope's eight atomics, resolved once by name in the constructor, because no
        string lookup may reach the audio thread.
    */
    struct AmpEnvelopeParameterPointers
    {
        std::atomic<float>* attack = nullptr;
        std::atomic<float>* hold = nullptr;
        std::atomic<float>* decay = nullptr;
        std::atomic<float>* sustain = nullptr;
        std::atomic<float>* release = nullptr;
        std::atomic<float>* attackTension = nullptr;
        std::atomic<float>* decayTension = nullptr;
        std::atomic<float>* releaseTension = nullptr;
    };
    AmpEnvelopeParameterPointers ampEnvParams;

    // One block's envelope settings, shared by every voice. Refreshed at the top of each block; before
    // the first one it holds AhdsrEnvelope::Settings' own defaults.
    AhdsrEnvelope::Settings envelopeSettings;

    // The pitch wheel and its two ranges, resolved once in the constructor.
    std::atomic<float>* pitchBendValue = nullptr;
    DomainStateRegistry::Handle bendUpHandle;
    DomainStateRegistry::Handle bendDownHandle;

    // Refreshed at each modulation chunk, so every voice retunes against one bend per chunk.
    double currentBendSemitones = 0.0;

    DomainStateRegistry& domainState;

    // Held rather than owned: one router serves the whole plugin, and the pool is what tells it about notes.
    ModulationRouter& router;

    Listener* listener = nullptr;

    std::vector<Voice> voices;

    AmpEnvelopeSource ampEnvelopeSource;

    std::uint64_t nextNoteOnSequence = 0;

    DomainStateRegistry::Handle voiceCountHandle;
    DomainStateRegistry::Handle legatoHandle;

    // Per key, the order it was pressed in, 0 while up; what mono falls back to on a release. Audio thread only.
    std::array<juce::uint32, 128> heldKeySequence {};
    juce::uint32 nextHeldSequence = 1;

    // Whether another key was held when the note being started arrived, which Overlap glides on. Audio thread only.
    bool arrivedOverHeldKey = false;

    // The glide time and its two switches, resolved once in the constructor.
    std::atomic<float>* glideTimeValue = nullptr;
    DomainStateRegistry::Handle glideOverlapHandle;
    DomainStateRegistry::Handle glideScaledHandle;

    // The voice most recently started or moved by legato, whose current pitch the next glide starts from.
    int lastStartedVoice = -1;

    double sampleRate = 44100.0;

    // Counted here and logged by the processor, which owns the log.
    int stealCountThisBlock = 0;

    // Stored by noteOn() for the filter's key tracking, which has no voice of its own.
    std::atomic<int> lastTriggeredNote { 60 };
};
