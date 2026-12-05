/*
  ==============================================================================

    OvertoneEngine.cpp
    Created: 1 Nov 2025 4:22:24pm
    Author:  Projektor

  ==============================================================================
*/

#include "OvertoneEngine.h"

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/MixConfigs.h"

#include <algorithm>
#include <cmath>

//==============================================================================

/** Rounds a parameter's float value to the nearest int, for the integer tuning parameters. */
static int roundToInt(float value) { return static_cast<int>(std::lround(value)); }

/**
    The randomization generator's seed.

    A fixed number rather than the clock, and file-local rather than shared, because nothing outside
    this file has any business choosing it. What it buys is reproducibility: the same notes through
    the same patch render the same samples every time, which is what a recorded null-test baseline
    needs and what makes two engines in a test comparable. The value itself is arbitrary.

    The consequence worth stating: every freshly prepared engine rolls the same FIRST value, so two
    engines prepared side by side do not differ until they have drawn different numbers of times.
    That is invisible in play -- a session's notes all come from one prepared engine, and the
    sequence varies from note to note as it should -- but it means a test comparing two note-ons has
    to take them from the same engine.
*/
static constexpr juce::int64 phaseRandomSeed = 0xADD1C7;

static_assert(Constants::modulationChunkSamples <= HarmonicKernels::maxSamples);

// The PM/FM band limit: a harmonic fades over at most the last tenth of the band below Nyquist, and its
// gain glides over 2 ms, short enough to follow an audio-rate sweep and long enough not to click.
static constexpr double nyquistCycles = 0.5;
static constexpr double bandLimitFadeCycles = 0.05;
static constexpr double bandLimitGlideSeconds = 0.002;

OvertoneEngine::OvertoneEngine(const int generatorIndex, VoicePool& voicePool,
                               ParameterRegistry& registryReference,
                               DomainStateRegistry& domainStateReference,
                               ModulationRouter& routerReference)
    : generator(generatorIndex), pool(voicePool),
      registry(registryReference), domainState(domainStateReference), router(routerReference)
{
    // Through the router rather than straight off the registry, which is what makes every one of
    // these modulatable. The read is resolved once here and held forever: each carries pointers that
    // are fixed for the router's life, so nothing is re-resolved when an assignment appears.
    tuningParams.octave          = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_Octave));
    tuningParams.semitone        = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_Semitone));
    tuningParams.cent            = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_Cent));
    tuningParams.coarsePitch     = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_CoarsePitch));
    tuningParams.frequencyOffset = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_FrequencyOffset));

    outputVolume   = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputVolume));
    outputMute     = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputMute));
    outputPolarity = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputPolarity));
    outputHardClip = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputHardClip));
    outputSoftClip = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputSoftClip));

    basicsParams.phase     = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_HarmonicPhase));
    basicsParams.randomize = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_HarmonicRandomize));
    basicsParams.count     = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_HarmonicCount));

    // The one place this engine touches a string on the domain-state side. resolve() hashes and
    // compares one, which belongs at construction rather than on any path a block reaches.
    harmonicVolumeHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::harmonicVolumeID));
    harmonicPhaseHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::harmonicPhaseID));
    harmonicRatioHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::harmonicRatioID));
    // Shared by every generator: the scale has one entry set rather than one per generator.
    scaleKeyHandle = domainState.resolve(DomainStateConfigs::oscScaleKeyID);
    scaleTypeHandle = domainState.resolve(DomainStateConfigs::oscScaleTypeID);
    scaleModeHandle = domainState.resolve(DomainStateConfigs::oscScaleModeID);
    scaleCoarseHandle = domainState.resolve(DomainStateConfigs::oscScaleCoarseID);
    scaleFreqOffsetHandle = domainState.resolve(DomainStateConfigs::oscScaleFreqOffsetID);
    chainOccupantHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainOccupantID));
    chainOrderHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainOrderID));
    chainTargetEnableHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainTargetEnableID));
    chainPhaseCyclesHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainPhaseCyclesID));
    chainBypassHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainBypassID));
    chainOptionsHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::chainOptionsID));

    for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
        insertCurveHandles[(size_t) block] = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::insertCurveID(block)));

    // The five blocks' forty parameters, cached the same way every other parameter here is. Built
    // from the ID functions rather than from forty named constants, which is also how they were
    // declared -- one loop cannot paste the wrong ID beside the wrong slot.
    for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
    {
        auto& pointers = insertBlockParams[block];

        pointers.depthVolume = router.readFor(ModulationTargets::generatorTarget(generator, ModulationTargets::insertDepthVolumeTarget(block)));
        pointers.depthPhase  = router.readFor(ModulationTargets::generatorTarget(generator, ModulationTargets::insertDepthPhaseTarget(block)));
        pointers.depthRatio  = router.readFor(ModulationTargets::generatorTarget(generator, ModulationTargets::insertDepthRatioTarget(block)));

        for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
            pointers.params[index] = router.readFor(ModulationTargets::generatorTarget(generator, ModulationTargets::insertParamTarget(block, index)));

        // Every effect this engine could ever run, constructed once, here. The audio thread then
        // only ever SELECTS one, so placing or removing an effect never constructs, destroys or
        // transfers ownership of anything while the cook might be running. The block index goes in
        // because an effect with per-block domain state resolves its own entry here, on the message
        // thread, where resolve()'s string hash is free.
        for (int type = 1; type <= HarmonicInsertTypeInfo::libraryCount; ++type)
            insertInstances[block][type - 1]
                = HarmonicInsertTypeInfo::create((HarmonicInsertTypeInfo::Type) type, domainState, block, generator);
    }

    outputAmpEnv = router.readFor(ModulationTargets::generatorTarget(generator, ModTarget::Osc1_OutputAmpEnv));

    jassert(chainOccupantHandle.isValid() && chainOrderHandle.isValid()
            && chainTargetEnableHandle.isValid() && chainPhaseCyclesHandle.isValid() && chainBypassHandle.isValid() && chainOptionsHandle.isValid());
    jassert(scaleKeyHandle.isValid() && scaleTypeHandle.isValid()
                && scaleModeHandle.isValid() && scaleCoarseHandle.isValid()
                && scaleFreqOffsetHandle.isValid());
    jassert(harmonicVolumeHandle.isValid() && harmonicPhaseHandle.isValid()
            && harmonicRatioHandle.isValid());
}

void OvertoneEngine::prepareToPlay(double sampleRate, int /*samplesPerBlock*/, int maxNotes)
{
    this->sampleRate = sampleRate;
    harmonicKernel = HarmonicKernels::select().render;
    modulatedKernel = HarmonicKernels::selectModulated();

    for (int samples = 1; samples <= Constants::modulationChunkSamples; ++samples)
        bandLimitGlides[(size_t) samples] = 1.0 - std::exp(-(double) samples / (bandLimitGlideSeconds * sampleRate));

    baseVoiceCount = maxNotes;
    voiceHarmonics.assign((size_t) (maxNotes + Constants::unisonCopyPool), VoiceHarmonics{});

    for (int voice = 0; voice < baseVoiceCount; ++voice)
        voiceHarmonics[(size_t) voice].voiceIndex = voice;

    copySlots.resize((size_t) maxNotes * MixConfigs::cellCount * Constants::maxUnisonCount);
    freeCopies.reserve(Constants::unisonCopyPool);
    resetCopies();

    // One channel, because the engine is mono by construction -- one value per sample that the
    // render duplicates across the buffer, so storing more would store the same
    // numbers twice. Capacity is the shared ceiling at the highest supported rate rather than a
    // count derived from THIS rate: the ring is allocated by the first call and never resized, so
    // it has to be big enough for any rate the session may later switch to.
    outputTap.prepare(1, Constants::analysisTapCapacitySamples, sampleRate);

    harmonicRandom.setSeed(phaseRandomSeed);

    // Latch first, then cook: the latch is what makes the next dirty check report only changes made
    // AFTER this point, and cooking here is what lets the very first note-on read a filled array
    // rather than the zeroes the members were built with.
    chainInputsChanged();
    recookArrays();
}

