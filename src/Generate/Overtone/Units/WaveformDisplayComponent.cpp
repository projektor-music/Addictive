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

namespace
{
    // Phosphor (regular) private-use-area codepoint: a downward caret, the same family the preset
    // browser's back/forward arrows come from (see res/Fonts/Icon.otf).
    constexpr juce::juce_wchar iconCaretDown = 0xE136;

    // Leaf ids for the options menu. Stable strings rather than positional indices, because an index
    // means nothing once a second group is added above this one and every row moves.
    const juce::String scaleNormalisedId = "scale.normalised";
    const juce::String scaleAbsoluteId   = "scale.absolute";
}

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

    optionsButton = std::make_unique<ButtonIconComponent>(config.getOptionsButtonKey(),
                                                          juce::String::charToString(iconCaretDown));
    optionsButton->onClick = [this] { toggleOptionsMenu(); };
    addAndMakeVisible(*optionsButton);

    optionsMenu = std::make_unique<MenuListComponent>(
        ConfigFactory::getInstance().getMenuDropdownConfig(config.getMenuKey()));

    optionsMenu->setNodes(buildMenuNodes(), [this](const juce::String& id, bool)
    {
        // Ids rather than row positions, so adding a group above Scale cannot silently reassign
        // what a row does. An unrecognised id is ignored rather than defaulted to a mode: a menu
        // gaining an entry nobody wired up should do nothing, not change the picture.
        if (id == scaleNormalisedId)
            setScaleMode(ScaleMode::Normalised);
        else if (id == scaleAbsoluteId)
            setScaleMode(ScaleMode::Absolute);

        optionsMenu->hide();
    });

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

void WaveformDisplayComponent::setScaleMode(const ScaleMode mode)
{
    if (scaleMode == mode)
        return;

    scaleMode = mode;

    // Only the divisor changed, so nothing is reconstructed here -- the cycle is the same data drawn
    // against a different reference.
    repaint();
}

std::vector<MenuNode> WaveformDisplayComponent::buildMenuNodes() const
{
    MenuNode scale;
    scale.label = "Scale";
    scale.children = {
        { "Normalised", scaleNormalisedId },
        { "Absolute",   scaleAbsoluteId   }
    };

    return { scale };
}

void WaveformDisplayComponent::toggleOptionsMenu()
{
    if (optionsMenu->isShowing())
    {
        optionsMenu->hide();
        return;
    }

    // Pushed on every open rather than kept in sync from every writer: this is the one moment the
    // list needs it, so no path can change the mode without the next opening showing the tick
    // against the right row.
    optionsMenu->setSelectedId(scaleMode == ScaleMode::Absolute ? scaleAbsoluteId : scaleNormalisedId);

    // Anchored on the BUTTON rather than on this block, so the list opens beneath the thing that was
    // clicked. showFor() handles reparenting onto the top-level component, positioning and
    // outside-click dismissal -- and refuses outright when the anchor has no parent, which is the
    // state during construction and in the headless screenshot harness.
    optionsMenu->showFor(*optionsButton, optionsButton->getLocalBounds());
}

void WaveformDisplayComponent::resized()
{
    // Top-right, and against the BORDER box rather than the content box -- so it sits inside the
    // padding band, held off the frame only by its own margin. The padding is there to keep a
    // full-amplitude peak from being clipped, and the button is not part of the trace, so there is
    // nothing for it to be held clear of.
    const auto border = getBorderBounds();
    const int size = config.getOptionsButtonSize();
    optionsButton->setBounds(border.getRight() - size, border.getY(), size, size);

    // Chained last, as PanelComponent requires: its child-visibility pass reads the position this
    // method has just set, and running it first would hide a button still sitting at y = 0.
    PanelComponent::resized();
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

    // Clipped to the content box, and in absolute mode this is load-bearing rather than defensive:
    // a patch louder than the reference genuinely draws past the box, and the clip is the only thing
    // between that and the trace painting over its neighbours in the row.
    juce::Graphics::ScopedSaveState saved(g);
    g.reduceClipRegion(content);

    const auto& traceRole = ConfigFactory::getInstance().getStateColorConfig(config.getTraceKey());
    g.setColour(ColorManager::getInstance().get(traceRole.getBase()));
    g.strokePath(trace, juce::PathStrokeType(config.getTraceThickness(), juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
}
