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
    would silently mean something else.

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