void OvertoneEngine::replaceInsert(const int block, const int type, std::unique_ptr<HarmonicInsert> insert)
{
    insertInstances[block][type - 1] = std::move(insert);
}

void OvertoneEngine::clear()
{
    for (int voice = 0; voice < (int) voiceHarmonics.size(); ++voice)
    {
        voiceHarmonics[(size_t) voice] = VoiceHarmonics{};
        voiceHarmonics[(size_t) voice].voiceIndex = voice < baseVoiceCount ? voice : 0;
    }

    resetCopies();
}

void OvertoneEngine::resetCopies()
{
    std::fill(copySlots.begin(), copySlots.end(), -1);
    freeCopies.clear();

    for (int slot = baseVoiceCount; slot < (int) voiceHarmonics.size(); ++slot)
        freeCopies.push_back(slot);
}

int OvertoneEngine::copyTableIndexOf(const int voice, const int cell, const int copyIndex) noexcept
{
    return (voice * MixConfigs::cellCount + cell) * Constants::maxUnisonCount + copyIndex;
}

double OvertoneEngine::tunedSemitoneOffset(const double notePitch, const int octave, const int semitone,
                                          const int cent, const float coarsePitch,
                                          const MusicalScale::Choice scaleChoice,
                                          const bool snapConsumesCoarsePitch)
{
    // The sum exactly as it was written before the scale existed, in the same order and with the
    // same promotions. It is left untouched rather than folded into the arithmetic below because the
    // correction added at the end is exactly 0.0 whenever no collection is selected -- so the
    // inactive path stays bit-identical to the recorded null-test baselines rather than merely close.
    const double tuned = (octave * Constants::semitonesPerOctave) + semitone
                             + (cent / Constants::centsPerSemitone) + coarsePitch;

    // ABSOLUTE, not an offset from the played note: the key is a pitch class, so the answer depends
    // on where the input sits within its octave, which an offset cannot say.
    double stepped = notePitch + (octave * Constants::semitonesPerOctave) + semitone;

    if (snapConsumesCoarsePitch)
        stepped += coarsePitch;

    // Taken as a DELTA rather than as the snapped pitch itself, and that is what makes both halves
    // of the contract hold at once. Returning `snapped - notePitch + cent/100` instead would be the
    // same value mathematically and NOT the same double: adding a note number in the 60s to a
    // hundredth of a semitone and subtracting it again rounds the small term away. A delta of
    // exactly zero, added to the untouched sum above, cannot.
    //
    // It also lands cent on the corrected pitch and leaves coarse pitch wherever the toggle put it,
    // in one expression, because whichever of the two the snap consumed is already inside `tuned`.
    return tuned + (MusicalScale::snap(stepped, scaleChoice) - stepped);
}

MusicalScale::Choice OvertoneEngine::currentScaleChoice() const
{
    // Rounded rather than cast: the entries are Enum-kind and hold whole numbers, but they are
    // stored as floats like every other domain-state value, and a truncating cast would turn a
    // value a hair below an integer into the index beneath it.
    return { roundToInt(domainState.get(scaleKeyHandle, 0)),
             (MusicalScale::Scale) roundToInt(domainState.get(scaleTypeHandle, 0)),
             roundToInt(domainState.get(scaleModeHandle, 0)) };
}

bool OvertoneEngine::snapConsumesCoarsePitch() const
{
    return domainState.get(scaleCoarseHandle, 0) >= 0.5f;
}

bool OvertoneEngine::locksFundamentalToScale() const
{
    // The collection is tested first and the toggle second, because "locked to the scale" has no
    // meaning without one. That ordering is also what keeps a scale-less patch arithmetically
    // untouched by this entire feature, however the toggle happens to be left.
    return currentScaleChoice().scale != MusicalScale::Off
               && domainState.get(scaleFreqOffsetHandle, 0) >= 0.5f;
}

double OvertoneEngine::computeTunedFrequency(double notePitch, int voice) const
{
    // getMidiNoteInHertz()'s formula over a fractional pitch, so a whole note gives bit-identically its answer.
    const double baseFrequency = 440.0 * std::pow(2.0, (notePitch - 69.0) / 12.0);

    // Read per voice rather than once per block: a per-voice modulator makes each note's tuning its
    // own, and a value read outside the voice loop would apply one voice's pitch to every voice.
    const int   octave      = roundToInt(tuningParams.octave.valueFor(voice));
    const int   semitone    = roundToInt(tuningParams.semitone.valueFor(voice));
    const int   cent        = roundToInt(tuningParams.cent.valueFor(voice));
    const float coarsePitch = tuningParams.coarsePitch.valueFor(voice);

    // After the snap, so a bend slides between scale notes rather than being pulled back onto them.
    const double totalSemitones = tunedSemitoneOffset(notePitch, octave, semitone, cent, coarsePitch,
                                                      currentScaleChoice(), snapConsumesCoarsePitch())
                                  + pool.getBendSemitones();
    const double frequencyRatio = std::pow(2.0, totalSemitones / Constants::semitonesPerOctave);

    return baseFrequency * frequencyRatio;
}

double OvertoneEngine::tunedFrequencyOf(const VoiceHarmonics& note) const
{
    const double tuned = computeTunedFrequency(pool.voice(note.voiceIndex).pitch, note.voiceIndex);

    return juce::exactlyEqual(note.unisonDetuneSemitones, 0.0)
               ? tuned
               : tuned * std::pow(2.0, note.unisonDetuneSemitones / Constants::semitonesPerOctave);
}

namespace
{
    /**
        `offsetHz` expressed as a multiple of `fundamentalFrequency`, so it can be added to a ratio
        rather than to a frequency.

        This is the per-voice half of the fold: the offset is a tuning control in Hz, and the arrays
        store ratios, so exactly one division per voice per retune converts between them. Doing it
        per harmonic instead would be 512 divisions for one number.

        Answers 0 for a zero fundamental, which no MIDI note produces but a default-constructed
        VoiceHarmonics does. That is a new failure mode rather than a defensive habit: the additive form
        this replaced never divided at all.
    */
    double offsetAsRatio(const double offsetHz, const double fundamentalFrequency)
    {
        return fundamentalFrequency != 0.0 ? offsetHz / fundamentalFrequency : 0.0;
    }

    /**
        The offset ratio harmonic `element` actually receives.

        Zero for element 0 while the fundamental is locked, and `offsetRatio` for everything else.
        That one exemption is the whole of the lock: harmonic 1 is what carries the perceived pitch,
        so leaving it alone keeps the note exactly where the scale put it while every partial above
        it still spreads by the full offset.

        Takes the flag rather than reading it, because a retune has to answer this question twice --
        once for the interval that just elapsed and once for the one starting now -- and those two
        answers differ whenever the toggle moved mid-note.

        @param element           0-based harmonic index; element 0 is the fundamental.
        @param offsetRatio       The offset every unlocked harmonic receives.
        @param fundamentalLocked Whether element 0 is exempt.
    */
    double offsetFor(const int element, const double offsetRatio, const bool fundamentalLocked)
    {
        return (fundamentalLocked && element == 0) ? 0.0 : offsetRatio;
    }

    /**
        Whether a harmonic sitting at `harmonicFrequency` is inside the band at `sampleRate`.

        One function rather than the same comparison written in two places, and that is the whole
        point of it: the count uses it to decide the loop bound and the retune uses it to decide
        whether to zero a harmonic's state. If those two could disagree, a harmonic could be inside
        the bound and left running above Nyquist -- which is exactly the failure a full scan would
        otherwise introduce.

        An upper bound only. Every negative frequency passes, which is deliberate: what keeps the
        magnitude below Nyquist at the bottom end is ParameterConfigs::frequencyOffsetMin, and the
        retune's sign recovery relies on that rather than on anything here.

        @param harmonicFrequency the harmonic's frequency in Hz, offset included.
        @param sampleRate        the rate whose half is Nyquist.
    */
    bool isBelowNyquist(const double harmonicFrequency, const double sampleRate)
    {
        return harmonicFrequency < sampleRate / 2.0;
    }
}

