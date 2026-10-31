/*
  ==============================================================================

    WaveformComputedViewComponent.cpp
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "WaveformComputedViewComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"

#include <cmath>

//==============================================================================

WaveformComputedViewComponent::WaveformComputedViewComponent(const ConfigKeys::WaveformComputedViewType key,
                                                             ParameterRegistry& registryReference,
                                                             DomainStateRegistry& domainStateReference,
                                                             DomainStateWatcher& watcherReference,
                                                             const int generator)
    : config(ConfigFactory::getInstance().getWaveformComputedViewConfig(key)),
      domainState(domainStateReference),
      watcher(watcherReference)
{
    volumeHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::harmonicVolumeID));
    phaseHandle = domainState.resolve(DomainStateConfigs::generatorEntryID(generator, DomainStateConfigs::harmonicPhaseID));

    jassert(volumeHandle.isValid() && phaseHandle.isValid());

    harmonicPhase     = registryReference.getRawParameterPointer(ParameterConfigs::generatorID(generator, ParameterConfigs::basicsPhaseID));
    harmonicRandomize = registryReference.getRawParameterPointer(ParameterConfigs::generatorID(generator, ParameterConfigs::basicsRandomizeID));
    harmonicCount     = registryReference.getRawParameterPointer(ParameterConfigs::generatorID(generator, ParameterConfigs::basicsCountID));

    jassert(harmonicPhase != nullptr && harmonicRandomize != nullptr && harmonicCount != nullptr);

    // Computed from the DECLARED defaults rather than from what the arrays currently hold, which is
    // the whole of what "the default sawtooth fills the view exactly" means. Reconstructing the
    // defaults costs one extra transform at construction and makes the claim true by construction;
    // an authored magic number would be a second copy of a fact the defaults already own, and would
    // silently stop being true the day the default saw changes.
    {
        WaveformReconstruction::HarmonicArray defaultVolumes{};
        WaveformReconstruction::HarmonicArray defaultPhases{};

        for (int element = 0; element < Constants::harmonicAmount; ++element)
        {
            defaultVolumes[(size_t) element] = DomainStateConfigs::harmonicVolumeDefault(element);
            defaultPhases[(size_t) element] = DomainStateConfigs::harmonicPhaseDefault(element);
        }

        WaveformReconstruction::Cycle defaultCycle{};
        WaveformReconstruction::reconstruct(defaultVolumes, defaultPhases,
                                            Constants::harmonicAmount, defaultCycle);
        absoluteReference = WaveformReconstruction::peakOf(defaultCycle);
    }

    // Seeded before the watches are registered, because a watch never fires on registration -- it
    // starts from the entry's current version and reports the NEXT change. Without this, an editor
    // reopened over an edited patch would come up drawing the saw it opened on.
    refreshCycleFromState();

    // Two watches and not one: the arrays are two entries with two version counters, and either
    // moving on its own makes the picture wrong. Divisor 4, so roughly 15 Hz -- the rate the output
    // module's toggles and the harmonic bank both poll at. A dragged harmonic bar is the fastest
    // thing that moves either array, and a quarter of the version reads is what that buys back.
    watcher.watch(this, volumeHandle, 4, [this] { refreshCycleFromState(); });
    watcher.watch(this, phaseHandle, 4, [this] { refreshCycleFromState(); });

    // A tick watch and not a third version watch, because a parameter has no version counter to
    // compare against -- the poll below does that comparison itself. Divisor 4 matches the two
    // entry watches: the three globals are dragged rather than automated at audio rate.
    watcher.watchTick(this, 4, [this] { refreshIfGlobalsMoved(); });
}

WaveformComputedViewComponent::~WaveformComputedViewComponent()
{
    // Required rather than tidy: the watcher belongs to the editor and outlives this component, so
    // a watch left registered would call into a destroyed object on the next tick.
    watcher.unwatchAll(this);
}

void WaveformComputedViewComponent::refreshCycleFromState()
{
    WaveformReconstruction::HarmonicArray volumes{};
    WaveformReconstruction::HarmonicArray phases{};

    // Read whole rather than per-element on demand, because the reconstruction needs the entire
    // spectrum at once and the registry's get() is an indexed read into a flat array -- there is
    // nothing cheaper to ask it for.
    for (int element = 0; element < Constants::harmonicAmount; ++element)
    {
        volumes[(size_t) element] = domainState.get(volumeHandle, element);
        phases[(size_t) element] = domainState.get(phaseHandle, element);
    }

    const int count = juce::jlimit(1, Constants::harmonicAmount,
                                   (int) std::lround(harmonicCount->load()));

    const auto sounding = silencedAbove(volumes, count);

    // Degrees become cycles here and nowhere else, exactly as the engine's locked slot does it: the
    // reconstruction never sees a producer's unit.
    const float phaseCycles = harmonicPhase->load() / 360.0f;

    // The volume entry's count is the one that decides how many partials exist; a phase without a
    // volume is silent anyway, so asking both and taking the smaller would answer the same question
    // twice.
    WaveformReconstruction::reconstruct(sounding, rotatedBy(phases, phaseCycles),
                                        domainState.getActiveCount(volumeHandle), cycle);

    cyclePeak = WaveformReconstruction::peakOf(cycle);

    repaint();
}

void WaveformComputedViewComponent::refreshIfGlobalsMoved()
{
    const float phase = harmonicPhase->load();
    const float randomize = harmonicRandomize->load();
    const float count = harmonicCount->load();

    if (juce::approximatelyEqual(phase, lastPhase)
        && juce::approximatelyEqual(randomize, lastRandomize)
        && juce::approximatelyEqual(count, lastCount))
        return;

    lastPhase = phase;
    lastRandomize = randomize;
    lastCount = count;

    refreshCycleFromState();
}

WaveformComputedViewComponent::HarmonicArray
WaveformComputedViewComponent::silencedAbove(const HarmonicArray& volumes, const int count)
{
    auto out = volumes;

    for (int h = juce::jmax(0, count); h < Constants::harmonicAmount; ++h)
        out[(size_t) h] = 0.0f;

    return out;
}

WaveformComputedViewComponent::HarmonicArray
WaveformComputedViewComponent::rotatedBy(const HarmonicArray& phases, const float rotationCycles)
{
    auto out = phases;

    for (int h = 0; h < Constants::harmonicAmount; ++h)
    {
        const float rotated = phases[(size_t) h] + rotationCycles * (float) (h + 1);
        const float wrapped = std::fmod(rotated, 1.0f);

        out[(size_t) h] = wrapped < 0.0f ? wrapped + 1.0f : wrapped;
    }

    return out;
}

void WaveformComputedViewComponent::setScaleMode(const ScaleMode mode)
{
    if (scaleMode == mode)
        return;

    scaleMode = mode;

    // Only the divisor changed, so nothing is reconstructed here -- the cycle is the same data drawn
    // against a different reference.
    repaint();
}

void WaveformComputedViewComponent::paint(juce::Graphics& g)
{
    // getLocalBounds() and no inset of its own: the host hands this view the content box its padding
    // already carved out, so the band that keeps a full-amplitude peak off the frame is applied one
    // level up. Insetting again here would take it twice.
    const auto content = getLocalBounds();

    if (content.getWidth() <= 0 || content.getHeight() <= 0)
        return;

    const auto plot = content.toFloat();
    const float centreY = plot.getCentreY();
    const float halfHeight = plot.getHeight() * 0.5f;

    // The one line the two scale modes differ by. Normalised measures the cycle against itself, so
    // shape survives any level; absolute measures it against the default sawtooth, so level survives
    // between patches. Absolute is deliberately NOT clamped -- a patch louder than the reference is
    // drawn overflowing, which is the information the mode exists to give.
    const float reference = scaleMode == ScaleMode::Absolute ? absoluteReference : cyclePeak;

    // A silent patch draws a flat centre line rather than dividing by zero. Any positive divisor
    // gives that same line for an all-zero cycle, so 1 is a placeholder for a number that cannot
    // matter -- not a fallback scale.
    const float divisor = reference > 0.0f ? reference : 1.0f;

    juce::Path trace;

    // One point past the cycle's last sample, wrapping back to its first. A cycle is periodic, so
    // sample N is sample 0 -- drawing it is what lands the trace exactly on the right edge instead
    // of stopping one sample short of it.
    trace.preallocateSpace((WaveformReconstruction::cycleSamples + 1) * 3);

    for (int n = 0; n <= WaveformReconstruction::cycleSamples; ++n)
    {
        const float sample = cycle[(size_t) (n % WaveformReconstruction::cycleSamples)];
        const float x = plot.getX() + plot.getWidth() * ((float) n / (float) WaveformReconstruction::cycleSamples);
        const float y = centreY - halfHeight * (sample / divisor);

        if (n == 0)
            trace.startNewSubPath(x, y);
        else
            trace.lineTo(x, y);
    }

    // Kept even though a JUCE child is already clipped to its own bounds, because in absolute mode
    // this is the only thing between an overflowing trace and the block's neighbours -- and that is
    // too load-bearing to rest on a default a caller could switch off with setPaintingIsUnclipped().
    juce::Graphics::ScopedSaveState saved(g);
    g.reduceClipRegion(content);

    const auto& traceRole = ConfigFactory::getInstance().getStateColorConfig(config.getTraceKey());
    const auto traceColour = ColorManager::getInstance().get(traceRole.getBase());

    g.setColour(traceColour);
    g.strokePath(trace, juce::PathStrokeType(config.getTraceThickness(), juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    // Both drawn after the trace and inside the same clip, so they read as a ruler over the picture
    // rather than as part of it.
    //
    // The graph's own centre, fixed: it marks where a cycle is triggered from at zero randomization.
    // It deliberately does NOT follow the phase control -- the trace moves under it, and a line that
    // moved with the trace would tell the reader nothing the trace was not already telling them.
    const float centreX = plot.getCentreX();

    // Half a cycle at full depth, the same half-width OvertoneEngine::phaseRollCycles() draws from,
    // measured across the plot because one plot IS one cycle. Drawn at every depth rather than only
    // during a drag: it collapses to nothing at zero, so there is no state to show or hide.
    const float halfWidth = (harmonicRandomize->load() / 100.0f) * 0.5f * plot.getWidth();

    if (halfWidth > 0.0f)
    {
        g.setColour(traceColour.withMultipliedAlpha(config.getBandOpacity()));
        g.fillRect(juce::Rectangle<float>(centreX - halfWidth, plot.getY(),
                                          halfWidth * 2.0f, plot.getHeight()));
    }

    const auto& lineRole = ConfigFactory::getInstance().getStateColorConfig(config.getPhaseLineKey());

    g.setColour(ColorManager::getInstance().get(lineRole.getBase()));
    g.fillRect(juce::Rectangle<float>(centreX - config.getPhaseLineThickness() * 0.5f, plot.getY(),
                                      config.getPhaseLineThickness(), plot.getHeight()));
}
