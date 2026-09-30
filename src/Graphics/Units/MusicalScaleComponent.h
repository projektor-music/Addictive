/*
  ==============================================================================

    MusicalScaleComponent.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <optional>
#include <vector>

#include "Core/MusicalScale/MusicalScale.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/Interactive/MenuNode.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Units/MusicalScaleConfig.h"

//==============================================================================
/**
    The per-oscillator musical scale unit: which key an oscillator is tuned to, which interval
    collection and rotation its pitches are corrected into, and whether continuous coarse pitch is
    corrected along with them.

    It lives in Graphics/Units/ rather than beside one generator because every future oscillator type
    needs the same three settings -- the reasoning that moved the output module here.

    **Two controls, not three: Scale and Mode share one nested menu, and Key gets its own.** A
    collection with several rotations is a folder that opens them; one with a single rotation is a
    leaf. That is what removes the need for a disabled Mode control entirely -- there is no dead
    state to draw, because a one-rotation collection is simply not a folder. The data model stays
    three separate values, so nothing about a future per-axis "set every oscillator's key" action is
    affected; only the presentation merges. Rejected: three separate selectors, which is the literal
    shape the vision specifies -- four controls in 200x60 alongside the toggle is tight, and Mode
    then needs a real dead state. Rejected: a flat named-scale list (Major, Minor, Dorian...), which
    is what most synths do and which throws the orthogonal structure away.

    **"Off" is the first scale entry and the default.** The unit does nothing until the user picks a
    collection. Chromatic is absent on purpose: in a 12-TET plugin it admits every pitch, which is
    exactly what Off does, and two entries a user cannot tell apart is worse than one. The Key
    selector stays live while Off rather than being greyed, for the same no-dead-controls reason the
    nested menu exists.

    **A scale leaf's id encodes both axes as "<scale>:<mode>"** -- "1:5" is Diatonic Aeolian, "0:0"
    is Off. One selection has to set two domain-state entries and a menu hands back exactly one leaf
    id, so the id carries both. A single-rotation collection's leaf is "<scale>:0". Opening a folder
    is navigation and never selects, which is the menu's own documented rule and the right one.

    Layout: three rows that are equal thirds of the unit's own padded content, so the pitch matches
    the tuning unit stacked below it BY CONSTRUCTION rather than by two numbers kept equal by hand.
    All three rows are a descriptor and a control, so the two toggles begin exactly where the two
    menus above them do -- the descriptor column is what every row shares, and lining the controls up
    on it is what makes the unit read as one stack rather than as two menus with a bar under them.
    The third row's control band is split evenly between the two toggles.

    **The two toggles are LOCKS, not bypasses: lit means the control above is corrected by the
    scale.** "Coarse" decides whether continuous coarse pitch is folded into the snap; "Freq" decides
    whether the played note keeps the pitch the scale gave it while frequencyOffset spreads the
    partials above it. Both default lit. The row is labelled "Lock" for that reason -- "Bypass" over a
    lit-means-corrected toggle reads backwards, and a control whose label and colour disagree is
    worse than either choice made consistently.

    All five values are domain state read by POLLING, exactly as the output module reads its mute and
    invert: the three controls are seeded from the registry before the watches are registered, then
    refreshed on the watch. There is no listener, by design -- domain state has no push notification,
    because marshalling one to the message thread would allocate on whatever thread wrote it.

    `domainState` and `watcher` are held by reference and must outlive this component.
*/
class MusicalScaleComponent  : public BaseComponent
{
public:
    /**
        Resolves `key`'s config, builds all seven children, binds them to their domain-state entries
        and seeds them from the registry's current values.

        All five handles are resolved here and kept, which is what the registry's contract asks for:
        resolve() is message-thread only and is the one function on it that hashes and compares a
        string, so resolving per selection or per poll would put that on a path running at
        interaction rate.

        Throws if `key` was never registered. Asserts if any of the five domain-state entries is
        missing, which is a build-time mistake rather than a runtime one.

        @param key                   Which MusicalScaleConfig to draw and lay out from.
        @param domainStateReference  Where the five values are read and written. Must outlive this.
        @param watcherReference      How outside writes are noticed. Must outlive this.
    */
    MusicalScaleComponent(ConfigKeys::MusicalScaleType key,
                          DomainStateRegistry& domainStateReference,
                          DomainStateWatcher& watcherReference);