int OvertoneEngine::audibleHarmonicCount(const std::array<float, Constants::harmonicAmount>& ratios,
                                         const double fundamentalFrequency, const double offsetRatio,
                                         const bool fundamentalLocked, const double sampleRate) noexcept
{
    int highestAudible = -1;

    // Every harmonic, rather than a walk that stops at the first miss. The early exit this replaced
    // was correct only while the ratios were non-decreasing in h -- which the defaults are, and
    // which the remap insert's ratio target is the first thing able to break. A curve that pushes
    // harmonic 5 above Nyquist while leaving harmonic 6 below it would have silenced a partial that
    // sounds, with nothing anywhere to report the mistake.
    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        const double harmonicFrequency = fundamentalFrequency
                                             * ((double) ratios[(size_t) h]
                                                + offsetFor(h, offsetRatio, fundamentalLocked));

        if (isBelowNyquist(harmonicFrequency, sampleRate))
            highestAudible = h;
    }

    // The HIGHEST audible plus one, not the array's length. This count is renderVoiceHarmonics()'s per-sample
    // loop bound, so returning the whole array would be equally correct and would make every high
    // note pay for hundreds of silent harmonics on every sample -- a per-sample regression traded
    // for a retune-time correctness problem. A gap below the bound costs nothing: retuneHarmonics()
    // zeroes an inaudible harmonic's state, and zero is a fixed point of the recurrence.
    //
    // `highestAudible + 1` is a COUNT here, not a harmonic number standing in for a ratio. It stays
    // an integer for the same reason the loop bound does.
    return highestAudible + 1;
}

int OvertoneEngine::computeActiveHarmonicCount(const VoiceHarmonics& note, double fundamentalFrequency,
                                               const bool fundamentalLocked) const
{
    const int frequencyOffset = roundToInt(tuningParams.frequencyOffset.valueFor(note.voiceIndex));

    return audibleHarmonicCount(note.ratios, fundamentalFrequency,
                                offsetAsRatio(frequencyOffset, fundamentalFrequency),
                                fundamentalLocked, sampleRate);
}

void OvertoneEngine::retuneHarmonics(VoiceHarmonics& note, double newFundamentalFrequency)
{
    // Advance every harmonic's live phase accumulator by however long it's been since the last
    // retune, using the frequency that was ACTUALLY in effect during that interval (note.frequency
    // / note.frequencyOffsetAtLastRetune, not yet overwritten below) -- cheap arithmetic only, no
    // trig, so a currently-dormant harmonic's accumulator still tracks its true frequency path.
    //
    // Both of this function's reads of the OUTGOING frequency convert the outgoing offset against
    // the outgoing fundamental, so the conversion is hoisted once for the whole function. Neither
    // field is overwritten until the very end, which is what makes one hoist correct for both.
    const double outgoingOffsetRatio = offsetAsRatio(note.frequencyOffsetAtLastRetune, note.frequency);

    // Read once for the whole retune. The outgoing half of every expression below pairs it with the
    // note's own remembered flag instead, so a toggle moved mid-note cannot make the reconstruction
    // describe a frequency path the voice never actually took.
    const bool fundamentalLocked = locksFundamentalToScale();

    const double elapsedSamples = (double) note.samplesSinceLastRetune;
    if (elapsedSamples > 0.0)
    {
        for (int h = 0; h < Constants::harmonicAmount; ++h)
        {
            const double oldHarmonicFrequency = note.frequency
                                                     * (note.ratios[h] + offsetFor(h, outgoingOffsetRatio,
                                                                                   note.fundamentalLockedAtLastRetune));
            const double oldAngularFrequency  = juce::MathConstants<double>::twoPi * oldHarmonicFrequency / sampleRate;
            note.phaseAccumulator[h] = std::fmod(note.phaseAccumulator[h] + oldAngularFrequency * elapsedSamples,
                                                  juce::MathConstants<double>::twoPi);
        }
    }

    const int frequencyOffset        = roundToInt(tuningParams.frequencyOffset.valueFor(note.voiceIndex));
    const int newActiveHarmonicCount = computeActiveHarmonicCount(note, newFundamentalFrequency, fundamentalLocked);
    const int previouslyActiveCount  = note.activeHarmonicCount;

    // The incoming pair's conversion, hoisted for the same reason as the outgoing one above.
    const double newOffsetRatio = offsetAsRatio(frequencyOffset, newFundamentalFrequency);

    for (int h = 0; h < newActiveHarmonicCount; ++h)
    {
        const double harmonicFrequency = newFundamentalFrequency
                                              * (note.ratios[h] + offsetFor(h, newOffsetRatio, fundamentalLocked));
        // BOTH halves, and the Nyquist half is what the full scan made necessary. While the count
        // stopped at the first miss, everything below it was below Nyquist by construction and this
        // could not have been anything else. It can now: a ratio curve puts gaps in the middle, and
        // a harmonic left running above Nyquist would not merely alias -- it would break the sign
        // recovery further down, whose whole premise is that a magnitude below Nyquist puts the
        // angle inside (-pi, pi). The test is the same function the count uses, so the two cannot
        // drift into disagreeing about which harmonics are inside the bound.
        const bool isAudibleNow = isBelowNyquist(harmonicFrequency, sampleRate)
                                      && (ParameterConfigs::frequencyOffsetAliasingEnabled
                                          || harmonicFrequency > 0.0);

        const double angularFrequency = juce::MathConstants<double>::twoPi * harmonicFrequency / sampleRate;
        const double cosNew = std::cos(angularFrequency);

        const bool wasActiveLastRetune = (h < previouslyActiveCount) && note.harmonicIsAudible[h];

        if (!isAudibleNow)
        {
            // Silenced -- above Nyquist, or at or below zero with fold-back disabled: zero state so
            // it contributes nothing -- a fixed point of the recurrence (2cos(theta)*0 - 0 == 0),
            // so this costs nothing extra in renderVoiceHarmonics() and needs no per-sample branch there.
            // This is also what makes a GAP in the middle of the count free rather than merely
            // correct, which is the whole reason the count may now contain one.
            note.lastSample[h] = 0.0;
            note.secondLastSample[h] = 0.0;
        }
        else if (!wasActiveLastRetune || note.phasesNeedReseed)
        {
            // Two cases share this branch, and the second one COSTS something on purpose.
            //
            // Newly active: read the live-tracked accumulator instead of guessing from elapsed
            // note-on time -- correct even though this harmonic may have been dormant, since it
            // was advanced above along its real frequency path.
            //
            // Or the cook pushed new phases into a voice that is already sounding, in which case
            // the output DOES jump -- and that is the point. A phase that cannot be heard is not a
            // control. A threshold below which the jump is suppressed, and a per-block slew towards
            // the new phase, were both considered and rejected: during a drag the reseed happens at
            // block rate with a small delta each time, which reads as a gritty sweep, and a large
            // jump is meant to click.
            //
            // The flag confines the reseed to a cook push, which is what a pitch drag is not:
            // retuneHarmonics() is what a drag calls too, and only
            // applyCookedArraysToActiveNotes() ever sets phasesNeedReseed.
            //
            // It is NOT what keeps a pitch retune click-free, and an earlier version of this
            // comment claimed it was. Measured 2026-09-06 by making the reseed unconditional: with
            // note.phases unchanged the two branches produce BIT-IDENTICAL output, over a fresh
            // note and over one held for four seconds alike. They agree because phaseAccumulator is
            // maintained along the voice's real frequency path, so sin(2*pi*phase + accumulator) is
            // where the recurrence already was. The click-free path below is what prevents the
            // click; this flag decides only WHEN a jump is wanted, and saves the reseed's two sin()
            // calls per harmonic the rest of the time.
            const double phaseRadians = juce::MathConstants<double>::twoPi * note.phases[h] + note.phaseAccumulator[h];
            note.lastSample[h]       = std::sin(phaseRadians);
            note.secondLastSample[h] = std::sin(phaseRadians - angularFrequency);
        }
        else
        {
            // Already running: rebuild only secondLastSample for the new angle and leave
            // lastSample exactly as it is, so the output never jumps. recurrenceCoefficients[h]
            // still holds the OUTGOING angle at this point, which is what makes the recovery
            // below possible at all -- it is overwritten a few lines further down.
            const double cosOld = note.recurrenceCoefficients[h] * 0.5;

            // The outgoing angle's frequency, rebuilt from the two fields retuneHarmonics() has
            // not overwritten yet. This is the same expression that produced the coefficient
            // cosOld was just read back out of, so it names exactly that angle.
            const double oldHarmonicFrequency = note.frequency
                                                     * (note.ratios[h] + offsetFor(h, outgoingOffsetRatio,
                                                                                   note.fundamentalLockedAtLastRetune));

            // sin of the outgoing angle, recovered from its cosine without a trig call. The root
            // gives the magnitude; the sign is the outgoing frequency's, because for
            // |f| < Nyquist the angle lies in (-pi, pi), where sin(theta) and theta always agree
            // in sign. Recovering only the positive root, as this did before, silently negated
            // every negative-frequency harmonic's rebuilt state on every retune.
            //
            // That precondition holds because ParameterConfigs::frequencyOffsetMin is -10000, so
            // no harmonic falls below -10 kHz and none can wrap past -pi at any real sample rate.
            // computeActiveHarmonicCount() does NOT enforce it -- it tests only
            // < sampleRate / 2.0, which every negative number passes -- so the bound comes from
            // the parameter range alone, and widening that range would break this.
            //
            // The max() is no part of the sign reasoning: it only stops floating-point drift from
            // pushing the radicand slightly below zero.
            const double sinOld = std::copysign(std::sqrt(std::max(0.0, 1.0 - cosOld * cosOld)),
                                                oldHarmonicFrequency);
            const double sinNew = std::sin(angularFrequency);

            // x and y are amplitude*sin(phase) and amplitude*cos(phase) -- the harmonic's true
            // current amplitude and phase, solved out of its two state samples and the outgoing
            // angle, since neither is stored anywhere. Rebuilding secondLastSample from them by
            // the angle-sum identity is what makes amplitude survive a retune exactly. Handing
            // the two raw samples to the new coefficient instead preserves amplitude only when
            // the angle is unchanged, and the error compounds over successive retunes -- audible
            // within seconds as wandering harmonic volume.
            const double x = note.lastSample[h];
            const double y = (x * cosOld - note.secondLastSample[h]) / sinOld;

            note.secondLastSample[h] = x * cosNew - y * sinNew;
        }

        note.recurrenceCoefficients[h] = 2.0 * cosNew;
        note.harmonicIsAudible[h] = isAudibleNow;
    }

    note.frequency                   = newFundamentalFrequency;
    note.activeHarmonicCount         = newActiveHarmonicCount;
    note.frequencyOffsetAtLastRetune = (double) frequencyOffset;
    note.fundamentalLockedAtLastRetune = fundamentalLocked;
    note.samplesSinceLastRetune      = 0;

    // Cleared beside the rest of the per-retune bookkeeping rather than at the branch, so the flag
    // and the state it describes cannot get out of step: one push reseeds once, and the next retune
    // -- a pitch drag, say -- finds it already false.
    note.phasesNeedReseed            = false;
}

