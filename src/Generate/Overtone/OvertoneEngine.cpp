/*
  ==============================================================================

    OvertoneEngine.cpp
    Created: 1 Nov 2025 4:22:24pm
    Author:  Projektor

  ==============================================================================
*/

#include "OvertoneEngine.h"

#include "Core/Parameters/DomainStateConfigs.h"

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

OvertoneEngine::OvertoneEngine(ParameterRegistry& registryReference,
                               DomainStateRegistry& domainStateReference,
                               ModulationRouter& routerReference)
    : registry(registryReference), domainState(domainStateReference), router(routerReference)
{
    // Through the router rather than straight off the registry, which is what makes every one of
    // these modulatable. The read is resolved once here and held forever: each carries pointers that
    // are fixed for the router's life, so nothing is re-resolved when an assignment appears.
    tuningParams.octave          = router.readFor(ModTarget::Osc1_Octave);
    tuningParams.semitone        = router.readFor(ModTarget::Osc1_Semitone);
    tuningParams.cent            = router.readFor(ModTarget::Osc1_Cent);
    tuningParams.coarsePitch     = router.readFor(ModTarget::Osc1_CoarsePitch);
    tuningParams.frequencyOffset = router.readFor(ModTarget::Osc1_FrequencyOffset);

    ampEnvParams.attack         = registry.getRawParameterPointer(ParameterConfigs::ampEnvAttackID);
    ampEnvParams.hold           = registry.getRawParameterPointer(ParameterConfigs::ampEnvHoldID);
    ampEnvParams.decay          = registry.getRawParameterPointer(ParameterConfigs::ampEnvDecayID);
    ampEnvParams.sustain        = registry.getRawParameterPointer(ParameterConfigs::ampEnvSustainID);
    ampEnvParams.release        = registry.getRawParameterPointer(ParameterConfigs::ampEnvReleaseID);
    ampEnvParams.attackTension  = registry.getRawParameterPointer(ParameterConfigs::ampEnvAttackTensionID);
    ampEnvParams.decayTension   = registry.getRawParameterPointer(ParameterConfigs::ampEnvDecayTensionID);
    ampEnvParams.releaseTension = registry.getRawParameterPointer(ParameterConfigs::ampEnvReleaseTensionID);

    outputVolume   = router.readFor(ModTarget::Osc1_OutputVolume);
    outputMute     = router.readFor(ModTarget::Osc1_OutputMute);
    outputPolarity = router.readFor(ModTarget::Osc1_OutputPolarity);
    outputHardClip = router.readFor(ModTarget::Osc1_OutputHardClip);
    outputSoftClip = router.readFor(ModTarget::Osc1_OutputSoftClip);

    basicsParams.phase     = router.readFor(ModTarget::Osc1_HarmonicPhase);
    basicsParams.randomize = router.readFor(ModTarget::Osc1_HarmonicRandomize);
    basicsParams.count     = router.readFor(ModTarget::Osc1_HarmonicCount);

    // The one place this engine touches a string on the domain-state side. resolve() hashes and
    // compares one, which belongs at construction rather than on any path a block reaches.
    harmonicVolumeHandle = domainState.resolve(DomainStateConfigs::harmonicVolumeID);
    harmonicPhaseHandle = domainState.resolve(DomainStateConfigs::harmonicPhaseID);
    harmonicRatioHandle = domainState.resolve(DomainStateConfigs::harmonicRatioID);
    scaleKeyHandle = domainState.resolve(DomainStateConfigs::oscScaleKeyID);
    scaleTypeHandle = domainState.resolve(DomainStateConfigs::oscScaleTypeID);
    scaleModeHandle = domainState.resolve(DomainStateConfigs::oscScaleModeID);
    scaleCoarseHandle = domainState.resolve(DomainStateConfigs::oscScaleCoarseID);
    scaleFreqOffsetHandle = domainState.resolve(DomainStateConfigs::oscScaleFreqOffsetID);
    pitchBendValue = registry.getRawParameterPointer(ParameterConfigs::pitchBendID);
    bendUpHandle = domainState.resolve(DomainStateConfigs::keyboardBendUpID);
    bendDownHandle = domainState.resolve(DomainStateConfigs::keyboardBendDownID);
    voiceCountHandle = domainState.resolve(DomainStateConfigs::voiceCountID);
    legatoHandle = domainState.resolve(DomainStateConfigs::legatoID);
    glideTimeValue = registry.getRawParameterPointer(ParameterConfigs::glideTimeID);
    glideOverlapHandle = domainState.resolve(DomainStateConfigs::glideOverlapID);
    glideScaledHandle = domainState.resolve(DomainStateConfigs::glideScaledID);
    chainOccupantHandle = domainState.resolve(DomainStateConfigs::chainOccupantID);
    chainOrderHandle = domainState.resolve(DomainStateConfigs::chainOrderID);
    chainTargetEnableHandle = domainState.resolve(DomainStateConfigs::chainTargetEnableID);
    chainPhaseCyclesHandle = domainState.resolve(DomainStateConfigs::chainPhaseCyclesID);

    for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
        insertCurveHandles[(size_t) block] = domainState.resolve(DomainStateConfigs::insertCurveID(block));

    // The five blocks' forty parameters, cached the same way every other parameter here is. Built
    // from the ID functions rather than from forty named constants, which is also how they were
    // declared -- one loop cannot paste the wrong ID beside the wrong slot.
    for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
    {
        auto& pointers = insertBlockParams[block];

        pointers.depthVolume = router.readFor(ModulationTargets::insertDepthVolumeTarget(block));
        pointers.depthPhase  = router.readFor(ModulationTargets::insertDepthPhaseTarget(block));
        pointers.depthRatio  = router.readFor(ModulationTargets::insertDepthRatioTarget(block));

        for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
            pointers.params[index] = router.readFor(ModulationTargets::insertParamTarget(block, index));

        // Every effect this engine could ever run, constructed once, here. The audio thread then
        // only ever SELECTS one, so placing or removing an effect never constructs, destroys or
        // transfers ownership of anything while the cook might be running. The block index goes in
        // because an effect with per-block domain state resolves its own entry here, on the message
        // thread, where resolve()'s string hash is free.
        for (int type = 1; type <= HarmonicInsertTypeInfo::libraryCount; ++type)
            insertInstances[block][type - 1]
                = HarmonicInsertTypeInfo::create((HarmonicInsertTypeInfo::Type) type, domainState, block);
    }

    jassert(chainOccupantHandle.isValid() && chainOrderHandle.isValid()
            && chainTargetEnableHandle.isValid() && chainPhaseCyclesHandle.isValid());
    jassert(scaleKeyHandle.isValid() && scaleTypeHandle.isValid()
                && scaleModeHandle.isValid() && scaleCoarseHandle.isValid()
                && scaleFreqOffsetHandle.isValid());
    jassert(harmonicVolumeHandle.isValid() && harmonicPhaseHandle.isValid()
            && harmonicRatioHandle.isValid());

    jassert(ampEnvParams.attack != nullptr && ampEnvParams.hold != nullptr
            && ampEnvParams.decay != nullptr && ampEnvParams.sustain != nullptr
            && ampEnvParams.release != nullptr && ampEnvParams.attackTension != nullptr
            && ampEnvParams.decayTension != nullptr && ampEnvParams.releaseTension != nullptr);
}

