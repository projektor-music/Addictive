/*
  ==============================================================================

    TempoSourceTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Timing/TempoSource.h"

//==============================================================================

/**
    A playhead that reports exactly what a test tells it to, standing in for a host.

    Exists because TempoSource's whole job is deciding which of a host's answers are usable, and
    the interesting answers -- "no position at all", "a position with no tempo in it", "a tempo of
    zero" -- are ones no real host offers on demand.
*/
class StubPlayHead : public juce::AudioPlayHead
{
public:
    /** Reports no position information at all, as a host outside a transport context does. */
    void reportNothing()
    {
        position = juce::nullopt;
    }

    /** Reports a position whose tempo field is unset, which JUCE permits independently of the rest. */
    void reportPositionWithoutBpm()
    {
        position = juce::AudioPlayHead::PositionInfo {};
    }

    /** Reports a position carrying `bpm`, including values TempoSource is expected to reject. */
    void reportBpm(double bpm)
    {
        juce::AudioPlayHead::PositionInfo info;
        info.setBpm(bpm);
        position = info;
    }

    /** Reports a full transport: a tempo, a bar position and a play state. */
    void reportTransport(double bpm, double ppqPosition, bool playing)
    {
        juce::AudioPlayHead::PositionInfo info;
        info.setBpm(bpm);
        info.setPpqPosition(ppqPosition);
        info.setIsPlaying(playing);
        position = info;
    }

    juce::Optional<juce::AudioPlayHead::PositionInfo> getPosition() const override
    {
        return position;
    }

private:
    juce::Optional<juce::AudioPlayHead::PositionInfo> position;
};

//==============================================================================

/**
    Covers the two guarantees TempoSource's callers are allowed to lean on: that a tempo read back
    is the one the host gave, and that the getter never hands out a value it would be unsafe to
    divide by.

    The "leaves the previous value intact" cases are the reason most of these exist. A host that
    stops reporting tempo mid-session -- transport stopped, position lost -- must not drag a
    correctly-cached tempo back down to the fallback, because a note value typed at that moment
    would silently mean something else. The bar position follows the same rule for the same reason,
    with a synced modulator in place of a typed note value.

    The fixed transport gets its own case because it is what the offline null-test runner depends on:
    if a stray playhead could overwrite it, a rendered baseline would not be reproducible, which is
    the one property that harness exists to provide.

    Not covered: concurrent access. The single atomic makes the data race impossible by
    construction rather than by any logic worth asserting on, and a threaded test here would
    prove timing, not correctness.
*/
class TempoSourceTests : public juce::UnitTest
{
public:
    TempoSourceTests() : juce::UnitTest("TempoSource", "Core") {}

