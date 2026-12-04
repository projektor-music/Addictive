/*
  ==============================================================================

    VoicePool.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "VoicePool.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"

#include <algorithm>
#include <cmath>

//==============================================================================

/** Rounds a stored float to the nearest int, for the whole-number entries. */
static int roundToInt(float value) { return static_cast<int>(std::lround(value)); }

VoicePool::VoicePool(ParameterRegistry& registry, DomainStateRegistry& domainStateReference,
                     ModulationRouter& routerReference)
    : domainState(domainStateReference), router(routerReference)
{
    ampEnvParams.attack         = registry.getRawParameterPointer(ParameterConfigs::ampEnvAttackID);
    ampEnvParams.hold           = registry.getRawParameterPointer(ParameterConfigs::ampEnvHoldID);
    ampEnvParams.decay          = registry.getRawParameterPointer(ParameterConfigs::ampEnvDecayID);
    ampEnvParams.sustain        = registry.getRawParameterPointer(ParameterConfigs::ampEnvSustainID);
    ampEnvParams.release        = registry.getRawParameterPointer(ParameterConfigs::ampEnvReleaseID);
    ampEnvParams.attackTension  = registry.getRawParameterPointer(ParameterConfigs::ampEnvAttackTensionID);
    ampEnvParams.decayTension   = registry.getRawParameterPointer(ParameterConfigs::ampEnvDecayTensionID);
    ampEnvParams.releaseTension = registry.getRawParameterPointer(ParameterConfigs::ampEnvReleaseTensionID);

    pitchBendValue = registry.getRawParameterPointer(ParameterConfigs::pitchBendID);
    bendUpHandle = domainState.resolve(DomainStateConfigs::keyboardBendUpID);
    bendDownHandle = domainState.resolve(DomainStateConfigs::keyboardBendDownID);
    voiceCountHandle = domainState.resolve(DomainStateConfigs::voiceCountID);
    legatoHandle = domainState.resolve(DomainStateConfigs::legatoID);
    glideTimeValue = registry.getRawParameterPointer(ParameterConfigs::glideTimeID);
    glideOverlapHandle = domainState.resolve(DomainStateConfigs::glideOverlapID);
    glideScaledHandle = domainState.resolve(DomainStateConfigs::glideScaledID);

    jassert(ampEnvParams.attack != nullptr && ampEnvParams.hold != nullptr
            && ampEnvParams.decay != nullptr && ampEnvParams.sustain != nullptr
            && ampEnvParams.release != nullptr && ampEnvParams.attackTension != nullptr
            && ampEnvParams.decayTension != nullptr && ampEnvParams.releaseTension != nullptr);
}

void VoicePool::prepare(const double newSampleRate, const int maxNotes)
{
    sampleRate = newSampleRate;
    voices.assign((size_t) maxNotes, Voice{});
    heldKeySequence.fill(0);
    lastStartedVoice = -1;

    for (int voice = 0; voice < (int) voices.size(); ++voice)
        voices[(size_t) voice].voiceIndex = voice;

    // Every envelope needs the rate too. A default-constructed AhdsrEnvelope assumes 44100, so
    // skipping this would silently render every stage at the wrong length on any other rate --
    // wrong by exactly the ratio between them, which is subtle enough to pass for a design choice.
    for (auto& note : voices)
        note.envelope.prepare(sampleRate);
}

void VoicePool::clear()
{
    for (int voice = 0; voice < (int) voices.size(); ++voice)
    {
        auto& note = voices[(size_t) voice];

        note = Voice{};
        note.voiceIndex = voice;
        note.envelope.prepare(sampleRate);
    }
}

double VoicePool::glideRatePerSample(double fromPitch, double toPitch, float glideMs, bool scaled,
                                          double sampleRate) noexcept
{
    const double distance = std::abs(toPitch - fromPitch);

    if (glideMs <= 0.0f || distance == 0.0)
        return 0.0;

    const double timeMs = scaled ? glideMs * distance / Constants::semitonesPerOctave : (double) glideMs;
    return distance / (timeMs * sampleRate / 1000.0);
}