void OvertoneEngine::retuneNotesWhoseTuningMoved()
{
    for (auto& note : voiceHarmonics)
    {
        const auto& voice = pool.voice(note.voiceIndex);

        if (! voice.isActive || ! note.isStarted)
            continue;

        const double tuned = tunedFrequencyOf(note);

        // Both halves, because the offset is not part of the tuned frequency: it is applied per
        // harmonic as an additive Hz shift, so a change to it moves the sound without moving this
        // number at all.
        const double offset = (double) roundToInt(tuningParams.frequencyOffset.valueFor(note.voiceIndex));

        if (tuned == note.frequency && offset == note.frequencyOffsetAtLastRetune)
            continue;

        retuneHarmonics(note, tuned);
    }
}

void OvertoneEngine::retuneAllActiveNotes()
{
    for (auto& note : voiceHarmonics)
        if (pool.voice(note.voiceIndex).isActive && note.isStarted)
            retuneHarmonics(note, tunedFrequencyOf(note));
}

float OvertoneEngine::wrappedPhaseCycles(const float cycles) noexcept
{
    // The early return is the contract, not an optimisation: std::fmod would return the same value
    // for an input already in range, but only for a value it does not have to touch at all is that
    // guaranteed to be the identical float rather than an equal one.
    if (cycles >= 0.0f && cycles < 1.0f)
        return cycles;

    const float wrapped = std::fmod(cycles, 1.0f);

    // std::fmod keeps the sign of its first argument, so -0.25 comes back as -0.25 rather than as
    // 0.75. A symmetric randomization roll produces negative inputs constantly, so this branch is
    // the ordinary case rather than an edge one.
    return wrapped < 0.0f ? wrapped + 1.0f : wrapped;
}

float OvertoneEngine::rotatedPhaseCycles(const float phaseCycles, const float ratio,
                                         const float rotationCycles) noexcept
{
    // Written as a multiply-then-add rather than through juce::jmap so the zero case is visible: at
    // rotationCycles == 0 the second term is a literal zero and the sum is phaseCycles bit for bit,
    // which wrappedPhaseCycles() then returns untouched by its own early-return contract.
    return wrappedPhaseCycles(phaseCycles + rotationCycles * ratio);
}

float OvertoneEngine::cookedHarmonicVolume(const float drawnVolume, const int harmonicIndex,
                                           const int harmonicCount) noexcept
{
    return harmonicIndex < harmonicCount ? drawnVolume : 0.0f;
}

InsertDepths OvertoneEngine::insertDepthsFrom(const float volumePercent, const float phasePercent,
                                             const float ratioPercent,
                                             const InsertTargets targets,
                                             const bool phaseCycles) noexcept
{
    // Percentages become 0..1 fractions here and nowhere else, exactly as the locked slot's degrees
    // become a cycle fraction in one place. An effect never sees a producer's unit.
    InsertDepths depths;

    depths.volume = targets.volume ? volumePercent / 100.0f : 0.0f;
    depths.phase  = targets.phase  ? phasePercent  / 100.0f : 0.0f;
    depths.ratio  = targets.ratio  ? ratioPercent  / 100.0f : 0.0f;
    depths.phaseCycles = phaseCycles;

    return depths;
}

void OvertoneEngine::cookHarmonicArrays(CookedArrays& arrays,
                                       const std::array<InsertSlot, ParameterConfigs::insertBlockCount>& blocks,
                                       const std::array<int, ParameterConfigs::insertBlockCount>& order,
                                       const float phaseOffsetCycles,
                                       const int harmonicCount,
                                       std::array<std::array<float, Constants::harmonicAmount>, ParameterConfigs::insertBlockCount>* ratiosAtBlock) noexcept
{
    // Walked by POSITION, reading which block sits there. Walking the blocks instead and asking
    // where each one sits would give the same answer only while the list is a permutation, and it
    // is a permutation only because the code that writes it keeps it one.
    for (int position = 0; position < ParameterConfigs::insertBlockCount; ++position)
    {
        const int block = order[position];

        if (block < 0 || block >= ParameterConfigs::insertBlockCount)
            continue;

        const auto& slot = blocks[block];

        if (slot.insert == nullptr)
            continue;

        // Before the zero-depth skip, because a voice's modulation can raise a depth the shared read has at zero.
        if (slot.insert->respondsPerVoice())
        {
            if (ratiosAtBlock != nullptr)
                (*ratiosAtBlock)[(size_t) block] = arrays.ratios;

            continue;
        }

        if (slot.depths.areAllZero())
            continue;

        slot.insert->apply(arrays, slot.depths, slot.params);
    }

    // The locked slot, last. Its two lines are the same arithmetic that ran during the copy before
    // a chain existed, on the same values in the same order, which is what keeps a patch made
    // before any of this rendering bit-identical.
    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        arrays.volumes[h] = cookedHarmonicVolume(arrays.volumes[h], h, harmonicCount);
        arrays.phases[h]  = rotatedPhaseCycles(arrays.phases[h], arrays.ratios[h],
                                               phaseOffsetCycles);
    }
}

