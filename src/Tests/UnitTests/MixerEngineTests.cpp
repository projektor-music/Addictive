/*
  ==============================================================================

    MixerEngineTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/MixConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/Routing/GeneratorCables.h"
#include "Mix/MixerEngine.h"
#include "PluginProcessor.h"

//==============================================================================

/** Pins what a voice's generators do to the buses: which slots they reach and how the sends scale them. */
class MixerEngineTests : public juce::UnitTest
{
public:
    MixerEngineTests() : juce::UnitTest("MixerEngine", "Core") {}

    void runTest() override
    {
        beginTest("one generator at defaults reaches bus 0 bit-identical");
        {
            Fixture fixture;
            fixture.render({ 0 });

            for (int s = 0; s < chunk; ++s)
            {
                expect(juce::exactlyEqual(fixture.buses.getSample(0, s), (float) signal(s)));
                expect(juce::exactlyEqual(fixture.buses.getSample(1, s), (float) signal(s)));
            }

            expect(fixture.buses.getMagnitude(2, 0, chunk) == 0.0f, "another bus took the signal");
        }

        beginTest("two generators on M1 sum");
        {
            Fixture fixture;
            fixture.setCables(1, 1);
            fixture.render({ 0, 1 });

            for (int s = 0; s < chunk; ++s)
                expectEquals(fixture.buses.getSample(0, s), (float) (2.0 * signal(s)));
        }

        beginTest("an uncabled generator is silent and reports it");
        {
            Fixture fixture;
            fixture.setCables(0, 0);
            fixture.render({ 0 });

            expect(! fixture.mixer.isCabled(0));
            expect(fixture.buses.getMagnitude(0, chunk) == 0.0f);
        }

        beginTest("a -100 % send inverts");
        {
            Fixture fixture;
            fixture.setSend(0, 0, -100.0f);
            fixture.render({ 0 });

            for (int s = 0; s < chunk; ++s)
                expectEquals(fixture.buses.getSample(0, s), (float) -signal(s));
        }

        beginTest("moving a slot to channel 2 empties bus 0");
        {
            Fixture fixture;
            fixture.setSend(0, 0, 0.0f);
            fixture.setSend(0, 1, 100.0f);
            fixture.render({ 0 });

            expect(fixture.buses.getMagnitude(0, 0, chunk) == 0.0f);

            for (int s = 0; s < chunk; ++s)
                expectEquals(fixture.buses.getSample(2, s), (float) signal(s));
        }

        beginTest("generator cables: connect is idempotent and a default is N to MN");
        {
            AddictiveAudioProcessor processor;
            GeneratorCables cables(processor.getDomainStateRegistry());

            expect(cables.slotsOf(3) == std::vector<int> { 3 });

            cables.connect(3, 0);
            cables.connect(3, 0);

            expect(cables.slotsOf(3) == std::vector<int> { 0, 3 });
            expect(cables.generatorsOn(0) == std::vector<int> { 0, 3 });

            cables.disconnect(3, 3);
            expect(cables.slotsOf(3) == std::vector<int> { 0 });

            cables.resetToDefault(3);
            expect(cables.slotsOf(3) == std::vector<int> { 3 });
        }

        beginTest("clearing a generator's cables silences it");
        {
            Fixture fixture;
            fixture.processor.getGeneratorRoster().getCables().clear(0);
            fixture.render({ 0 });

            expect(fixture.buses.getMagnitude(0, chunk) == 0.0f);
        }

        beginTest("a removed generator's slot comes back at its default on re-add");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getGeneratorRoster();

            expectEquals(roster.add(GeneratorRoster::Type::Overtone), 1);

            roster.getCables().connect(1, 0);
            roster.remove(1);

            expect(roster.getCables().slotsOf(1).empty(), "a removed generator kept its cables");

            expectEquals(roster.add(GeneratorRoster::Type::Overtone), 1);
            expect(roster.getCables().slotsOf(1) == std::vector<int> { 1 });
        }

        beginTest("voices sum in doubles until the bus");
        {
            Fixture fixture;
            fixture.mixer.beginSegment();

            const double large = 1.0, tiny = 1.0e-9;
            std::array<double, chunk> samples {};

            for (const double value : { large, tiny })
            {
                samples.fill(value);
                fixture.mixer.beginVoice();
                fixture.mixer.addGenerator(0, samples.data(), chunk);
                fixture.mixer.finishVoice(0, chunk);
            }

            fixture.mixer.writeSegment(fixture.buses, 0, chunk);

            expectEquals(fixture.buses.getSample(0, 0), (float) (large + tiny));
        }
    }

private:
    static constexpr int chunk = Constants::modulationChunkSamples;

    static double signal(const int sample) { return std::sin(0.1 * sample) * 0.3; }

    /** A mixer under a processor's registries, with sixteen channels of buses. */
    struct Fixture
    {
        Fixture() : mixer(processor.getDomainStateRegistry(), processor.getModulationRouter())
        {
            mixer.prepare(44100.0);
            buses.clear();
        }

        void setCables(const int generator, const int bits)
        {
            auto& state = processor.getDomainStateRegistry();
            state.set(state.resolve(MixConfigs::generatorCablesID), generator, (float) bits);
        }

        void setSend(const int slot, const int channel, const float percent)
        {
            auto* parameter = processor.getParameterRegistry().getAudioProcessorValueTreeState()
                                  .getParameter(MixConfigs::sendLevelID(slot, channel));
            parameter->setValueNotifyingHost(parameter->convertTo0to1(percent));
        }

        void render(const std::initializer_list<int> generators)
        {
            std::array<double, chunk> samples {};

            for (int s = 0; s < chunk; ++s)
                samples[(size_t) s] = signal(s);

            mixer.beginSegment();
            mixer.beginVoice();

            for (const int generator : generators)
                mixer.addGenerator(generator, samples.data(), chunk);

            mixer.finishVoice(0, chunk);
            mixer.writeSegment(buses, 0, chunk);
        }

        AddictiveAudioProcessor processor;
        MixerEngine mixer;
        juce::AudioBuffer<float> buses { 2 * Constants::outputBusCount, chunk };
    };
};

static MixerEngineTests mixerEngineTests;
