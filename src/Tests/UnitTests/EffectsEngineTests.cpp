/*
  ==============================================================================

    EffectsEngineTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "Effects/Engine/EffectsEngine.h"
#include "Effects/Patch/EffectsPatch.h"
#include "Effects/Canvas/EffectRandomizer.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "PluginProcessor.h"

#include <memory>
#include <vector>

//==============================================================================
/**
    The effects graph's routing math: what a patch of pass-through effects does to a known signal.

    Every effect is still a pass-through here, so each answer is a multiple of the input: parallel
    paths sum, a mute or a solo removes one, and a cable's two gains multiply.
*/
class EffectsEngineTests : public juce::UnitTest
{
public:
    EffectsEngineTests() : juce::UnitTest("Effects engine", "Core") {}

    void runTest() override
    {
        beginTest("The default patch passes the input through exactly");
        {
            AddictiveAudioProcessor processor;
            const auto output = render(processor);
            const auto input = lastInputBlock();

            for (int channel = 0; channel < 2; ++channel)
                for (int sample = 0; sample < blockSize; ++sample)
                    expect(juce::exactlyEqual(output.getSample(channel, sample), input.getSample(channel, sample)),
                           "sample " + juce::String(sample) + " moved");
        }

        beginTest("Randomize leaves the level rows alone and keeps every value in range");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
            const int slot = patch.add(EffectType::Distortion, {});
            const auto& table = EffectParameterSpecs::specsFor(EffectType::Distortion);
            juce::Random random (7);

            EffectRandomizer::randomize(slot, processor.getParameterRegistry(), patch, random);

            for (int row = 0; row < (int) table.size(); ++row)
            {
                const auto& spec = table[(size_t) row];
                auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, row));
                const float plain = parameter->convertFrom0to1(parameter->getValue());

                expect(plain >= spec.min - 1.0e-3f && plain <= spec.max + 1.0e-3f, spec.key + " left its range");

                if (! EffectRandomizer::isRandomizable(spec.key))
                    expectWithinAbsoluteError(plain, spec.defaultValue, 1.0e-3f);
            }

            expect(patch.getMode(slot) >= 0 && patch.getMode(slot) <= (int) DistortionMode::SineFold, "the mode is not a distortion mode");
        }

        beginTest("Vary moves each control by at most its share of the travel");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
            const int slot = patch.add(EffectType::Distortion, {});
            const auto& table = EffectParameterSpecs::specsFor(EffectType::Distortion);
            const int mode = patch.getMode(slot);
            juce::Random random (11);

            std::vector<float> before;

            for (int row = 0; row < (int) table.size(); ++row)
                before.push_back(apvts.getParameter(EffectParameterSpecs::parameterId(slot, row))->getValue());

            EffectRandomizer::vary(slot, 0.1f, processor.getParameterRegistry(), random);

            for (int row = 0; row < (int) table.size(); ++row)
            {
                const float after = apvts.getParameter(EffectParameterSpecs::parameterId(slot, row))->getValue();
                expect(std::abs(after - before[(size_t) row]) <= 0.1f + 1.0e-4f, table[(size_t) row].key + " moved too far");
            }

            expectEquals(patch.getMode(slot), mode);
        }

        beginTest("A bus reaches the output only once its Audio In is cabled");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();

            expect(render(processor, 1).getMagnitude(0, 0, blockSize) == 0.0f, "an uncabled bus reached the output");

            patch.connect({ EffectConfigs::audioInSlot(1), 0 }, { EffectConfigs::audioOutSlot(), 0 });

            expect(render(processor, 1).getMagnitude(0, 0, blockSize) > 0.1f, "a cabled bus stayed silent");
        }

        beginTest("Two parallel paths sum");
        {
            AddictiveAudioProcessor processor;
            buildParallelPatch(processor.getEffectsPatch());
            expectScaled(render(processor), 2.0f, 1.0e-6f);
        }

        beginTest("A muted cable is silent");
        {
            AddictiveAudioProcessor processor;
            buildParallelPatch(processor.getEffectsPatch());
            processor.getEffectsPatch().setMuted(0, true);
            expectScaled(render(processor), 1.0f, 1.0e-6f);
        }

        beginTest("A soloed cable silences its siblings");
        {
            AddictiveAudioProcessor processor;
            buildParallelPatch(processor.getEffectsPatch());
            processor.getEffectsPatch().setSoloed(1, true);
            expectScaled(render(processor), 1.0f, 1.0e-6f);
        }

        beginTest("A cable's two gains multiply");
        {
            AddictiveAudioProcessor processor;
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

            for (const auto& id : { EffectParameterSpecs::cableGainId(EffectConfigs::audioInSlot(0), true, 0, 0),
                                    EffectParameterSpecs::cableGainId(EffectConfigs::audioOutSlot(), false, 0, 0) })
            {
                auto* parameter = apvts.getParameter(id);
                expect(parameter != nullptr, id + " is not registered");

                if (parameter != nullptr)
                    parameter->setValueNotifyingHost(parameter->convertTo0to1(-6.0f));
            }

            expectScaled(render(processor), juce::Decibels::decibelsToGain(-12.0f), 1.0e-5f);
        }

        beginTest("A reloaded state renders the same patch");
        {
            AddictiveAudioProcessor original;
            buildParallelPatch(original.getEffectsPatch());

            juce::MemoryBlock state;
            original.getStateInformation(state);

            AddictiveAudioProcessor reloaded;
            reloaded.setStateInformation(state.getData(), (int) state.getSize());

            const auto first = render(original);
            const auto second = render(reloaded);

            for (int channel = 0; channel < 2; ++channel)
                for (int sample = 0; sample < blockSize; ++sample)
                    expectWithinAbsoluteError(second.getSample(channel, sample), first.getSample(channel, sample), 1.0e-6f);
        }

        beginTest("The distortion's filter toggles take its cuts out of the path");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

            const int slot = patch.add(EffectType::Distortion, {});
            patch.disconnect(0);
            patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { slot, 0 });
            patch.connect({ slot, 0 }, { EffectConfigs::audioOutSlot(), 0 });

            patch.setMode(slot, (int) DistortionMode::HardClip);
            patch.setDcFilterOn(slot, false);

            for (const auto* key : { "drive", "character" })
            {
                auto* parameter = apvts.getParameter(EffectParameterSpecs::parameterId(slot, EffectParameterSpecs::indexOf(EffectType::Distortion, key)));
                parameter->setValueNotifyingHost(parameter->convertTo0to1(0.0f));
            }

            const float filtered = renderSubSonicPeak(processor);

            patch.setPreFilterOn(slot, false);
            patch.setPostFilterOn(slot, false);

            const float open = renderSubSonicPeak(processor);

            expectWithinAbsoluteError(open, subSonicAmplitude, 0.01f);
            expect(filtered < 0.5f * subSonicAmplitude, "both cuts on let the sub-sonic tone through");
        }
    }