double OvertoneEngine::clipped(const double sample, const bool hardOn, const bool softOn) noexcept
{
    // Full scale rather than a configured ceiling: this is the output stage's own bound, and a
    // threshold below it would be a limiter -- a different control with a different name.
    if (hardOn)
        return juce::jlimit(-1.0, 1.0, sample);

    // tanh rather than a polynomial knee, because it is bounded everywhere and needs no branch at a
    // threshold -- the shape IS the curve, with nothing to keep in step above and below it.
    if (softOn)
        return std::tanh(sample);

    return sample;
}

float OvertoneEngine::phaseRollCycles(const float randomUnit, const float randomizePercent) noexcept
{
    // Half a cycle at full depth, so the roll spans the whole cycle and no further. Written as a
    // half-width rather than as a range because that is what makes the symmetry visible: the draw is
    // recentred on zero first, and then scaled.
    const float halfWidth = (randomizePercent / 100.0f) * 0.5f;

    return (randomUnit * 2.0f - 1.0f) * halfWidth;
}

float OvertoneEngine::copyDraw(const float ownerDraw, const int cell, const int copyIndex) noexcept
{
    // SplitMix64's finaliser, so neighbouring copies of one owner land far apart rather than in step.
    auto z = (juce::uint64) juce::roundToInt(ownerDraw * 16777216.0f)
             + 0x9E3779B97F4A7C15ull * (juce::uint64) (cell * Constants::maxUnisonCount + copyIndex + 1);

    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;

    return (float) (z >> 40) / 16777216.0f;
}

bool OvertoneEngine::chainInputsChanged()
{
    ChainInputs current;

    current.phaseDegrees    = basicsParams.phase.valueFor(ModulationRouter::voicelessIndex);
    current.harmonicCount   = basicsParams.count.valueFor(ModulationRouter::voicelessIndex);
    current.randomizePercent = basicsParams.randomize.valueFor(ModulationRouter::voicelessIndex);
    current.volumeVersion   = domainState.getVersion(harmonicVolumeHandle);
    current.phaseVersion    = domainState.getVersion(harmonicPhaseHandle);
    current.ratioVersion    = domainState.getVersion(harmonicRatioHandle);
    current.occupantVersion = domainState.getVersion(chainOccupantHandle);
    current.orderVersion    = domainState.getVersion(chainOrderHandle);
    current.targetEnableVersion = domainState.getVersion(chainTargetEnableHandle);
    current.phaseCyclesVersion = domainState.getVersion(chainPhaseCyclesHandle);
    current.bypassVersion = domainState.getVersion(chainBypassHandle);
    current.optionsVersion = domainState.getVersion(chainOptionsHandle);

    // The five curves, which are an effect's own state rather than the chain's -- but they are read
    // inside the cook, so a curve edit has to trigger one exactly as a depth change does. Without
    // this the editor would move a line and nothing would be heard until some other input changed.
    for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
        current.curveVersions[(size_t) block] = domainState.getVersion(insertCurveHandles[(size_t) block]);

    // Written out flat rather than as a nested array, because the comparison this feeds is a single
    // defaulted operator== over the whole struct and a flat run of floats is what makes that cheap.
    int slot = 0;

    for (int index = 0; index < ParameterConfigs::insertBlockCount; ++index)
    {
        const auto& block = insertBlockParams[index];

        // Left at 0, because each voice reads these for itself and they must never recook.
        if (const auto* live = liveInsertFor(index); live != nullptr && live->respondsPerVoice())
        {
            slot += 3 + ParameterConfigs::insertParamCount;
            continue;
        }

        current.insertValues[slot++] = block.depthVolume.valueFor(ModulationRouter::voicelessIndex);
        current.insertValues[slot++] = block.depthPhase.valueFor(ModulationRouter::voicelessIndex);
        current.insertValues[slot++] = block.depthRatio.valueFor(ModulationRouter::voicelessIndex);

        for (const auto& param : block.params)
            current.insertValues[slot++] = param.valueFor(ModulationRouter::voicelessIndex);
    }

    if (current == lastSeenChainInputs)
        return false;

    lastSeenChainInputs = current;
    return true;
}

void OvertoneEngine::recookArrays()
{
    // Degrees become a cycle fraction exactly once, here, at the parameter boundary. Every phase
    // downstream of this line -- the cooked array, the voice snapshot, the accumulators, the
    // reconstruction -- is a 0..1 fraction, and that is the whole reason the conversion is not
    // repeated anywhere else.
    const float phaseOffset = basicsParams.phase.valueFor(ModulationRouter::voicelessIndex) / 360.0f;
    const int   count       = roundToInt(basicsParams.count.valueFor(ModulationRouter::voicelessIndex));

    // The drawn values, untouched. The locked slot's work used to happen in this loop and now
    // happens at the end of the chain instead, because the inserts run between the two.
    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        cookedVolumes[h] = domainState.get(harmonicVolumeHandle, h);
        cookedPhases[h]  = domainState.get(harmonicPhaseHandle, h);
        cookedRatios[h]  = domainState.get(harmonicRatioHandle, h);
    }

    cookedOnsetCycles.fill(0.0f);

    CookedArrays arrays { cookedVolumes, cookedPhases, cookedRatios, cookedOnsetCycles };

    cookedBlocks = readInsertBlocks();

    const auto order = readChainOrder();

    cookHarmonicArrays(arrays, cookedBlocks, order, phaseOffset, count, &ratiosAtBlock);

    voiceBlockCount = 0;

    for (const int block : order)
        if (block >= 0 && block < ParameterConfigs::insertBlockCount)
            if (const auto* insert = cookedBlocks[(size_t) block].insert; insert != nullptr && insert->respondsPerVoice())
                voiceBlocks[(size_t) voiceBlockCount++] = block;

    cookedHarmonicCount = 0;

    for (int h = Constants::harmonicAmount; h > 0 && cookedHarmonicCount == 0; --h)
        if (! juce::exactlyEqual(cookedVolumes[(size_t) h - 1], 0.0f))
            cookedHarmonicCount = h;

    ++cookGeneration;
}

const HarmonicInsert* OvertoneEngine::liveInsertFor(const int block) const noexcept
{
    const int occupant = roundToInt(domainState.get(chainOccupantHandle, block));

    if (! HarmonicInsertTypeInfo::isInLibrary(occupant) || domainState.get(chainBypassHandle, block) >= 0.5f)
        return nullptr;

    // The occupant counts from one because zero means empty, where the instance array counts from
    // zero because it holds only real effects.
    return insertInstances[block][occupant - 1].get();
}

std::array<InsertSlot, ParameterConfigs::insertBlockCount> OvertoneEngine::readInsertBlocks() const noexcept
{
    std::array<InsertSlot, ParameterConfigs::insertBlockCount> blocks {};

    for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
    {
        const auto& pointers = insertBlockParams[block];

        blocks[block].insert = liveInsertFor(block);

        const auto targets = readTargets(block);

        blocks[block].depths = insertDepthsFrom(pointers.depthVolume.valueFor(ModulationRouter::voicelessIndex),
                                                pointers.depthPhase.valueFor(ModulationRouter::voicelessIndex),
                                                pointers.depthRatio.valueFor(ModulationRouter::voicelessIndex),
                                                targets,
                                                domainState.get(chainPhaseCyclesHandle, block) >= 0.5f);

        for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
            blocks[block].params.values[index]
                = pointers.params[index].valueFor(ModulationRouter::voicelessIndex);

        for (int lane = 0; lane < insertOptionCount; ++lane)
            blocks[block].params.options[(size_t) lane] = roundToInt(domainState.get(chainOptionsHandle, block, lane));
    }

    return blocks;
}

