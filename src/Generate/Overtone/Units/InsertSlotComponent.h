/*
  ==============================================================================

    InsertSlotComponent.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Generate/Overtone/Inserts/HarmonicChainState.h"
#include "Generate/Overtone/Inserts/InsertLibrary.h"
#include "Generate/Overtone/Units/InsertSlotConfig.h"

#include "Graphics/Components/General/FloatingLayerComponent.h"

#include "Modulation/ModulationUiState.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

#include <array>
#include <memory>

//==============================================================================
/**
    One of the chain's five insert slots: either an empty "+" dummy, or an effect's compact face.

    **Empty is PAINTED, not built.** An empty slot has no child components at all -- it draws a
    fixed-size square with a "+" in it, and opens the effect picker when clicked. That is the same
    call the strip made for its placeholders, and it earns its place twice over here: there is
    nothing to destroy when an effect is placed, and there is no invisible control for a click to
    land on.

    **An empty slot does not paint its own panel either**, so the square is the object and the slot's
    rectangle is an invisible positioning box. Drawing the panel's background and outline around a
    small square would be a box inside a box, and the rectangle changes aspect ratio with the window
    where the square does not.

    **The whole slot stays clickable regardless**, which is deliberate rather than an oversight: a
    24px target inside a 176px slot would be worse to hit than what the square replaced, and an empty
    slot has nothing else to click for the surrounding area to collide with.

    **The occupied face is three bands: header, preview, depth row.** The header carries the effect's
    name, its bypass, its pop-out, its slot menu and its remove button; the preview is the effect's own picture of
    what it is doing; the depth row is a toggle and a draggable amount per supported target, across the
    bottom. The preview absorbs every pixel of slack, because it is the only band whose usefulness
    grows with height.

    **Each toggle sits beside its own amount**, sharing one outline line with it, so a target reads as
    one control rather than a switch in one place and its value in another.

    **A target the occupying effect cannot reach is painted too**, as a dim label in the depth row
    with no toggle and no field. That is what "greyed and non-interactive"
    means here, and it is stronger than disabling a widget would be: there is no component, so there
    is nothing to click. It is also the only shape available -- nothing in the widget library has a
    disabled state, and adding one for three labels would be a cross-cutting change to every config
    that has colours.

    **A toggle earns its place over simply setting a depth to zero because it PRESERVES the depth**:
    an A/B on a target returns the exact value the user set. The depth is an APVTS parameter and
    binds straight to its field; the toggle is domain state and is therefore polled through a watch.

    **The preview band is a click target, and a pop-out button sits in its top-right corner.** The
    band keeps the click; the button exists because the keyboard cannot click a band, and the
    developer wants keyboard navigation to reach the editor through a button.

    **The header's close button REMOVES THE EFFECT, it does not close the panel.** PanelComponent
    wires the header's close to its own close(), which under a non-editor parent detaches and deletes
    the panel -- which would destroy this slot rather than empty it. The constructor rewires it, and
    that rewiring is load-bearing rather than tidy.

    Fixed on neither axis, and that is a contract the strip depends on: a slot's size is derived by
    the strip dividing what is left of the bar after its gutters.

    All five references are held for this object's lifetime and must outlive it.
*/
class InsertSlotComponent  : public PanelComponent
{
public:
    /**
        Resolves `key`'s config, passes its panel key up to the base class, and builds whichever face
        the block's current occupant calls for.

        Takes one key, not two: the PanelConfig the base class needs is reached through
        InsertSlotConfig::getPanelKey(), the same way the locked slot does it.

        Throws if `key` was never registered.

        @param key         Which insert-slot style to draw.
        @param blockIndex  Which of the chain's blocks this slot shows. Out-of-range renders empty.
        @param chain       The chain's topology. Every write this slot makes goes through it.
        @param registry    Holds the depth parameters the fields bind to.
        @param domainState Resolved for the two entries this slot watches.
        @param watcher     Learns about outside changes -- a preset load, or another view of the
                           same block.
        @param library     What the picker offers and how an occupant is described. Held by
                           reference, so a caller may pass the shipping library or a test one.
        @param floatingLayer Where an expanded editor is opened, or nullptr for a slot with nowhere
                           to open one -- a screenshot entry, or a case that is not testing the
                           expanded editor. A click in such a slot's preview band does nothing.
    */
    InsertSlotComponent(ConfigKeys::InsertSlotType key,
                        int blockIndex,
                        HarmonicChainState& chain,
                        ParameterRegistry& registry,
                        DomainStateRegistry& domainState,
                        DomainStateWatcher& watcher,
                        const InsertLibrary& library,
                        FloatingLayerComponent* floatingLayer = nullptr,
                        ModulationUiState* modulation = nullptr,
                        int generator = 0);