double VoicePool::advanceGlide(double pitch, double target, double rate, int samples) noexcept
{
    const double step = rate * samples;

    if (rate <= 0.0 || std::abs(target - pitch) <= step)
        return target;

    return pitch < target ? pitch + step : pitch - step;
}

double VoicePool::bendSemitones(float bend, int upRange, int downRange) noexcept
{
    return bend >= 0.0f ? (double) bend * upRange : (double) bend * downRange;
}

VoicePool::Voice& VoicePool::allocateNote(int noteNumber)
{
    juce::ignoreUnused(noteNumber);

    const int limit = voiceLimit();

    for (int slot = 0; slot < limit; ++slot)
        if (! voices[(size_t) slot].isActive)
            return voices[(size_t) slot];

    // Every slot is sounding, so something has to be cut short. A voice that is only ringing out
    // its release goes first, however old the held ones are: the user has already let go of it,
    // where stealing a key they are still holding down is the far more audible failure. Only when
    // every slot is still held does age decide.
    Voice* oldestReleasing = nullptr;
    Voice* oldestOfAll = nullptr;

    for (int slot = 0; slot < limit; ++slot)
    {
        auto& note = voices[(size_t) slot];

        if (oldestOfAll == nullptr || note.noteOnSequence < oldestOfAll->noteOnSequence)
            oldestOfAll = &note;

        if (! note.isHeld && (oldestReleasing == nullptr
                              || note.noteOnSequence < oldestReleasing->noteOnSequence))
            oldestReleasing = &note;
    }

    ++stealCountThisBlock;

    return oldestReleasing != nullptr ? *oldestReleasing : *oldestOfAll;
}

void VoicePool::refreshEnvelopeSettings()
{
    envelopeSettings.attackMs  = ampEnvParams.attack->load();
    envelopeSettings.holdMs    = ampEnvParams.hold->load();
    envelopeSettings.decayMs   = ampEnvParams.decay->load();
    envelopeSettings.releaseMs = ampEnvParams.release->load();

    // The one place decibels become gain. The parameter is dB because that is what a knob wants;
    // the envelope is linear because that is what a signal wants. Converting here costs one call
    // per block rather than one per voice per sample.
    envelopeSettings.sustainGain = juce::Decibels::decibelsToGain(ampEnvParams.sustain->load(),
                                                                  ParameterConfigs::ampEnvSustainMinDb);

    envelopeSettings.attackShape  = ampEnvParams.attackTension->load();
    envelopeSettings.decayShape   = ampEnvParams.decayTension->load();
    envelopeSettings.releaseShape = ampEnvParams.releaseTension->load();
}

void VoicePool::advanceChunk(const int chunkLength)
{
    // Before the router reads its sources, so this chunk's rows see the envelopes as they stand.
    const Voice* newest = nullptr;

    for (const auto& note : voices)
    {
        ampEnvelopeSource.publish(note.voiceIndex, note.isActive ? note.envelope.getLevel() : 0.0f);

        if (note.isActive && (newest == nullptr || note.noteOnSequence > newest->noteOnSequence))
            newest = &note;
    }

    ampEnvelopeSource.publishPlayhead(newest != nullptr ? newest->envelope.getPlayheadPosition() : -1.0f);

    router.advanceChunk(chunkLength);

    currentBendSemitones = bendSemitones(pitchBendValue->load(),
                                         roundToInt(domainState.get(bendUpHandle, 0)),
                                         roundToInt(domainState.get(bendDownHandle, 0)));

    // Once per chunk like every other tuning change; the retune check hears the move.
    for (auto& note : voices)
        if (note.isActive && note.pitch != note.midiNote)
            note.pitch = advanceGlide(note.pitch, note.midiNote, note.glideRate, chunkLength);
}