InsertTargets OvertoneEngine::readTargets(const int block) const noexcept
{
    // Read as booleans the way every other Bool entry is, with a > 0.5 test rather than an
    // equality against 1.0 -- the storage is float and nothing rounds on write.
    InsertTargets targets;

    targets.volume = domainState.get(chainTargetEnableHandle, block, DomainStateConfigs::chainTargetVolumeLane) >= 0.5f;
    targets.phase  = domainState.get(chainTargetEnableHandle, block, DomainStateConfigs::chainTargetPhaseLane)  >= 0.5f;
    targets.ratio  = domainState.get(chainTargetEnableHandle, block, DomainStateConfigs::chainTargetRatioLane)  >= 0.5f;

    return targets;
}

std::array<int, ParameterConfigs::insertBlockCount> OvertoneEngine::readChainOrder() const noexcept
{
    std::array<int, ParameterConfigs::insertBlockCount> order {};

    for (int position = 0; position < ParameterConfigs::insertBlockCount; ++position)
        order[position] = roundToInt(domainState.get(chainOrderHandle, position));

    return order;
}

void OvertoneEngine::applyCookedArraysToActiveNotes()
{
    for (auto& note : voiceHarmonics)
    {
        const auto& voice = pool.voice(note.voiceIndex);

        if (! voice.isActive || ! note.isStarted)
            continue;

        // Re-derived rather than reused, which is what makes the randomize depth a live control:
        // the DRAW is what belongs to this voice, and the roll is only that draw at whatever depth
        // the knob currently reads.
        note.phaseRoll = phaseRollCycles(note.randomUnit,
                                         basicsParams.randomize.valueFor(ModulationRouter::voicelessIndex));

        for (int h = 0; h < Constants::harmonicAmount; ++h)
        {
            note.volumes[h] = cookedVolumes[h];
            note.phases[h]  = rotatedPhaseCycles(cookedPhases[h], cookedRatios[h], note.phaseRoll);
            note.ratios[h]  = cookedRatios[h];
        }

        refreshVoiceResponse(note);

        // The one place this is set, and the reason retuneHarmonics() can afford to honour it: a
        // pitch drag calls that function too, and reseeding on every retune is exactly the click the
        // running-harmonic branch exists to prevent.
        note.phasesNeedReseed = true;

        // The ratios may have moved, so the coefficients have to be rebuilt even though the
        // fundamental has not. Passing the note's current frequency back in is what says "nothing
        // about the pitch changed, only what sits on top of it".
        retuneHarmonics(note, tunedFrequencyOf(note));
    }
}

bool OvertoneEngine::refreshVoiceResponse(VoiceHarmonics& note) noexcept
{
    if (voiceBlockCount == 0)
        return false;

    const double fundamental = tunedFrequencyOf(note);
    const double offset = (double) roundToInt(tuningParams.frequencyOffset.valueFor(note.voiceIndex));

    bool stale = note.responseGeneration != cookGeneration
                     || ! juce::exactlyEqual(note.responseFrequency, fundamental)
                     || ! juce::exactlyEqual(note.responseOffset, offset);

    for (int index = 0; index < voiceBlockCount; ++index)
    {
        const int block = voiceBlocks[(size_t) index];
        const auto& pointers = insertBlockParams[block];

        std::array<float, 3 + ParameterConfigs::insertParamCount> reads;

        reads[0] = pointers.depthVolume.valueFor(note.voiceIndex);
        reads[1] = pointers.depthPhase.valueFor(note.voiceIndex);
        reads[2] = pointers.depthRatio.valueFor(note.voiceIndex);

        for (int parameter = 0; parameter < ParameterConfigs::insertParamCount; ++parameter)
            reads[(size_t) parameter + 3] = pointers.params[parameter].valueFor(note.voiceIndex);

        if (reads != note.responseInputs[(size_t) block])
        {
            note.responseInputs[(size_t) block] = reads;
            stale = true;
        }
    }

    if (! stale)
        return false;

    note.responseGeneration = cookGeneration;
    note.responseFrequency = fundamental;
    note.responseOffset = offset;

    const auto previousPhases = note.responsePhases;

    note.responseGains.fill(1.0f);
    note.responsePhases.fill(0.0f);
    note.responseOnsets.fill(0.0f);

    VoiceResponse response { note.responseGains, note.responsePhases, note.responseOnsets };

    const bool fundamentalLocked = locksFundamentalToScale();
    const double offsetRatio = offsetAsRatio(offset, fundamental);
    const double pitch = fundamental > 0.0 ? 69.0 + 12.0 * std::log2(fundamental / 440.0) : 60.0;

    const VoiceResponseInput input { responseHz, cookedHarmonicCount, sampleRate, pitch };

    for (int index = 0; index < voiceBlockCount; ++index)
    {
        const int block = voiceBlocks[(size_t) index];
        const auto& reads = note.responseInputs[(size_t) block];
        const auto& slot = cookedBlocks[(size_t) block];

        const auto depths = insertDepthsFrom(reads[0], reads[1], reads[2], readTargets(block), slot.depths.phaseCycles);

        if (depths.areAllZero())
            continue;

        for (int h = 0; h < cookedHarmonicCount; ++h)
        {
            const double hz = fundamental * (ratiosAtBlock[(size_t) block][(size_t) h] + offsetFor(h, offsetRatio, fundamentalLocked));

            responseHz[(size_t) h] = ! juce::exactlyEqual(cookedVolumes[(size_t) h], 0.0f) && hz > 0.0 && isBelowNyquist(hz, sampleRate) ? hz : 0.0;
        }

        InsertParams params = slot.params;

        for (int parameter = 0; parameter < ParameterConfigs::insertParamCount; ++parameter)
            params.values[(size_t) parameter] = reads[(size_t) parameter + 3];

        slot.insert->applyToVoice(input, depths, params, response);
    }

    for (int h = 0; h < cookedHarmonicCount; ++h)
    {
        note.volumes[(size_t) h] = cookedVolumes[(size_t) h] * note.responseGains[(size_t) h];
        note.phases[(size_t) h]  = rotatedPhaseCycles(cookedPhases[(size_t) h], cookedRatios[(size_t) h],
                                                      note.phaseRoll)
                                       + note.responsePhases[(size_t) h];
    }

    return previousPhases != note.responsePhases;
}

void OvertoneEngine::beginBlock()
{
    copiesRefusedThisBlock = 0;

    // Once per block, and deliberately NOT once per segment the way the tuning check is. The
    // cook touches 3 x Constants::harmonicAmount values and its push retunes every sounding voice,
    // which is far too much to consider at sample rate -- and it would buy nothing, because every
    // input to it is either a host parameter (capped at block granularity by the VST3 wrapper
    // anyway) or a domain-state entry written from the message thread.
    //
    // Before the sample loop, not after: a note-on dispatched inside it reads the cooked
    // arrays, so cooking afterwards would start every note of this block from the previous one's
    // chain.
    if (chainInputsChanged())
    {
        recookArrays();
        applyCookedArraysToActiveNotes();
    }
}

void OvertoneEngine::beginSegment()
{
    retuneNotesWhoseTuningMoved();

    if (voiceBlockCount == 0)
        return;

    for (auto& note : voiceHarmonics)
    {
        if (! pool.voice(note.voiceIndex).isActive || ! note.isStarted)
            continue;

        if (refreshVoiceResponse(note))
        {
            note.phasesNeedReseed = true;
            retuneHarmonics(note, note.frequency);
        }
    }
}