void OvertoneEngine::prepareToPlay(double sampleRate, int /*samplesPerBlock*/, int maxNotes)
{
    this->sampleRate = sampleRate;
    harmonicKernel = HarmonicKernels::select().render;
    activeNotes.assign(maxNotes, ActiveNote{});
    heldKeySequence.fill(0);
    lastStartedVoice = -1;

    // Zero rather than a full chunk, so the first sample of the first block advances the router
    // before anything reads it -- a render whose first chunk had never been resolved would start
    // every modulated value at its seed rather than at its modulated value.
    samplesUntilNextChunk = 0;

    for (int voice = 0; voice < (int) activeNotes.size(); ++voice)
        activeNotes[(size_t) voice].voiceIndex = voice;

    // Every envelope needs the rate too. A default-constructed AhdsrEnvelope assumes 44100, so
    // skipping this would silently render every stage at the wrong length on any other rate --
    // wrong by exactly the ratio between them, which is subtle enough to pass for a design choice.
    for (auto& note : activeNotes)
        note.envelope.prepare(sampleRate);

    // One channel, because the engine is mono by construction -- renderSegment() produces one value
    // per sample that processBlock() duplicates across the buffer, so storing more would store the same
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

void OvertoneEngine::clear()
{
    for (auto& note : activeNotes)
    {
        note = ActiveNote{};
        note.envelope.prepare(sampleRate);
    }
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

double OvertoneEngine::glideRatePerSample(double fromPitch, double toPitch, float glideMs, bool scaled,
                                          double sampleRate) noexcept
{
    const double distance = std::abs(toPitch - fromPitch);

    if (glideMs <= 0.0f || distance == 0.0)
        return 0.0;

    const double timeMs = scaled ? glideMs * distance / Constants::semitonesPerOctave : (double) glideMs;
    return distance / (timeMs * sampleRate / 1000.0);
}

double OvertoneEngine::advanceGlide(double pitch, double target, double rate, int samples) noexcept
{
    const double step = rate * samples;

    if (rate <= 0.0 || std::abs(target - pitch) <= step)
        return target;

    return pitch < target ? pitch + step : pitch - step;
}

double OvertoneEngine::bendSemitones(float bend, int upRange, int downRange) noexcept
{
    return bend >= 0.0f ? (double) bend * upRange : (double) bend * downRange;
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
                                  + currentBendSemitones;
    const double frequencyRatio = std::pow(2.0, totalSemitones / Constants::semitonesPerOctave);

    return baseFrequency * frequencyRatio;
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
        ActiveNote does. That is a new failure mode rather than a defensive habit: the additive form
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

int OvertoneEngine::computeActiveHarmonicCount(const ActiveNote& note, double fundamentalFrequency,
                                               const bool fundamentalLocked) const
{
    const int frequencyOffset = roundToInt(tuningParams.frequencyOffset.valueFor(note.voiceIndex));

    return audibleHarmonicCount(note.ratios, fundamentalFrequency,
                                offsetAsRatio(frequencyOffset, fundamentalFrequency),
                                fundamentalLocked, sampleRate);
}

void OvertoneEngine::retuneHarmonics(ActiveNote& note, double newFundamentalFrequency)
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
    for (auto& note : activeNotes)
    {
        if (! note.isActive)
            continue;

        const double tuned = computeTunedFrequency(note.pitch, note.voiceIndex);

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
    for (auto& note : activeNotes)
        if (note.isActive)
            retuneHarmonics(note, computeTunedFrequency(note.pitch, note.voiceIndex));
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
                                       const int harmonicCount) noexcept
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

        if (slot.insert == nullptr || slot.depths.areAllZero())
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

    // The five curves, which are an effect's own state rather than the chain's -- but they are read
    // inside the cook, so a curve edit has to trigger one exactly as a depth change does. Without
    // this the editor would move a line and nothing would be heard until some other input changed.
    for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
        current.curveVersions[(size_t) block] = domainState.getVersion(insertCurveHandles[(size_t) block]);

    // Written out flat rather than as a nested array, because the comparison this feeds is a single
    // defaulted operator== over the whole struct and a flat run of floats is what makes that cheap.
    int slot = 0;

    for (const auto& block : insertBlockParams)
    {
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

    cookHarmonicArrays(arrays, readInsertBlocks(), readChainOrder(), phaseOffset, count);
}

const HarmonicInsert* OvertoneEngine::liveInsertFor(const int block) const noexcept
{
    const int occupant = roundToInt(domainState.get(chainOccupantHandle, block));

    if (! HarmonicInsertTypeInfo::isInLibrary(occupant))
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

        // Read as booleans the way every other Bool entry is, with a > 0.5 test rather than an
        // equality against 1.0 -- the storage is float and nothing rounds on write.
        InsertTargets targets;

        targets.volume = domainState.get(chainTargetEnableHandle, block, DomainStateConfigs::chainTargetVolumeLane) >= 0.5f;
        targets.phase  = domainState.get(chainTargetEnableHandle, block, DomainStateConfigs::chainTargetPhaseLane)  >= 0.5f;
        targets.ratio  = domainState.get(chainTargetEnableHandle, block, DomainStateConfigs::chainTargetRatioLane)  >= 0.5f;

        blocks[block].depths = insertDepthsFrom(pointers.depthVolume.valueFor(ModulationRouter::voicelessIndex),
                                                pointers.depthPhase.valueFor(ModulationRouter::voicelessIndex),
                                                pointers.depthRatio.valueFor(ModulationRouter::voicelessIndex),
                                                targets,
                                                domainState.get(chainPhaseCyclesHandle, block) >= 0.5f);

        for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
            blocks[block].params.values[index]
                = pointers.params[index].valueFor(ModulationRouter::voicelessIndex);
    }

    return blocks;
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
    for (auto& note : activeNotes)
    {
        if (!note.isActive)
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

        // The one place this is set, and the reason retuneHarmonics() can afford to honour it: a
        // pitch drag calls that function too, and reseeding on every retune is exactly the click the
        // running-harmonic branch exists to prevent.
        note.phasesNeedReseed = true;

        // The ratios may have moved, so the coefficients have to be rebuilt even though the
        // fundamental has not. Passing the note's current frequency back in is what says "nothing
        // about the pitch changed, only what sits on top of it".
        retuneHarmonics(note, computeTunedFrequency(note.pitch, note.voiceIndex));
    }
}

OvertoneEngine::ActiveNote& OvertoneEngine::allocateNote(int noteNumber)
{
    juce::ignoreUnused(noteNumber);

    const int limit = voiceLimit();

    for (int slot = 0; slot < limit; ++slot)
        if (! activeNotes[(size_t) slot].isActive)
            return activeNotes[(size_t) slot];

    // Every slot is sounding, so something has to be cut short. A voice that is only ringing out
    // its release goes first, however old the held ones are: the user has already let go of it,
    // where stealing a key they are still holding down is the far more audible failure. Only when
    // every slot is still held does age decide.
    ActiveNote* oldestReleasing = nullptr;
    ActiveNote* oldestOfAll = nullptr;

    for (int slot = 0; slot < limit; ++slot)
    {
        auto& note = activeNotes[(size_t) slot];

        if (oldestOfAll == nullptr || note.noteOnSequence < oldestOfAll->noteOnSequence)
            oldestOfAll = &note;

        if (! note.isHeld && (oldestReleasing == nullptr
                              || note.noteOnSequence < oldestReleasing->noteOnSequence))
            oldestReleasing = &note;
    }

    ++stealCountThisBlock;

    return oldestReleasing != nullptr ? *oldestReleasing : *oldestOfAll;
}

void OvertoneEngine::refreshEnvelopeSettings()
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

void OvertoneEngine::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    stealCountThisBlock = 0;

    // Once per block, before any sample is rendered. Per-sample would put nine atomic loads and
    // two decibel conversions on the hot path for values that cannot change within a block anyway.
    refreshEnvelopeSettings();

    // Once per block, and deliberately NOT once per sample the way the tuning check below is. The
    // cook touches 3 x Constants::harmonicAmount values and its push retunes every sounding voice,
    // which is far too much to consider at sample rate -- and it would buy nothing, because every
    // input to it is either a host parameter (capped at block granularity by the VST3 wrapper
    // anyway) or a domain-state entry written from the message thread.
    //
    // Before the sample loop, not after: a note-on dispatched inside that loop reads the cooked
    // arrays, so cooking afterwards would start every note of this block from the previous one's
    // chain.
    if (chainInputsChanged())
    {
        recookArrays();
        applyCookedArraysToActiveNotes();
    }

    auto midiIterator = midiMessages.cbegin();
    const auto midiEnd = midiMessages.cend();

    const int numSamples = buffer.getNumSamples();
    int sample = 0;

    while (sample < numSamples)
    {
        // Before the MIDI dispatch, so a note-on lands on a chunk whose values are already current
        // rather than on the previous chunk's.
        if (samplesUntilNextChunk <= 0)
        {
            const int remaining = numSamples - sample;

            const int chunkLength = juce::jmin(Constants::modulationChunkSamples, remaining);

            // Before the router reads its sources, so this chunk's rows see the envelopes as they stand.
            for (const auto& note : activeNotes)
                ampEnvelopeSource.publish(note.voiceIndex, note.isActive ? note.envelope.getLevel() : 0.0f);

            router.advanceChunk(chunkLength);
            samplesUntilNextChunk = Constants::modulationChunkSamples;

            currentBendSemitones = bendSemitones(pitchBendValue->load(),
                                                 roundToInt(domainState.get(bendUpHandle, 0)),
                                                 roundToInt(domainState.get(bendDownHandle, 0)));

            // Once per chunk like every other tuning change; the retune check below hears the move.
            for (auto& note : activeNotes)
                if (note.isActive && note.pitch != note.midiNote)
                    note.pitch = advanceGlide(note.pitch, note.midiNote, note.glideRate, chunkLength);
        }

        while (midiIterator != midiEnd && (*midiIterator).samplePosition == sample)
        {
            const auto currentMessage = (*midiIterator).getMessage();

            if (currentMessage.isNoteOn())
            {
                noteOn(currentMessage.getNoteNumber(), currentMessage.getVelocity());
            }
            else if (currentMessage.isNoteOff())
            {
                noteOff(currentMessage.getNoteNumber());
            }

            ++midiIterator;
        }

        switch (ParameterConfigs::pitchUpdateStrategy)
        {
            case ParameterConfigs::PitchUpdateStrategy::SampleAccurate:
                retuneNotesWhoseTuningMoved();
                break;

            case ParameterConfigs::PitchUpdateStrategy::Periodic:
                if (samplesSinceLastPeriodicRetune >= ParameterConfigs::pitchRetunePeriodSamples)
                {
                    samplesSinceLastPeriodicRetune = 0;
                    retuneNotesWhoseTuningMoved();
                }
                break;
        }

        // A segment ends wherever a tuning, gain or output-stage input could next move: the chunk
        // boundary, the next MIDI event, or the block end.
        int segmentEnd = juce::jmin(numSamples, sample + samplesUntilNextChunk);

        if (midiIterator != midiEnd && (*midiIterator).samplePosition > sample)
            segmentEnd = juce::jmin(segmentEnd, (*midiIterator).samplePosition);

        const int length = segmentEnd - sample;
        renderSegment(segmentOutput.data(), length);

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            for (int i = 0; i < length; ++i)
                buffer.setSample(channel, sample + i, (float) segmentOutput[(size_t) i]);

        if (ParameterConfigs::pitchUpdateStrategy == ParameterConfigs::PitchUpdateStrategy::Periodic)
            samplesSinceLastPeriodicRetune += length;

        samplesUntilNextChunk -= length;
        sample = segmentEnd;
    }

    // Block-granular, after the loop: one copy instead of an atomic store per sample. The block's
    // content is finished by this point, since the loop above wrote every sample of every channel.
    //
    // Pushed from channel 0 of the buffer THIS engine just filled, rather than from the processor's
    // buffer at a later stage. Today those are the same samples, because the generator is the
    // plugin's output -- they stop being the same the moment the mixer matrix exists, and a tap fed
    // from further downstream would silently start measuring something else. Reading it here keeps
    // "this is the generator's output" true by construction rather than by coincidence.
    if (buffer.getNumChannels() > 0 && buffer.getNumSamples() > 0)
    {
        const float* const* channels = buffer.getArrayOfReadPointers();
        outputTap.push(channels, 1, buffer.getNumSamples());
    }
}

int OvertoneEngine::voiceLimit() const noexcept
{
    const int pool = (int) activeNotes.size();

    if (pool == 0)
        return 0;

    return juce::jlimit(1, pool, roundToInt(domainState.get(voiceCountHandle, 0)));
}

bool OvertoneEngine::monoLegato() const noexcept
{
    return voiceLimit() == 1 && legatoOn();
}

bool OvertoneEngine::legatoOn() const noexcept
{
    return domainState.get(legatoHandle, 0) >= 0.5f;
}

int OvertoneEngine::mostRecentHeldVoice() const noexcept
{
    int voice = -1;
    std::uint64_t newest = 0;

    for (const auto& note : activeNotes)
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

int OvertoneEngine::mostRecentHeldKey() const noexcept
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

std::optional<double> OvertoneEngine::glideOrigin(bool glideOn, bool overlapOnly, bool overHeldKey,
                                                  bool previousActive, double previousPitch,
                                                  int previousNote) noexcept
{
    if (! glideOn || (overlapOnly && ! overHeldKey))
        return std::nullopt;

    // A finished voice's pitch is wherever its glide stopped, which is its own note.
    return previousActive ? previousPitch : (double) previousNote;
}

std::optional<double> OvertoneEngine::glideStartPitch(bool overHeldKey) const noexcept
{
    const bool hasPrevious = lastStartedVoice >= 0 && lastStartedVoice < (int) activeNotes.size();
    const bool glideOn = glideTimeValue->load() > 0.0f && hasPrevious;

    if (! hasPrevious)
        return std::nullopt;

    const auto& from = activeNotes[(size_t) lastStartedVoice];
    const bool overlapOnly = domainState.get(glideOverlapHandle, 0) >= 0.5f;

    return glideOrigin(glideOn, overlapOnly, overHeldKey, from.isActive, from.pitch, from.midiNote);
}

void OvertoneEngine::beginPitch(ActiveNote& note, std::optional<double> glideFrom)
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

void OvertoneEngine::legatoTo(int noteNumber)
{
    // Read before the move, since the mono voice is usually the one the glide starts from.
    const auto glideFrom = glideStartPitch(true);

    auto& note = activeNotes.front();
    note.midiNote = noteNumber;
    beginPitch(note, glideFrom);

    retuneHarmonics(note, computeTunedFrequency(note.pitch, note.voiceIndex));
}

void OvertoneEngine::noteOn(int noteNumber, float velocity)
{
    lastTriggeredNote.store(noteNumber, std::memory_order_relaxed);

    arrivedOverHeldKey = mostRecentHeldKey() >= 0;
    heldKeySequence[(size_t) noteNumber] = nextHeldSequence++;

    // In legato the held mono voice moves rather than restarting, so its envelope and modulators run on.
    if (monoLegato() && activeNotes.front().isActive && activeNotes.front().isHeld)
    {
        legatoTo(noteNumber);
        return;
    }

    // Before startNote() takes a slot, which may be the held voice itself.
    const int continueFrom = voiceLimit() > 1 && legatoOn() ? mostRecentHeldVoice() : -1;

    startNote(noteNumber, velocity, continueFrom);
}

void OvertoneEngine::startNote(int noteNumber, float velocity, int continueFromVoice)
{
    juce::ignoreUnused(velocity);

    // Before the slot is taken, because the slot taken may be the very voice the glide starts from.
    const auto glideFrom = glideStartPitch(arrivedOverHeldKey);

    // Copied for the same reason: the slot taken may be the voice being continued.
    std::optional<AhdsrEnvelope> continuedEnvelope;

    if (juce::isPositiveAndBelow(continueFromVoice, (int) activeNotes.size()))
        continuedEnvelope = activeNotes[(size_t) continueFromVoice].envelope;

    ActiveNote& note = allocateNote(noteNumber);

    // Read back before the wipe, since the default assignment below clears it along with everything
    // else and a slot's position in the pool never changes.
    const int voice = note.voiceIndex;

    note = ActiveNote{};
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

        // Assigning a default ActiveNote over the slot above also default-constructs its envelope,
        // which resets the sample rate to AhdsrEnvelope's own assumption -- so the rate has to be
        // handed back before the note starts. prepare() resets to Idle; noteOn() then enters Attack.
        note.envelope.prepare(sampleRate);
        note.envelope.noteOn();
    }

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

    const double fundamental = computeTunedFrequency(note.pitch, voice);

    // At note start only: a cook reaching a sounding voice moves its phases but never restarts its onsets.
    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        note.onsetSamplesRemaining[h] = onsetSamplesFor(cookedOnsetCycles[h], fundamental * cookedRatios[h], sampleRate);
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

void OvertoneEngine::noteOff(int noteNumber)
{
    heldKeySequence[(size_t) noteNumber] = 0;

    // Last-note priority in mono: releasing the sounding key hands the voice to the newest key still held.
    if (voiceLimit() == 1)
    {
        const auto& mono = activeNotes.front();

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

    ActiveNote* oldest = nullptr;

    for (auto& note : activeNotes)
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

        // The voice keeps sounding. Only the envelope reaching Idle retires it, in renderSegment().
        oldest->isHeld = false;
        oldest->envelope.noteOff();
    }
}

void OvertoneEngine::renderSegment(double* output, int numSamples)
{
    std::fill(output, output + numSamples, 0.0);

    for (auto& note : activeNotes)
    {
        if (!note.isActive)
            continue;

        // Envelope first, so a voice that reaches Idle mid-segment renders only up to that sample.
        int rendered = numSamples;

        for (int s = 0; s < numSamples; ++s)
        {
            envelopeGains[(size_t) s] = note.envelope.nextSample(envelopeSettings);

            if (! note.envelope.isActive())
            {
                rendered = s + 1;
                break;
            }
        }

        renderVoiceHarmonics(note, voiceOutput.data(), rendered);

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

        for (int s = 0; s < rendered; ++s)
            output[s] += voiceOutput[(size_t) s] * (double) envelopeGains[(size_t) s] * (double) note.volumeGain;
        // ==== END PER-VOICE GAIN POINT ====

        // The only place a voice is retired. Note-off begins a release; the slot stays in use for
        // the whole tail and becomes reusable here, one sample after the envelope reaches Idle.
        if (! note.envelope.isActive())
            note.isActive = false;

        note.samplesSinceLastRetune += (std::uint64_t) rendered;
    }

    // Both read VOICELESSLY and both applied to the sum, because both are oscillator-level gestures:
    // rhythmically gating the whole oscillator is the wanted effect, where gating one note of a chord
    // is not. Compared against a midpoint rather than to != 0, since the router resolves a Bool target
    // onto a step and "past half" is the reading that stays meaningful either way.
    //
    // Muted AFTER the voice loop, never instead of it. Every envelope above has already advanced
    // and any finished voice has already retired, so unmuting resumes what is actually playing
    // rather than a snapshot frozen at the moment mute engaged.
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

void OvertoneEngine::renderVoiceHarmonics(ActiveNote& note, double* output, int numSamples) const noexcept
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