void VoicePool::stepEnvelope(const int voice, float* gains, const int numSamples) noexcept
{
    auto& note = voices[(size_t) voice];

    for (int s = 0; s < numSamples; ++s)
    {
        gains[s] = note.envelope.nextSample(envelopeSettings);

        // The only place a voice is retired. Note-off begins a release; the slot stays in use for
        // the whole tail and becomes reusable here, one sample after the envelope reaches Idle.
        if (! note.envelope.isActive())
        {
            std::fill(gains + s + 1, gains + numSamples, 0.0f);
            note.isActive = false;

            if (listener != nullptr)
                listener->voiceRetired(voice);

            return;
        }
    }
}

int VoicePool::voiceLimit() const noexcept
{
    const int pool = (int) voices.size();

    if (pool == 0)
        return 0;

    return juce::jlimit(1, pool, roundToInt(domainState.get(voiceCountHandle, 0)));
}

bool VoicePool::monoLegato() const noexcept
{
    return voiceLimit() == 1 && legatoOn();
}

bool VoicePool::legatoOn() const noexcept
{
    return domainState.get(legatoHandle, 0) >= 0.5f;
}

int VoicePool::mostRecentHeldVoice() const noexcept
{
    int voice = -1;
    std::uint64_t newest = 0;

    for (const auto& note : voices)
    {
        if (! note.isActive || ! note.isHeld)
            continue;

        if (voice < 0 || note.noteOnSequence > newest)
        {
            voice = note.voiceIndex;
            newest = note.noteOnSequence;
        }
    }

    return voice;
}

int VoicePool::mostRecentHeldKey() const noexcept
{
    int key = -1;
    juce::uint32 latest = 0;

    for (int candidate = 0; candidate < (int) heldKeySequence.size(); ++candidate)
    {
        if (heldKeySequence[(size_t) candidate] > latest)
        {
            latest = heldKeySequence[(size_t) candidate];
            key = candidate;
        }
    }

    return key;
}

std::optional<double> VoicePool::glideOrigin(bool glideOn, bool overlapOnly, bool overHeldKey,
                                                  bool previousActive, double previousPitch,
                                                  int previousNote) noexcept
{
    if (! glideOn || (overlapOnly && ! overHeldKey))
        return std::nullopt;

    // A finished voice's pitch is wherever its glide stopped, which is its own note.
    return previousActive ? previousPitch : (double) previousNote;
}

std::optional<double> VoicePool::glideStartPitch(bool overHeldKey) const noexcept
{
    const bool hasPrevious = lastStartedVoice >= 0 && lastStartedVoice < (int) voices.size();
    const bool glideOn = glideTimeValue->load() > 0.0f && hasPrevious;

    if (! hasPrevious)
        return std::nullopt;

    const auto& from = voices[(size_t) lastStartedVoice];
    const bool overlapOnly = domainState.get(glideOverlapHandle, 0) >= 0.5f;

    return glideOrigin(glideOn, overlapOnly, overHeldKey, from.isActive, from.pitch, from.midiNote);
}

void VoicePool::beginPitch(Voice& note, std::optional<double> glideFrom)
{
    if (glideFrom.has_value())
    {
        note.pitch = *glideFrom;
        note.glideRate = glideRatePerSample(*glideFrom, note.midiNote, glideTimeValue->load(),
                                            domainState.get(glideScaledHandle, 0) >= 0.5f, sampleRate);
    }
    else
    {
        note.pitch = note.midiNote;
        note.glideRate = 0.0;
    }

    lastStartedVoice = note.voiceIndex;
}

void VoicePool::legatoTo(int noteNumber)
{
    // Read before the move, since the mono voice is usually the one the glide starts from.
    const auto glideFrom = glideStartPitch(true);

    auto& note = voices.front();
    note.midiNote = noteNumber;
    beginPitch(note, glideFrom);

    if (listener != nullptr)
        listener->voiceMoved(note.voiceIndex);
}