    ~InsertSlotComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    /**
        Opens the picker when the slot is empty, or the occupant's expanded editor from a click in
        the preview band.
    */
    void mouseUp(const juce::MouseEvent& event) override;

    /** Opens the picker when empty; an occupied slot does nothing, since its pop-out button opens the editor. */
    bool activate() override;

    /** Draws the empty state's square and "+" in `square`, in the hover colour when `hovered`, for any surface that adds something. */
    static void paintDummySquare(juce::Graphics& g, juce::Rectangle<int> square, const InsertSlotConfig& config,
                                 bool hovered = false);

    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    /** Opens the move menu, as a right click on the header does. */
    bool activateAlternative() override;

    /**
        The slot's own padding, overriding the PanelConfig's.

        Same override, for the same reason, as the locked slot's: a panel's padding is the gap below
        its header strip, where this is the band the three columns are laid out within.
    */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override
    {
        return config.getPaddingKey();
    }

    /** Which block this slot shows. Fixed for its lifetime. */
    [[nodiscard]] int getBlockIndex() const noexcept { return block; }

    /** Whether the slot currently draws its dummy rather than an effect's face. */
    [[nodiscard]] bool isEmpty() const noexcept { return occupant == HarmonicChainState::emptyOccupant; }

    /**
        The square an empty slot draws, centred in the slot's own rectangle.

        Its size is fixed and its position is the slot's centre, so this is the one place the
        "invisible positioning box" idea is expressed. Also the picker's anchor, which is what makes
        the menu open beside a small button rather than flush with the slot's top edge at the slot's
        width.

        Meaningful whether or not the slot is empty -- an occupied slot simply does not draw it.
        Empty before the component has been given bounds.
    */
    [[nodiscard]] juce::Rectangle<int> getDummyBounds() const;

    /**
        The square a slot occupying `slotBounds` would draw, of side `squareSize`.

        Pure and static so the strip can ask where a slot's square lands without reaching into the
        slot's own transform or waiting for it to be laid out -- the flow runs are rebuilt from the
        same rectangles the slots are placed from, and a dragged slot must not drag the flow with it.

        @param slotBounds The slot's whole rectangle, in whatever space the caller works in.
        @param squareSize The side of the square, from InsertSlotConfig::getDummySquareSize().
    */
    [[nodiscard]] static juce::Rectangle<int> dummyBoundsIn(juce::Rectangle<int> slotBounds, int squareSize);

    /**
        The band the occupying effect's preview is drawn in, and the rectangle a click opens the
        expanded editor from.

        Between the header and the depth row, inside the slot's padding. Empty when the slot is
        empty, and empty before the component has been given bounds.

        Exposed because it is the slot's whole outward surface now: what a test can assert about the
        face is where this band is, and whether a click inside it opens an editor.
    */
    [[nodiscard]] juce::Rectangle<int> getPreviewBounds() const;

    /**
        The row the depth fields sit in, across the bottom of the face.

        Its height is the config's depthHeight; it is taken off the BOTTOM of the content band so
        the preview absorbs every pixel of slack rather than the row growing with the slot. It
        shortens only where the band is too short to leave the preview its configured minimum.

        Empty when the slot is empty, and empty before the component has been given bounds.
    */
    [[nodiscard]] juce::Rectangle<int> getDepthRowBounds() const;

private:
    /**
        Rebuilds the whole face from the block's current occupant.

        Destroys and rebuilds rather than reconfiguring: which columns exist at all depends on the
        effect, so a reconfigure would have to add and remove children anyway. Called on every
        occupant change, which is rare and always a user action or a preset load.
    */
    void rebuildFace();

    /** Pushes the three toggles, the bypass and the bypassed dimming back to what the chain currently holds. */
    void refreshTogglesFromState();

    /** Opens the effect list, anchored on the dummy square so it opens beside it rather than over it. */
    void openPicker();

    /**
        Opens the slot menu under the header: Move Left, Move Right, Phase Cycles when the effect has it,
        and Detach when it has an expanded editor; a second call hides it.

        The two moves are always present and simply do nothing at the ends of the chain, rather than
        being hidden there -- a menu whose contents change position by position is harder to learn
        than one that is always the same shape.
    */
    void openSlotMenu();

    /** Opens the expanded editor if needed and detaches it into its own OS window. */
    void detachExpandedEditor();

    /**
        Opens this block's effect in a floating window, or raises the one already open.

        Raising rather than spawning a second is what the layer's owner lookup is for -- the slot
        keeps no window pointer of its own, so there is nothing to invalidate when its face is
        rebuilt or when the user closes the window behind its back.
    */
    void openExpandedEditor();

    /** Closes this slot's editor, if it has one open. Called whenever the occupant changes. */
    void closeExpandedEditor();