    /** Unregisters every watch. Required: the watcher outlives this component. */
    ~MusicalScaleComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /** The unit's authored width, or nullopt if that axis flexes. Passthrough to the config. */
    [[nodiscard]] std::optional<int> getFixedWidth() const override { return config.getFixedWidth(); }

    /** The unit's authored height, or nullopt if that axis flexes. Passthrough to the config. */
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /** The band inside the unit's border that its three rows are laid out within. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override
    {
        return config.getPaddingKey();
    }

    /**
        The scale menu's whole node tree: `Off` first, then one entry per collection.

        A collection with several rotations becomes a FOLDER whose children are its rotations; one
        with a single rotation becomes a LEAF, so no folder ever holds exactly one child. Both facts
        are driven off MusicalScale::modeCount(), so adding a collection cannot produce a folder with
        one child or a leaf that hides six rotations.

        Every leaf's id is "<scale>:<mode>", the encoding the selection handler parses.

        Static and public because it is a pure function of the model rather than of this instance:
        it lets the menu's shape be asserted directly, where a dropdown vends no view of its tree.

        Every rotation is named for the note it starts on given `key`. Takes the key rather than
        reading it, so the one caller that rebuilds these decides when that read happens -- a builder
        reading state would build from whatever the entry held at the moment it ran rather than from
        the value that triggered the rebuild.

        @param key The scale's key, 0..11.
    */
    [[nodiscard]] static std::vector<MenuNode> buildScaleNodes(int key);

    /** The key menu's twelve entries, each id its own 0..11 index and each label its note name. */
    [[nodiscard]] static std::vector<MenuNode> buildKeyNodes();

    /** The scale-menu leaf id encoding `scale` and `mode`, as "<scale>:<mode>". */
    [[nodiscard]] static juce::String scaleLeafId(MusicalScale::Scale scale, int mode);

private:
    /**
        Pushes all three controls back to what the registry currently holds.

        Called from the watches, and once from the constructor as the seed. Writes nothing back:
        the dropdowns' programmatic setter does not fire onSelect, and the toggle is set with
        dontSendNotification, so a refresh cannot loop into a write.
    */
    void refreshFromState();

    /**
        Applies a scale-menu leaf id, writing BOTH the collection and the rotation.

        A no-op for an id that does not parse, which no leaf this class builds can produce -- it is
        here so a malformed id from anywhere reaches the registry as nothing rather than as zero.

        @param id  A leaf id of the form "<scale>:<mode>".
    */
    void applyScaleSelection(const juce::String& id);

    const MusicalScaleConfig& config;

    /**
        Held so the toggles and menus have somewhere to write and something to be refreshed from.

        `domainState` is the only write path and `watcher` the only read path -- there is
        deliberately no third route to any of the five values.
    */
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    // Resolved once in the constructor and kept for this component's life. Handles cannot be
    // invalidated: the registry's entry set is fixed at its construction.
    DomainStateRegistry::Handle keyHandle;
    DomainStateRegistry::Handle scaleHandle;
    DomainStateRegistry::Handle modeHandle;
    DomainStateRegistry::Handle coarseHandle;
    DomainStateRegistry::Handle freqOffsetHandle;

    // The key the scale menu's labels were built for. Seeded to a value no key can hold, so the
    // first refresh always rebuilds rather than depending on what the constructor happened to read.
    int labelledKey = -1;

    std::unique_ptr<TextLabelStaticComponent> keyLabel;
    std::unique_ptr<TextLabelStaticComponent> scaleLabel;
    std::unique_ptr<TextLabelStaticComponent> lockLabel;

    // Built in this order and never reordered: a test reaching them has only position to go on,
    // since a dropdown vends no identity of its own.
    std::unique_ptr<MenuDropdownComponent> keyMenu;
    std::unique_ptr<MenuDropdownComponent> scaleMenu;

    // Built left to right, which is the order they are laid out in. A test reaching them sorts by
    // position rather than trusting this, since nothing enforces it.
    std::unique_ptr<ButtonTextComponent> coarseToggle;
    std::unique_ptr<ButtonTextComponent> frequencyToggle;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MusicalScaleComponent)
};