void OvertoneEngine::moveVoice(const int voice)
{
    if (voiceHarmonics[(size_t) voice].isStarted)
        retuneHarmonics(voiceHarmonics[(size_t) voice], computeTunedFrequency(pool.voice(voice).pitch, voice));

    for (int slot = baseVoiceCount; slot < (int) voiceHarmonics.size(); ++slot)
        if (auto& note = voiceHarmonics[(size_t) slot]; note.isStarted && note.voiceIndex == voice)
            retuneHarmonics(note, tunedFrequencyOf(note));
}

bool OvertoneEngine::startCopy(const int voice, const int cell, const int copyIndex, const double detuneSemitones)
{
    if (freeCopies.empty())
    {
        ++copiesRefusedThisBlock;
        return false;
    }

    const int slot = freeCopies.back();
    freeCopies.pop_back();

    auto& note = voiceHarmonics[(size_t) slot];

    note = VoiceHarmonics{};
    note.voiceIndex = voice;
    note.isStarted = true;
    note.unisonDetuneSemitones = detuneSemitones;
    note.copyTableIndex = copyTableIndexOf(voice, cell, copyIndex);

    // Hashed from the owner's draw, so a copy adds no draw and a patch's later notes keep theirs.
    note.randomUnit = copyDraw(voiceHarmonics[(size_t) voice].randomUnit, cell, copyIndex);

    copySlots[(size_t) note.copyTableIndex] = slot;
    initialiseNote(note);

    return true;
}

void OvertoneEngine::releaseCopies(const int voice)
{
    for (int slot = baseVoiceCount; slot < (int) voiceHarmonics.size(); ++slot)
    {
        auto& note = voiceHarmonics[(size_t) slot];

        if (! note.isStarted || note.voiceIndex != voice)
            continue;

        copySlots[(size_t) note.copyTableIndex] = -1;
        note.isStarted = false;
        freeCopies.push_back(slot);
    }
}

bool OvertoneEngine::renderCopy(const int voice, const int cell, const int copyIndex, const float* envelopeGains,
                                const double* phaseOffset, double* output, const int numSamples)
{
    const int slot = copySlots[(size_t) copyTableIndexOf(voice, cell, copyIndex)];

    if (slot < 0)
        return false;

    renderNote(voiceHarmonics[(size_t) slot], envelopeGains, phaseOffset, output, numSamples, 0);

    return true;
}

void OvertoneEngine::publishTap(const float* samples, const int numSamples)
{
    // Pushed from this generator's own render, rather than from the processor's
    // buffer at a later stage. Today those are the same samples, because the generator is the
    // plugin's output -- they stop being the same the moment the mixer matrix exists, and a tap fed
    // from further downstream would silently start measuring something else. Reading it here keeps
    // "this is the generator's output" true by construction rather than by coincidence.
    const float* const channels[] { samples };
    outputTap.push(channels, 1, numSamples);
}

void OvertoneEngine::startVoice(const int voice, const float velocity)
{
    juce::ignoreUnused(velocity);

    auto& note = voiceHarmonics[(size_t) voice];

    note = VoiceHarmonics{};
    note.voiceIndex = voice;
    note.isStarted = true;

    // Three separate claims, which an earlier version of this comment ran together as one.
    //
    // One DRAW per note: per-harmonic draws would scramble the spectrum rather than rotate the
    // waveform, which fights the harmonic editor instead of complementing it -- that is a separate
    // effect's job, not this control's. Still rejected, and still for that reason.
    //
    // The draw is KEPT, not just its scaled roll, so the depth can be re-derived later and reach a
    // note that is already sounding.
    //
    // And it is applied SCALED BY EACH HARMONIC'S RATIO, not added equally. Adding it equally is
    // what fails to rotate the waveform: it advances the fundamental by the whole roll and
    // progressively less of every partial above it.
    note.randomUnit = harmonicRandom.nextFloat();
    initialiseNote(note);
}

void OvertoneEngine::initialiseNote(VoiceHarmonics& note)
{
    note.phaseRoll  = phaseRollCycles(note.randomUnit,
                                      basicsParams.randomize.valueFor(ModulationRouter::voicelessIndex));

    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        // The cooked arrays rather than the harmonic arrays: everything shared by every voice has
        // already been applied, and what is left for this loop is the one thing that cannot be
        // shared, because it is different for every note by definition.
        note.volumes[h] = cookedVolumes[h];
        note.phases[h]  = rotatedPhaseCycles(cookedPhases[h], cookedRatios[h], note.phaseRoll);
        note.ratios[h]  = cookedRatios[h];
    }

    refreshVoiceResponse(note);

    const double fundamental = tunedFrequencyOf(note);

    // At note start only: a cook reaching a sounding voice moves its phases but never restarts its onsets.
    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        note.onsetSamplesRemaining[h] = onsetSamplesFor(cookedOnsetCycles[h] + note.responseOnsets[h], fundamental * cookedRatios[h], sampleRate);
        note.onsetPending = note.onsetPending || note.onsetSamplesRemaining[h] > 0;
    }

    retuneHarmonics(note, fundamental);
}

int OvertoneEngine::onsetSamplesFor(const float onsetCycles, const double harmonicFrequency,
                                    const double sampleRate) noexcept
{
    if (onsetCycles <= 0.0f || harmonicFrequency <= 0.0)
        return 0;

    return (int) std::lround((double) onsetCycles / harmonicFrequency * sampleRate);
}

void OvertoneEngine::renderVoice(const int voice, const float* envelopeGains, double* output, const int numSamples)
{
    renderVoice(voice, envelopeGains, nullptr, output, numSamples);
}

void OvertoneEngine::renderVoice(const int voice, const float* envelopeGains, const double* phaseOffset, double* output,
                                 const int numSamples, const int samplesBehind)
{
    auto& note = voiceHarmonics[(size_t) voice];

    if (! note.isStarted)
    {
        std::fill(output, output + numSamples, 0.0);
        return;
    }

    renderNote(note, envelopeGains, phaseOffset, output, numSamples, samplesBehind);
}

void OvertoneEngine::renderNote(VoiceHarmonics& note, const float* envelopeGains, const double* phaseOffset, double* output,
                                const int numSamples, const int samplesBehind)
{
    if (phaseOffset != nullptr)
    {
        renderModulatedHarmonics(note, phaseOffset, output, numSamples, samplesBehind);
        note.modulatedLastSegment = true;
    }
    else
    {
        // The recurrence stood still meanwhile, while the accumulators kept the voice's whole path.
        if (note.modulatedLastSegment)
        {
            note.phasesNeedReseed = true;
            retuneHarmonics(note, note.frequency);
            note.modulatedLastSegment = false;
        }

        renderVoiceHarmonics(note, output, numSamples);
    }

    // ==== THE PER-VOICE GAIN POINT ====
    // The anchor amplitude envelope applies here, per voice, because this IS the oscillator's
    // output stage -- not as a stand-in for somewhere else. An earlier note here said the
    // envelope was "meant to reach the signal through the modulation router, targeting mixer
    // output"; that destination was reversed once the output module was designed, and the gain
    // stays per-voice where it already lived.
    //
    // What is still provisional is the WIRING, not the position: the envelope is hardwired
    // rather than reaching this point through a router connection. That is the only part left
    // to replace, and replacing it changes nothing about where the multiplication happens.
    //
    // The output level is applied HERE rather than to the sum, and that is the expiry of the
    // per-oscillator-scalar shortcut arriving rather than a change of mind: the equivalence it
    // relied on -- Sum(x_i) * v == Sum(x_i * v) -- only holds while v is the same for every
    // voice, and a per-voice modulator is exactly what makes it different.
    //
    // Converted through a one-entry cache per voice, because decibelsToGain is a std::pow and the
    // value it converts moves at most once per modulation chunk.
    const float volumeDb = outputVolume.valueFor(note.voiceIndex);

    if (volumeDb != note.volumeDbAtLastConversion)
    {
        note.volumeDbAtLastConversion = volumeDb;
        note.volumeGain = juce::Decibels::decibelsToGain(volumeDb, ParameterConfigs::oscVolumeMinDb);
    }

    // One multiply skipped rather than a second path: off the toggle, the voice holds level and the
    // anchor only decides when it ends.
    const bool followsAnchor = outputAmpEnv.valueFor(ModulationRouter::voicelessIndex) >= 0.5f;

    for (int s = 0; s < numSamples; ++s)
        output[s] = output[s] * (followsAnchor ? (double) envelopeGains[s] : 1.0) * (double) note.volumeGain;
    // ==== END PER-VOICE GAIN POINT ====

    if (samplesBehind == 0)
        note.samplesSinceLastRetune += (std::uint64_t) numSamples;
}