void VoicePool::noteOn(int noteNumber, float velocity)
{
    lastTriggeredNote.store(noteNumber, std::memory_order_relaxed);

    arrivedOverHeldKey = mostRecentHeldKey() >= 0;
    heldKeySequence[(size_t) noteNumber] = nextHeldSequence++;

    // In legato the held mono voice moves rather than restarting, so its envelope and modulators run on.
    if (monoLegato() && voices.front().isActive && voices.front().isHeld)
    {
        legatoTo(noteNumber);
        return;
    }

    // Before startNote() takes a slot, which may be the held voice itself.
    const int continueFrom = voiceLimit() > 1 && legatoOn() ? mostRecentHeldVoice() : -1;

    startNote(noteNumber, velocity, continueFrom);
}

void VoicePool::startNote(int noteNumber, float velocity, int continueFromVoice)
{
    // Before the slot is taken, because the slot taken may be the very voice the glide starts from.
    const auto glideFrom = glideStartPitch(arrivedOverHeldKey);

    // Copied for the same reason: the slot taken may be the voice being continued.
    std::optional<AhdsrEnvelope> continuedEnvelope;

    if (juce::isPositiveAndBelow(continueFromVoice, (int) voices.size()))
        continuedEnvelope = voices[(size_t) continueFromVoice].envelope;

    Voice& note = allocateNote(noteNumber);

    // Read back before the wipe, since the default assignment below clears it along with everything
    // else and a slot's position in the pool never changes.
    const int voice = note.voiceIndex;

    note = Voice{};
    note.voiceIndex = voice;
    note.midiNote = noteNumber;
    note.isActive = true;
    note.isHeld = true;
    note.noteOnSequence = nextNoteOnSequence++;
    beginPitch(note, glideFrom);

    // Told which voice, so a per-voice modulator restarts THIS note's copy rather than every note's.
    // It also records the voice a voiceless read collapses to, which is why it goes here rather than
    // wherever the note first produces sound.
    if (continuedEnvelope.has_value())
    {
        // Legato: the new voice enters at the held voice's stage and level, with no new attack, so
        // notes triggered at different moments move in sync.
        router.noteOnContinuing(voice, continueFromVoice);
        note.envelope = *continuedEnvelope;
    }
    else
    {
        router.noteOn(voice);

        // Assigning a default Voice over the slot above also default-constructs its envelope,
        // which resets the sample rate to AhdsrEnvelope's own assumption -- so the rate has to be
        // handed back before the note starts. prepare() resets to Idle; noteOn() then enters Attack.
        note.envelope.prepare(sampleRate);
        note.envelope.noteOn();
    }

    if (listener != nullptr)
        listener->voiceStarted(voice, velocity, continueFromVoice);
}

void VoicePool::noteOff(int noteNumber)
{
    heldKeySequence[(size_t) noteNumber] = 0;

    // Last-note priority in mono: releasing the sounding key hands the voice to the newest key still held.
    if (voiceLimit() == 1)
    {
        const auto& mono = voices.front();

        if (mono.isActive && mono.isHeld && mono.midiNote == noteNumber)
        {
            if (const int next = mostRecentHeldKey(); next >= 0)
            {
                // Another key is held by definition, so Overlap glides here too.
                arrivedOverHeldKey = true;

                if (monoLegato())
                    legatoTo(next);
                else
                    startNote(next, 1.0f);

                return;
            }
        }
    }

    Voice* oldest = nullptr;

    for (auto& note : voices)
    {
        // Both flags are part of the match, not filters applied afterwards. A retired slot keeps
        // its midiNote on purpose, so pitch alone would find voices that already finished --
        // and isHeld is what stops a second note-off landing on a voice that is merely still
        // ringing out, which would cut that tail off AND leave the genuinely held voice sounding
        // forever.
        if (!note.isActive || !note.isHeld || note.midiNote != noteNumber)
            continue;

        if (oldest == nullptr || note.noteOnSequence < oldest->noteOnSequence)
            oldest = &note;
    }

    if (oldest != nullptr)
    {
        router.noteOff(oldest->voiceIndex);

        // The voice keeps sounding. Only the envelope reaching Idle retires it, in stepEnvelope().
        oldest->isHeld = false;
        oldest->envelope.noteOff();
    }
}