    /**
        Column `index` of three within `row`, with the gap removed from its inner edges.

        Same derivation as the locked slot's, and for the same reason: removing a fixed width three
        times strands a pixel at the right and makes the last column narrower than the first.

        A column is reserved for every target whether or not this effect reaches it, so the
        supported ones do not shift when a different effect is placed.

        @param row   The band the three columns are laid out within.
        @param index 0, 1 or 2, left to right.
    */
    [[nodiscard]] juce::Rectangle<int> columnAt(juce::Rectangle<int> row, int index) const;

    /** The band the preview and the depth row are laid out within, clamped clear of the header. */
    [[nodiscard]] juce::Rectangle<int> contentBand() const;

    /** Draws the empty state's square, with its "+" centred inside it. */
    void paintDummy(juce::Graphics& g) const;

    /** Copies this block's settings and modulation to the plugin clipboard; an empty slot copies nothing. */
    void copyInsert();

    /** Whether the clipboard holds an insert of this slot's type. */
    [[nodiscard]] bool canPasteInsert() const;

    /** Pastes a copied insert of the same type over this block, replacing its modulation when `withModulation`. */
    void pasteInsert(bool withModulation);

    // Whether the pointer is over the empty slot's square, which is the only part of an empty slot that takes a click.
    bool dummyHovered = false;

    /** Draws the dim label of a target the occupying effect cannot reach, in its depth column. */
    void paintDisabledTarget(juce::Graphics& g, juce::Rectangle<int> column, int index) const;

    /**
        Registers a repaint watch on every entry any of the library's previews reads.

        The whole library rather than only the current occupant's, and registered ONCE at
        construction rather than per rebuild, because DomainStateWatcher forbids a callback from
        calling watch() or unwatchAll() -- and a rebuild triggered by the occupant watch would do
        exactly that, mutating the vector the poll is walking.
    */
    void watchPreviewEntries();

    /** Whether the effect occupying this slot can reach target `index`. False when empty. */
    [[nodiscard]] bool supportsTarget(int index) const;

    const InsertSlotConfig& config;

    const int block;

    // Held so the references outlive the children built from them. `registry` is the fields' only
    // binding source; `chain` is every write path this slot has.
    HarmonicChainState& chain;
    ParameterRegistry& registry;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;
    const InsertLibrary& library;

    // Nullable on purpose: a slot rendered by the screenshot harness, or built by a case that is not
    // testing the expanded editor, has nowhere to open one and ignores a click in its preview band.
    FloatingLayerComponent* layer = nullptr;

    // Null on a slot built without one, which is every headless render. Held rather than used once,
    // because the three depth fields are rebuilt on every occupant change and each new set has to be
    // wired again -- the face is what is durable here, not the widgets.
    ModulationUiState* modulation = nullptr;

    // Which generator's chain this slot shows, 0-based.
    int generator = 0;

    DomainStateRegistry::Handle occupantHandle;
    DomainStateRegistry::Handle targetEnableHandle;
    DomainStateRegistry::Handle bypassHandle;
    DomainStateRegistry::Handle optionsHandle;

    // One per generic parameter, so a preview drawn from them repaints when one moves.
    std::array<std::unique_ptr<juce::ParameterAttachment>, ParameterConfigs::insertParamCount> previewAttachments;

    // What the face was last built for. Compared against the chain on every watch tick, so a rebuild
    // happens on an actual occupant change rather than on every version bump.
    int occupant = HarmonicChainState::emptyOccupant;
    InsertDescription description;

    // Null for a target this effect cannot reach, which is what makes that column painted rather
    // than built. Indexed by target, not by column position -- the two agree, and saying so here is
    // what stops a later reordering of the columns silently rebinding the toggles.
    //
    // Owned here but PARENTED to the header, which positions them as accessories. The header never
    // deletes one, which is the whole reason it takes raw pointers.
    std::array<std::unique_ptr<ButtonTextComponent>, HarmonicChainState::targetCount> toggles;

    // Declared before the fields they bind, so each adapter outlives the widget listening to it --
    // members are destroyed in reverse declaration order.
    std::array<std::unique_ptr<ApvtsEditableParameter>, HarmonicChainState::targetCount> depthEditables;
    std::array<std::unique_ptr<TextLabelDraggableComponent>, HarmonicChainState::targetCount> depths;

    std::unique_ptr<MenuListComponent> picker;

    /** The slot menu, built once and shown on demand. Shares the picker's style. */
    std::unique_ptr<MenuListComponent> slotMenu;

    // The header's way into the slot menu, for anyone who does not right-click.
    std::unique_ptr<ButtonIconComponent> menuButton;

    // Shown only over an occupant with an expanded editor; the keyboard's way into that editor, since a key cannot click the band.
    std::unique_ptr<ButtonIconComponent> popOutButton;

    // Owned here for the slot's life and parented to the header while the slot is occupied.
    std::unique_ptr<ButtonTextComponent> bypassButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InsertSlotComponent)
};
