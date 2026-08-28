/*
  ==============================================================================

    WaveformDisplayComponent.cpp
    Created: 28 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "WaveformDisplayComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

// The base class is constructed before any member of this one, so the panel key has to come from
// its own factory lookup rather than from `config` -- that reference does not exist yet at the
// point PanelComponent's constructor runs. Both lookups resolve the same entry.
WaveformDisplayComponent::WaveformDisplayComponent(const ConfigKeys::WaveformDisplayType key,
                                                   DomainStateRegistry& domainStateReference,
                                                   DomainStateWatcher& watcherReference)
    : PanelComponent(ConfigFactory::getInstance().getWaveformDisplayConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getWaveformDisplayConfig(key)),
      domainState(domainStateReference),
      watcher(watcherReference)
{
    volumeHandle = domainState.resolve(DomainStateConfigs::harmonicVolumeID);
    phaseHandle = domainState.resolve(DomainStateConfigs::harmonicPhaseID);

    jassert(volumeHandle.isValid() && phaseHandle.isValid());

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
}

WaveformDisplayComponent::~WaveformDisplayComponent()
{
    // Required rather than tidy: the watcher belongs to the editor and outlives this component, so
    // a watch left registered would call into a destroyed object on the next tick.
    watcher.unwatchAll(this);
}

void WaveformDisplayComponent::refreshCycleFromState()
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

    // The volume entry's count is the one that decides how many partials exist; a phase without a
    // volume is silent anyway, so asking both and taking the smaller would answer the same question
    // twice.
    WaveformReconstruction::reconstruct(volumes, phases, domainState.getActiveCount(volumeHandle), cycle);
    cyclePeak = WaveformReconstruction::peakOf(cycle);

    repaint();
}

void WaveformDisplayComponent::paint(juce::Graphics& g)
{
    // Background and outline first, from the PanelConfig this block is drawn as. Chained rather than
    // reimplemented so the block's frame cannot drift from every other panel's.
    PanelComponent::paint(g);

    // getContentBounds() rather than getLocalBounds(): the padding band is what keeps a
    // full-amplitude peak stroked whole instead of sliced in half by the border. Starting below
    // getContentTop() is a no-op while this panel is headerless -- it is here so giving it a header
    // later cannot quietly draw the trace behind one.
    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop()));

    if (content.getWidth() <= 0 || content.getHeight() <= 0)
        return;

    const auto plot = content.toFloat();
    const float centreY = plot.getCentreY();
    const float halfHeight = plot.getHeight() * 0.5f;

    // A silent patch draws a flat centre line rather than dividing by zero. Any positive divisor
    // gives that same line for an all-zero cycle, so 1 is a placeholder for a number that cannot
    // matter -- not a fallback scale.
    const float divisor = cyclePeak > 0.0f ? cyclePeak : 1.0f;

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

    // Clipped to the content box rather than to the border box: nothing here can legitimately
    // overflow in normalised mode, so this is a guard against a future scale mode rather than a
    // routine part of drawing the trace.
    juce::Graphics::ScopedSaveState saved(g);
    g.reduceClipRegion(content);

    const auto& traceRole = ConfigFactory::getInstance().getStateColorConfig(config.getTraceKey());
    g.setColour(ColorManager::getInstance().get(traceRole.getBase()));
    g.strokePath(trace, juce::PathStrokeType(config.getTraceThickness(), juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
}