void OvertoneEngine::renderModulatedHarmonics(VoiceHarmonics& note, const double* phaseOffset, double* output,
                                              const int numSamples, const int samplesBehind)
{
    const double offsetRatio = offsetAsRatio(note.frequencyOffsetAtLastRetune, note.frequency);

    const double elapsed = (double) note.samplesSinceLastRetune + 1.0 - (double) samplesBehind;
    constexpr double cyclesPerRadian = 1.0 / juce::MathConstants<double>::twoPi;

    bool stillPending = false;

    // The kernel adds ratio * offset to every harmonic, so a harmonic steps by its own increment plus
    // ratio times the offset's step, and aliases on every sample where that passes Nyquist. A harmonic
    // is weighed by how many samples do, not by the largest step: the largest step of a bright square
    // is one sample at each edge, and fading by it silenced the whole note between the edges.
    jassert(numSamples > 0 && numSamples <= Constants::modulationChunkSamples);

    if (! note.modulatedLastSegment)
        note.lastPhaseOffset = phaseOffset[0];

    // Sorted, with running sums, so a harmonic's share of passing samples is two searches rather than a pass.
    auto* const steps = modulatedSteps.data();

    for (int s = 0; s < numSamples; ++s)
        steps[s] = std::abs(phaseOffset[s] - (s == 0 ? note.lastPhaseOffset : phaseOffset[s - 1]));

    std::sort(steps, steps + numSamples);

    for (int s = 0; s < numSamples; ++s)
        modulatedStepSums[(size_t) s + 1] = modulatedStepSums[(size_t) s] + steps[s];

    const double smallestStep = steps[0], largestStep = steps[numSamples - 1];

    note.lastPhaseOffset = phaseOffset[numSamples - 1];

    // A note entering the modulated path takes its gains as measured, since the last ones are stale.
    const double glide = note.modulatedLastSegment ? bandLimitGlides[(size_t) numSamples] : 1.0;

    for (int h = 0; h < note.activeHarmonicCount; ++h)
    {
        const bool waiting = note.onsetSamplesRemaining[h] > 0;
        const double increment = note.frequency * (note.ratios[h] + offsetFor(h, offsetRatio, note.fundamentalLockedAtLastRetune)) / sampleRate;

        // The fade never starts below the harmonic's own frequency, so a harmonic just under Nyquist
        // keeps its full volume while the offset stands still.
        const double room = nyquistCycles - std::abs(increment);
        const double headroom = juce::jlimit(1.0e-9, bandLimitFadeCycles, room);
        const double ratio = std::abs((double) note.ratios[h]);
        double passing = 1.0;

        // Only a harmonic whose limit falls between the segment's smallest and largest step needs counting;
        // one that every sample passes or every sample pushes past stays at 1 or 0.
        if (ratio * smallestStep >= room)
        {
            passing = 0.0;
        }
        else if (ratio * largestStep > room - headroom)
        {
            // Steps up to `full` pass whole, steps from `none` on not at all, and those between fade linearly.
            const int full = (int) (std::upper_bound(steps, steps + numSamples, (room - headroom) / ratio) - steps);
            const int none = (int) (std::lower_bound(steps, steps + numSamples, room / ratio) - steps);
            const double between = (double) (none - full) * room
                                   - ratio * (modulatedStepSums[(size_t) none] - modulatedStepSums[(size_t) full]);

            passing = ((double) full + between / headroom) / (double) numSamples;
        }

        auto& bandLimit = note.bandLimitGains[(size_t) h];
        bandLimit += (float) (((double) passing - (double) bandLimit) * glide);

        note.gatedVolumes[h] = waiting || ! note.harmonicIsAudible[h] ? 0.0f : note.volumes[h] * bandLimit;
        modulatedIncrements[h] = increment;
        modulatedPhases[h] = (double) note.phases[h] + note.phaseAccumulator[h] * cyclesPerRadian + increment * elapsed;

        note.onsetSamplesRemaining[h] = juce::jmax(0, note.onsetSamplesRemaining[h] - numSamples);
        stillPending = stillPending || note.onsetSamplesRemaining[h] > 0;
    }

    note.onsetPending = stillPending;

    modulatedKernel(note.gatedVolumes.data(), note.ratios.data(), modulatedIncrements.data(), modulatedPhases.data(),
                    note.activeHarmonicCount, phaseOffset, output, numSamples);
}

void OvertoneEngine::applyOutputStage(double* output, const int numSamples) const noexcept
{
    // All four read VOICELESSLY, because all are oscillator-level gestures: rhythmically gating the
    // whole oscillator is the wanted effect, where gating one note of a chord is not. Applied per voice
    // because the matrix is per voice, so a clip now bends each note on its own. Compared against a
    // midpoint rather than to != 0, since the router resolves a Bool target
    // onto a step and "past half" is the reading that stays meaningful either way.
    //
    // Muted AFTER the voice's envelope stepped, never instead of it, so unmuting resumes what is
    // actually playing rather than a snapshot frozen at the moment mute engaged.
    if (outputMute.valueFor(ModulationRouter::voicelessIndex) >= 0.5f)
    {
        std::fill(output, output + numSamples, 0.0);
        return;
    }

    const double sign = outputPolarity.valueFor(ModulationRouter::voicelessIndex) >= 0.5f ? -1.0 : 1.0;
    const bool hardOn = outputHardClip.valueFor(ModulationRouter::voicelessIndex) >= 0.5f;
    const bool softOn = outputSoftClip.valueFor(ModulationRouter::voicelessIndex) >= 0.5f;

    // After polarity rather than before it: both curves are symmetric, so the order cannot change
    // the sound -- it is written this way round because the clip is the output stage's LAST word,
    // and a reader asking what leaves the oscillator should find it on the line that leaves.
    for (int s = 0; s < numSamples; ++s)
        output[s] = clipped(output[s] * sign, hardOn, softOn);
}

void OvertoneEngine::renderVoiceHarmonics(VoiceHarmonics& note, double* output, int numSamples) const noexcept
{
    if (! note.onsetPending)
    {
        harmonicKernel(note.recurrenceCoefficients.data(), note.lastSample.data(), note.secondLastSample.data(),
                       note.volumes.data(), note.activeHarmonicCount, output, numSamples);
        return;
    }

    // The oscillator keeps running while a harmonic is silent, so it enters at the phase it would have
    // had all along; the onset is honoured per segment, at most one modulation chunk late.
    bool stillPending = false;

    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        const bool waiting = note.onsetSamplesRemaining[h] > 0;

        note.gatedVolumes[h] = waiting ? 0.0f : note.volumes[h];
        note.onsetSamplesRemaining[h] = juce::jmax(0, note.onsetSamplesRemaining[h] - numSamples);
        stillPending = stillPending || note.onsetSamplesRemaining[h] > 0;
    }

    harmonicKernel(note.recurrenceCoefficients.data(), note.lastSample.data(), note.secondLastSample.data(),
                   note.gatedVolumes.data(), note.activeHarmonicCount, output, numSamples);

    note.onsetPending = stillPending;
}