private:
    static constexpr int blockSize = 32, blockCount = 64;
    static constexpr double sampleRate = 48000.0;
    static constexpr float subSonicAmplitude = 0.25f;

    /** The input's value at absolute sample `index`: a 0.5-amplitude 1 kHz sine. */
    static float inputAt(const int index)
    {
        return 0.5f * (float) std::sin(juce::MathConstants<double>::twoPi * 1000.0 * (double) index / sampleRate);
    }

    /** The last sub-block of input, on both channels. */
    static juce::AudioBuffer<float> lastInputBlock()
    {
        juce::AudioBuffer<float> block(2, blockSize);

        for (int channel = 0; channel < 2; ++channel)
            for (int sample = 0; sample < blockSize; ++sample)
                block.setSample(channel, sample, inputAt((blockCount - 1) * blockSize + sample));

        return block;
    }

    /** Reconciles, prepares, and renders 64 sub-blocks of the sine through the engine; returns the last. */
    static juce::AudioBuffer<float> render(AddictiveAudioProcessor& processor, const int bus = 0)
    {
        auto& engine = processor.getEffectsEngine();
        engine.reconcileNow();
        processor.prepareToPlay(sampleRate, blockSize);

        juce::AudioBuffer<float> block(2 * Constants::outputBusCount, blockSize);

        for (int index = 0; index < blockCount; ++index)
        {
            block.clear();

            for (int channel = 0; channel < 2; ++channel)
                for (int sample = 0; sample < blockSize; ++sample)
                    block.setSample(2 * bus + channel, sample, inputAt(index * blockSize + sample));

            engine.process(block);
        }

        return block;
    }

    /** Half a second of an 8 Hz sine through the engine, returning the peak over the second half. */
    static float renderSubSonicPeak(AddictiveAudioProcessor& processor)
    {
        auto& engine = processor.getEffectsEngine();
        engine.reconcileNow();
        processor.prepareToPlay(sampleRate, blockSize);

        const int blocks = (int) (0.5 * sampleRate) / blockSize;
        juce::AudioBuffer<float> block(2 * Constants::outputBusCount, blockSize);
        float peak = 0.0f;

        for (int index = 0; index < blocks; ++index)
        {
            block.clear();

            for (int channel = 0; channel < 2; ++channel)
                for (int sample = 0; sample < blockSize; ++sample)
                    block.setSample(channel, sample, subSonicAmplitude * (float) std::sin(juce::MathConstants<double>::twoPi * 8.0
                                                                                          * (double) (index * blockSize + sample) / sampleRate));

            engine.process(block);

            if (index >= blocks / 2)
                peak = juce::jmax(peak, block.getMagnitude(0, 0, blockSize));
        }

        return peak;
    }

    /** Audio In to an EQ to Audio Out, beside the default direct cable: cables 0 direct, 1 in, 2 out; every band starts off, so the EQ is an exact identity. */
    static void buildParallelPatch(EffectsPatch& patch)
    {
        const int eq = patch.add(EffectType::Eq, {});
        patch.connect({ EffectConfigs::audioInSlot(0), 0 }, { eq, 0 });
        patch.connect({ eq, 0 }, { EffectConfigs::audioOutSlot(), 0 });
    }

    /** Expects `output` to be the last input block times `scale`. */
    void expectScaled(const juce::AudioBuffer<float>& output, const float scale, const float tolerance)
    {
        const auto input = lastInputBlock();

        for (int channel = 0; channel < 2; ++channel)
            for (int sample = 0; sample < blockSize; ++sample)
                expectWithinAbsoluteError(output.getSample(channel, sample), input.getSample(channel, sample) * scale, tolerance);
    }
};

static EffectsEngineTests effectsEngineTests;