    void runTest() override
    {
        beginTest("an untouched source reports the fallback");
        {
            const TempoSource tempo;
            expectEquals(tempo.getBpmOrFallback(), TempoSource::fallbackBpm);
        }

        beginTest("a null playhead leaves an untouched source on the fallback");
        {
            TempoSource tempo;
            tempo.setFromPlayHead(nullptr);
            expectEquals(tempo.getBpmOrFallback(), TempoSource::fallbackBpm);
        }

        beginTest("a reported tempo is read back exactly");
        {
            TempoSource tempo;
            StubPlayHead playHead;

            playHead.reportBpm(140.0);
            tempo.setFromPlayHead(&playHead);
            expectEquals(tempo.getBpmOrFallback(), 140.0);

            playHead.reportBpm(87.5);
            tempo.setFromPlayHead(&playHead);
            expectEquals(tempo.getBpmOrFallback(), 87.5);
        }

        beginTest("a null playhead leaves a stored tempo intact");
        {
            TempoSource tempo;
            StubPlayHead playHead;

            playHead.reportBpm(140.0);
            tempo.setFromPlayHead(&playHead);
            tempo.setFromPlayHead(nullptr);

            expectEquals(tempo.getBpmOrFallback(), 140.0);
        }

        beginTest("a host reporting no position leaves a stored tempo intact");
        {
            TempoSource tempo;
            StubPlayHead playHead;

            playHead.reportBpm(140.0);
            tempo.setFromPlayHead(&playHead);

            playHead.reportNothing();
            tempo.setFromPlayHead(&playHead);

            expectEquals(tempo.getBpmOrFallback(), 140.0);
        }

        beginTest("a position carrying no tempo leaves a stored tempo intact");
        {
            TempoSource tempo;
            StubPlayHead playHead;

            playHead.reportBpm(140.0);
            tempo.setFromPlayHead(&playHead);

            playHead.reportPositionWithoutBpm();
            tempo.setFromPlayHead(&playHead);

            expectEquals(tempo.getBpmOrFallback(), 140.0);
        }

        beginTest("a reported transport is read back exactly");
        {
            TempoSource tempo;
            StubPlayHead playHead;

            expectEquals(tempo.getPpqPosition(), 0.0, "an untouched source is not at the origin");
            expect(! tempo.isTransportPlaying(), "an untouched source claims to be playing");

            playHead.reportTransport(140.0, 12.5, true);
            tempo.setFromPlayHead(&playHead);

            expectEquals(tempo.getBpmOrFallback(), 140.0);
            expectEquals(tempo.getPpqPosition(), 12.5);
            expect(tempo.isTransportPlaying());
        }

        beginTest("a host reporting no position leaves the whole transport intact");
        {
            TempoSource tempo;
            StubPlayHead playHead;

            playHead.reportTransport(140.0, 12.5, true);
            tempo.setFromPlayHead(&playHead);

            playHead.reportNothing();
            tempo.setFromPlayHead(&playHead);

            expectEquals(tempo.getBpmOrFallback(), 140.0);
            expectEquals(tempo.getPpqPosition(), 12.5, "a lost position moved the cached one");
            expect(tempo.isTransportPlaying(), "a lost position dropped the play state");
        }

        beginTest("a position carrying no bar position leaves the cached one intact");
        {
            TempoSource tempo;
            StubPlayHead playHead;

            playHead.reportTransport(140.0, 12.5, true);
            tempo.setFromPlayHead(&playHead);

            // A position with a tempo and nothing else, which is what a host that knows its tempo but
            // has no timeline reports.
            playHead.reportBpm(150.0);
            tempo.setFromPlayHead(&playHead);

            expectEquals(tempo.getBpmOrFallback(), 150.0);
            expectEquals(tempo.getPpqPosition(), 12.5);

            // The play state is NOT optional in JUCE's own shape, so this one does follow the host
            // down rather than holding its last value.
            expect(! tempo.isTransportPlaying(), "the play state ignored a host reporting stopped");
        }

        beginTest("a fixed transport survives a playhead that reports something else");
        {
            TempoSource tempo;
            StubPlayHead playHead;

            tempo.setFixedTransport(90.0, 4.0, true);

            playHead.reportTransport(140.0, 12.5, false);
            tempo.setFromPlayHead(&playHead);

            expectEquals(tempo.getBpmOrFallback(), 90.0, "a playhead overwrote a fixed tempo");
            expectEquals(tempo.getPpqPosition(), 4.0, "a playhead overwrote a fixed position");
            expect(tempo.isTransportPlaying(), "a playhead overwrote a fixed play state");
        }

        beginTest("a non-positive fixed tempo leaves the tempo alone, as the playhead path does");
        {
            TempoSource tempo;

            tempo.setFixedTransport(0.0, 8.0, true);

            expectEquals(tempo.getBpmOrFallback(), TempoSource::fallbackBpm);
            expectEquals(tempo.getPpqPosition(), 8.0, "the position was refused along with the tempo");
        }

        beginTest("a non-positive reported tempo is rejected rather than stored");
        {
            for (const double rejected : { 0.0, -120.0 })
            {
                TempoSource untouched;
                StubPlayHead playHead;

                playHead.reportBpm(rejected);
                untouched.setFromPlayHead(&playHead);
                expectEquals(untouched.getBpmOrFallback(), TempoSource::fallbackBpm);

                TempoSource stored;
                playHead.reportBpm(140.0);
                stored.setFromPlayHead(&playHead);

                playHead.reportBpm(rejected);
                stored.setFromPlayHead(&playHead);
                expectEquals(stored.getBpmOrFallback(), 140.0);
            }
        }
    }
};

static TempoSourceTests tempoSourceTests;
