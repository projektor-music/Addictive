/*
  ==============================================================================

    MusicalScaleComponent.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MusicalScaleComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Util/Constants.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Units/TuningComponent.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    // How often the watches read their entries, as a divisor of the watcher's own ~60 Hz tick. Four
    // gives roughly 15 Hz, which is what the output module's toggles use and for the same reason: a
    // selector is not a meter, and the only latency this buys is between an outside write and a
    // menu's text changing.
    constexpr int watchDivisor = 4;

    // How many rows the unit divides its content into. Three, and taken as a division rather than as
    // an authored row height, so the pitch matches the tuning unit's own three-row left column by
    // construction rather than by two numbers kept equal by hand.
    constexpr int rowCount = 3;
}

//==============================================================================

MusicalScaleComponent::MusicalScaleComponent(const ConfigKeys::MusicalScaleType key,
                                             DomainStateRegistry& domainStateReference,
                                             DomainStateWatcher& watcherReference)
    : config(ConfigFactory::getInstance().getMusicalScaleConfig(key)),
      domainState(domainStateReference),
      watcher(watcherReference)
{
    ManualAnchor::set(*this, ManualAnchors::musicalScale);

    keyLabel = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "Key");
    scaleLabel = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "Scale");
    lockLabel = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "Lock");

    keyHandle = domainState.resolve(DomainStateConfigs::oscScaleKeyID);

    keyMenu = std::make_unique<MenuDropdownComponent>(config.getMenuKey(), buildKeyNodes(), "0");
    scaleMenu = std::make_unique<MenuDropdownComponent>(config.getMenuKey(),
                                                        buildScaleNodes(juce::roundToInt(domainState.get(keyHandle, 0))),
                                                        scaleLeafId(MusicalScale::Off, 0));
    keyMenu->setTitle("Key");
    ManualAnchor::set(*keyMenu, DomainStateConfigs::oscScaleKeyID);
    scaleMenu->setTitle("Scale");
    ManualAnchor::set(*scaleMenu, DomainStateConfigs::oscScaleTypeID);

    // "Coarse" and "Freq" name the two tuning fields these lock, which is how a reader connects a
    // toggle here to the control it governs in the tuning unit directly below. They were one
    // full-width "COARSE PITCH" until the row gained a descriptor column and a second toggle; half
    // of the remaining band does not fit that string, and abbreviating to something a reader has to
    // decode would have been the worse of the two ways to make it fit.
    coarseToggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Coarse");
    frequencyToggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "Freq");
    ManualAnchor::set(*coarseToggle, DomainStateConfigs::oscScaleCoarseID);
    ManualAnchor::set(*frequencyToggle, DomainStateConfigs::oscScaleFreqOffsetID);

    addAndMakeVisible(keyLabel.get());
    addAndMakeVisible(scaleLabel.get());
    addAndMakeVisible(lockLabel.get());
    addAndMakeVisible(keyMenu.get());
    addAndMakeVisible(scaleMenu.get());
    addAndMakeVisible(coarseToggle.get());
    addAndMakeVisible(frequencyToggle.get());

    scaleHandle = domainState.resolve(DomainStateConfigs::oscScaleTypeID);
    modeHandle = domainState.resolve(DomainStateConfigs::oscScaleModeID);
    coarseHandle = domainState.resolve(DomainStateConfigs::oscScaleCoarseID);
    freqOffsetHandle = domainState.resolve(DomainStateConfigs::oscScaleFreqOffsetID);

    jassert(keyHandle.isValid() && scaleHandle.isValid() && modeHandle.isValid()
                && coarseHandle.isValid() && freqOffsetHandle.isValid());

    // set() is the only write path, here and everywhere: storage is private specifically so that
    // stays true, because one choke point is what keeps undo a later one-function change.
    keyMenu->onSelect = [this](const juce::String& id)
    {
        domainState.set(keyHandle, 0, (float) id.getIntValue());
    };

    scaleMenu->onSelect = [this](const juce::String& id) { applyScaleSelection(id); };

    coarseToggle->onToggle = [this](const bool on)
    {
        domainState.set(coarseHandle, 0, on ? 1.0f : 0.0f);
    };

    frequencyToggle->onToggle = [this](const bool on)
    {
        domainState.set(freqOffsetHandle, 0, on ? 1.0f : 0.0f);
    };

    // Seeded before the watches are registered, because a watch never fires on registration -- it
    // starts from the entry's current version and reports the NEXT change. Without this, a unit
    // rebuilt over an already-chosen scale would open showing Off.
    refreshFromState();

    watcher.watch(this, keyHandle, watchDivisor, [this] { refreshFromState(); });
    watcher.watch(this, scaleHandle, watchDivisor, [this] { refreshFromState(); });
    watcher.watch(this, modeHandle, watchDivisor, [this] { refreshFromState(); });
    watcher.watch(this, coarseHandle, watchDivisor, [this] { refreshFromState(); });
    watcher.watch(this, freqOffsetHandle, watchDivisor, [this] { refreshFromState(); });
}

MusicalScaleComponent::~MusicalScaleComponent()
{
    // Required rather than tidy: the watcher belongs to the editor and outlives this component, so
    // a watch left registered would call into a destroyed object on the next tick.
    watcher.unwatchAll(this);
}

//==============================================================================

std::vector<MenuNode> MusicalScaleComponent::buildScaleNodes(const int key)
{
    std::vector<MenuNode> nodes;

    for (int scale = MusicalScale::Off; scale <= MusicalScale::WholeTone; ++scale)
    {
        const auto asScale = (MusicalScale::Scale) scale;
        const int rotations = MusicalScale::modeCount(asScale);

        // A single-rotation collection is a LEAF, not a folder holding one child -- which is what
        // removes the vision's "Mode is disabled for these two scales" dead state entirely. Driven
        // off modeCount() rather than off a hand-kept list, so adding a collection cannot produce a
        // folder with one child.
        if (rotations <= 1)
        {
            nodes.push_back({ MusicalScale::scaleName(asScale), scaleLeafId(asScale, 0), {} });
            continue;
        }

        std::vector<MenuNode> rotationNodes;
        rotationNodes.reserve((size_t) rotations);

        for (int mode = 0; mode < rotations; ++mode)
            rotationNodes.push_back({ MusicalScale::modeName(asScale, mode, key),
                                      scaleLeafId(asScale, mode), {} });

        // A folder's own id is empty. Nothing selects a folder -- opening one is navigation -- so an
        // id on it would be a value no path can ever report.
        nodes.push_back({ MusicalScale::scaleName(asScale), {}, std::move(rotationNodes) });
    }

    return nodes;
}

std::vector<MenuNode> MusicalScaleComponent::buildKeyNodes()
{
    std::vector<MenuNode> nodes;

    // Ids are the stored index rather than the note name, so renaming a key -- flats instead of
    // sharps, say -- cannot change what a preset means.
    for (int key = 0; key < (int) Constants::semitonesPerOctave; ++key)
        nodes.push_back({ MusicalScale::keyName(key), juce::String(key), {} });

    return nodes;
}

juce::String MusicalScaleComponent::scaleLeafId(const MusicalScale::Scale scale, const int mode)
{
    return juce::String((int) scale) + ":" + juce::String(mode);
}

//==============================================================================

void MusicalScaleComponent::applyScaleSelection(const juce::String& id)
{
    const int separator = id.indexOfChar(':');

    // A no-op rather than a write of zero. No leaf this class builds can produce an unparseable id,
    // so this only fires if something else hands one in -- and silently selecting Off would be a
    // worse answer than doing nothing.
    if (separator <= 0)
        return;

    domainState.set(scaleHandle, 0, (float) id.substring(0, separator).getIntValue());
    domainState.set(modeHandle, 0, (float) id.substring(separator + 1).getIntValue());
}

void MusicalScaleComponent::refreshFromState()
{
    // All four values are pushed however few entries changed, the way the output module refreshes
    // both its toggles: the reads cost nothing beside the repaint one of them may cause, and one
    // function that always tells the whole truth is easier to reason about than three that each
    // tell a third of it.
    const int key = juce::roundToInt(domainState.get(keyHandle, 0));

    // Rebuilt only when the key actually moved: setNodes() throws every row away, and doing that on
    // a 15 Hz poll would close an open menu under the pointer. Before the setSelectedId() calls,
    // because setNodes() can clear the selection and those calls are what put it back.
    if (key != labelledKey)
    {
        labelledKey = key;
        scaleMenu->setNodes(buildScaleNodes(key));
    }

    keyMenu->setSelectedId(juce::String(key));

    const auto scale = (MusicalScale::Scale) juce::roundToInt(domainState.get(scaleHandle, 0));
    const int rotations = MusicalScale::modeCount(scale);

    // The stored rotation is wrapped rather than trusted, for the same reason the model wraps it:
    // one range is declared across every collection, so a value chosen on a seven-rotation
    // collection survives a switch to a five-rotation one and would otherwise name no leaf at all.
    const int mode = ((juce::roundToInt(domainState.get(modeHandle, 0)) % rotations) + rotations) % rotations;

    scaleMenu->setSelectedId(scaleLeafId(scale, mode));

    coarseToggle->setToggleState(domainState.get(coarseHandle, 0) >= 0.5f, juce::dontSendNotification);
    frequencyToggle->setToggleState(domainState.get(freqOffsetHandle, 0) >= 0.5f, juce::dontSendNotification);
}

//==============================================================================

void MusicalScaleComponent::paint(juce::Graphics& g)
{
    // Filled before the outline so the stroke sits on top of its own edge rather than being half
    // covered by it. Both use getBorderBounds(), so the fill lands exactly inside the box the
    // outline draws -- and never in the margin, which fillAll() would have flooded. The same pair
    // the tuning unit below draws, which is what makes the two read as one stack.
    const auto& background = ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey());
    g.setColour(ColorManager::getInstance().get(background.getBase()));
    g.fillRect(getBorderBounds());

    const auto& outline = ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey());
    g.setColour(ColorManager::getInstance().get(outline.getBase()));
    g.drawRect(getBorderBounds());
}

void MusicalScaleComponent::resized()
{
    const auto content = getContentBounds();

    // Row edges are derived from the content's full height rather than by removing a fixed row
    // height three times. Integer division would otherwise strand a pixel at the bottom, making the
    // last row's outer inset differ from the first's by one -- the same derivation the tuning unit's
    // left column uses, which is what makes the two units share a pitch rather than merely agree
    // about a number.
    const auto rowAt = [&content](const int index)
    {
        const int top    = (content.getHeight() * index)       / rowCount;
        const int bottom = (content.getHeight() * (index + 1)) / rowCount;

        return juce::Rectangle<int>(content.getX(), content.getY() + top,
                                    content.getWidth(), bottom - top);
    };

    // The descriptor column every row shares. Taking it off the left is what puts all three
    // controls on one left edge, so the two toggles begin exactly where the two menus above do.
    //
    // TuningComponent's band, not this unit's own: the two are stacked and drawn as one column, so
    // the split belongs to the pitch stack rather than to either unit. Never wider than the row
    // itself -- a band wider than this unit's own content would leave the control a negative width,
    // which reads as a missing control rather than as a cramped one.
    const auto takeControlBand = [content](juce::Rectangle<int>& row, TextLabelStaticComponent& label)
    {
        const int band = TuningComponent::labelBandWidth(content.getWidth());

        label.setBounds(row.removeFromLeft(juce::jmin(row.getWidth(), band)));
    };

    auto keyRow = rowAt(0);
    takeControlBand(keyRow, *keyLabel);
    keyMenu->setBounds(keyRow);

    auto scaleRow = rowAt(1);
    takeControlBand(scaleRow, *scaleLabel);
    scaleMenu->setBounds(scaleRow);

    // The two toggles split what is left of their row evenly. A division rather than an authored
    // width, for the same reason the three rows are: the pair has to fill the control band exactly,
    // and two numbers that must sum to it are two numbers that can drift apart from it.
    auto lockRow = rowAt(2);
    takeControlBand(lockRow, *lockLabel);

    coarseToggle->setBounds(lockRow.removeFromLeft(lockRow.getWidth() / 2));
    frequencyToggle->setBounds(lockRow);
}
