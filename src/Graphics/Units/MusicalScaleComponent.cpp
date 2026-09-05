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
    keyLabel = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "KEY");
    scaleLabel = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "SCALE");

    keyMenu = std::make_unique<MenuDropdownComponent>(config.getMenuKey(), buildKeyNodes(), "0");
    scaleMenu = std::make_unique<MenuDropdownComponent>(config.getMenuKey(), buildScaleNodes(),
                                                        scaleLeafId(MusicalScale::Off, 0));

    // "COARSE PITCH" rather than a symbol or an abbreviation: the toggle has the unit's whole
    // content width, which is what the full-width third row bought, so there is no reason to
    // shorten it into something a reader has to decode.
    coarseToggle = std::make_unique<ButtonTextComponent>(config.getToggleKey(), "COARSE PITCH");

    addAndMakeVisible(keyLabel.get());
    addAndMakeVisible(scaleLabel.get());
    addAndMakeVisible(keyMenu.get());
    addAndMakeVisible(scaleMenu.get());
    addAndMakeVisible(coarseToggle.get());

    keyHandle = domainState.resolve(DomainStateConfigs::oscScaleKeyID);
    scaleHandle = domainState.resolve(DomainStateConfigs::oscScaleTypeID);
    modeHandle = domainState.resolve(DomainStateConfigs::oscScaleModeID);
    coarseHandle = domainState.resolve(DomainStateConfigs::oscScaleCoarseID);

    jassert(keyHandle.isValid() && scaleHandle.isValid()
                && modeHandle.isValid() && coarseHandle.isValid());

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

    // Seeded before the watches are registered, because a watch never fires on registration -- it
    // starts from the entry's current version and reports the NEXT change. Without this, a unit
    // rebuilt over an already-chosen scale would open showing Off.
    refreshFromState();

    watcher.watch(this, keyHandle, watchDivisor, [this] { refreshFromState(); });
    watcher.watch(this, scaleHandle, watchDivisor, [this] { refreshFromState(); });
    watcher.watch(this, modeHandle, watchDivisor, [this] { refreshFromState(); });
    watcher.watch(this, coarseHandle, watchDivisor, [this] { refreshFromState(); });
}

MusicalScaleComponent::~MusicalScaleComponent()
{
    // Required rather than tidy: the watcher belongs to the editor and outlives this component, so
    // a watch left registered would call into a destroyed object on the next tick.
    watcher.unwatchAll(this);
}

//==============================================================================

std::vector<MenuNode> MusicalScaleComponent::buildScaleNodes()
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
            rotationNodes.push_back({ MusicalScale::modeName(asScale, mode),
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
    keyMenu->setSelectedId(juce::String(juce::roundToInt(domainState.get(keyHandle, 0))));

    const auto scale = (MusicalScale::Scale) juce::roundToInt(domainState.get(scaleHandle, 0));
    const int rotations = MusicalScale::modeCount(scale);

    // The stored rotation is wrapped rather than trusted, for the same reason the model wraps it:
    // one range is declared across every collection, so a value chosen on a seven-rotation
    // collection survives a switch to a five-rotation one and would otherwise name no leaf at all.
    const int mode = ((juce::roundToInt(domainState.get(modeHandle, 0)) % rotations) + rotations) % rotations;

    scaleMenu->setSelectedId(scaleLeafId(scale, mode));

    coarseToggle->setToggleState(domainState.get(coarseHandle, 0) >= 0.5f, juce::dontSendNotification);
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

    const auto placeMenuRow = [this](juce::Rectangle<int> row, TextLabelStaticComponent& label,
                                     MenuDropdownComponent& menu)
    {
        // Never wider than the row itself: a label width authored past the unit's own content would
        // otherwise leave the menu a negative width, which reads as a missing control rather than
        // as a cramped one.
        label.setBounds(row.removeFromLeft(juce::jmin(row.getWidth(), config.getLabelWidth())));
        menu.setBounds(row);
    };

    placeMenuRow(rowAt(0), *keyLabel, *keyMenu);
    placeMenuRow(rowAt(1), *scaleLabel, *scaleMenu);

    // Given the whole row, and it narrows itself: the toggle carries a margin whose sides are wide,
    // so the box it paints sits inset while its bounds still cover the row. That is the box model's
    // own division of labour -- a distance is spacing, and the component being spaced owns it -- and
    // it is why this line needs no band-narrowing helper of the kind the output module has.
    coarseToggle->setBounds(rowAt(2));
}
