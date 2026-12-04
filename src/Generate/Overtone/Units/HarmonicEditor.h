/*
  ==============================================================================

    HarmonicEditor.h
    Created: 25 Jun 2026 10:11:34pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <optional>

#include "Core/Managers/ColorManager.h"

#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"

#include "Core/Util/Constants.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h"
#include "Graphics/Components/Viewport/ViewportHorizontalComponent.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "HarmonicBankOperations.h"
#include "HarmonicEditorConfig.h"

//==============================================================================
/**
    The editing surface for every harmonic: a scrollable bank of paired volume and phase
    sliders, with zoom and slope controls beneath them.

    The slope control is what makes this component unusual. It is a *display transform*, not a
    parameter: at slope 0 the sliders show absolute values, and at slope 1 they show values
    relative to the default sawtooth series, so a correctly-shaped saw reads as a flat row of
    half-height bars instead of a decaying curve. That is what makes deviations legible at high
    harmonic indices, where every absolute value is tiny.

    Because of that transform, parameters are wired by hand rather than through a JUCE
    SliderAttachment -- an attachment binds slider and parameter directly, with no hook to
    insert the conversion. Anything added here must therefore wire *both* directions
    deliberately: display-to-parameter through calculateInverseSlopedSliderValue() on the way
    out, and parameter-to-display through calculateSlopedSliderValue() on the way back. A
    half-wired binding will appear to work until the host or a preset moves the parameter.

    Threading: message thread only, in every direction. Both banks learn about outside writes by
    polling domain state through a watcher, which calls back on the message thread -- so nothing here
    marshals, and nothing here needs a SafePointer. That was not true until 2026-08-28, when the two
    arrays were host parameters and their listeners could arrive on the audio thread.

    Flexes on both axes by design. Its config carries no fixed-size fields, so the base class's
    std::nullopt default already makes it unconditionally resizable -- do not add
    getFixedWidth()/getFixedHeight() overrides.

    Not virtualized: every harmonic's slider and label object exists at all times, visible or
    not. That is what lets the harmonic count be shown as a SCRIM over the bars above it rather
    than by rebuilding the bank: the scroll range never moves, so lowering the count does not
    yank the view. The washed bars take no input -- a bar that is not sounding is not editable
    either. The count is pushed in by the owner -- see setHarmonicCount() -- because this
    component still holds no ParameterRegistry.
*/
class HarmonicEditor : public BaseComponent
{
public:
    /**
        Resolves `key`'s config, then builds the viewport, the full slider bank and the control
        bar, seeds both banks from storage and registers one watch per array.

        `domainState`, `watcher` and the config are all held by reference and must outlive this
        component -- the destructor unsubscribes through the watcher. Throws if `key` was never
        registered.

        **It takes no ParameterRegistry.** It did until 2026-08-28; with both harmonic arrays in
        domain state there is no host parameter left anywhere in this component, which is the whole
        point of the migration rather than an incidental tidy-up. That is still true of the
        harmonic count it draws the truncation scrim from -- see setHarmonicCount(), which its
        owner pushes in.
    */
    HarmonicEditor(ConfigKeys::HarmonicEditorType key,
                   DomainStateRegistry& domainState, DomainStateWatcher& watcher, int generator = 0);

    ~HarmonicEditor() override;

    void paint(juce::Graphics&) override;

    /**
        Washes the bars above the harmonic count, over the sliders rather than behind them.

        paintOverChildren() because the bars are real child components: a wash drawn in paint()
        would be covered by every one of them. It covers the viewport's visible band only, not its
        scrollbar -- the scrollbar is chrome, and the count truncates the spectrum rather than the
        way it is scrolled through.
    */
    void paintOverChildren(juce::Graphics&) override;

    void resized() override;

    /**
        Sets how many harmonics the engine will actually sound, so the rest can be shown as
        truncated.

        A pushed value rather than a read one, and that is the point: this component holds NO
        ParameterRegistry -- both its arrays became domain state in 2026-08-28 and it has had no
        host parameter since, which is the whole point of that migration rather than an incidental
        tidy-up. Its owner holds the registry and pushes the number in.

        Repaints only when the value actually changes, so a poller may call this at any rate.

        Truncated bars are also taken out of the input path, so a bar the engine does not sound
        cannot be edited either.

        Out-of-range values are clamped to 1 .. Constants::harmonicAmount rather than rejected: the
        count arrives from a host parameter, and a preset from another build is not obliged to
        respect this build's range.

        @param count How many harmonics survive the chain, 1-based.
    */
    void setHarmonicCount(int count);

    /** How many harmonics are currently shown as sounding. Constants::harmonicAmount until told. */
    [[nodiscard]] int getHarmonicCount() const noexcept { return harmonicCount; }

    /**
        The band the scrim covers, in this component's own coordinates.

        The VISIBLE band, scrollbar excluded: what the viewport shows of the bank, not the whole
        widget the viewport occupies.

        Empty when every harmonic sounds, and empty when the truncation boundary has scrolled past
        the right of the visible band -- both are normal outcomes rather than failures. Exposed so
        the geometry can be asserted without rendering, and so a test can check the boundary lands
        on a bar edge rather than through the middle of one.
    */
    [[nodiscard]] juce::Rectangle<int> getScrimBounds() const;

    //==============================================================================
    /**
        The conversions between a bar's displayed value and its parameter's value.

        Public rather than private, and for the same reason AhdsrGraphComponent's own pure layout
        functions are: they express a domain relationship worth asserting rather than an
        implementation detail, and being static and pure is what makes asserting one possible.
        Typed entry deliberately skips these, writing the parameter directly, and a change that
        routed it through the slider instead would look correct at slope 0 and be wrong everywhere
        else.
    */
    /**
        Parameter value -> slider display value, for one harmonic.

        `paramValue` and the result are both 0..1. `slopeAmount` is 0..1 and interpolates
        continuously between showing the value as-is (0) and showing it relative to that
        harmonic's default sawtooth amplitude (1), where the default maps to the midpoint.

        `snapToHalf` requests the midpoint snap, which applies only at slope exactly 1.0, and
        `snapAmount` is the distance from 0.5 it covers. Pass snapToHalf false to reproduce a
        Ctrl-held fine drag; passing true during one would re-snap the value on its round trip back
        from the parameter.

        Static and pure: it depends on nothing but its arguments, which is what lets the listener
        callback use it from a lambda. That is why `snapAmount` is passed in rather than read from
        the config -- a static has no instance to read one from.
    */
    static float calculateSlopedSliderValue(double paramValue, int harmonicIndex, double slopeAmount, float snapAmount, bool snapToHalf = true);

    /**
        Slider display value -> parameter value: the inverse of calculateSlopedSliderValue(),
        with the same argument conventions.

        Not an exact numerical inverse where the snap fires -- the snap deliberately collapses a
        band of values onto 0.5, and no inverse can undo that.
    */
    static float calculateInverseSlopedSliderValue(double sliderValue, int harmonicIndex, double slopeAmount, float snapAmount, bool snapToHalf = true);

    /** Whether a left drag paints every bar it crosses rather than dragging one bar; the bin menu toggles it. */
    [[nodiscard]] bool isDrawModeOn() const noexcept { return drawMode; }

    /** Turns draw mode on or off, taking the bars out of the input path while it is on. */
    void setDrawMode(bool shouldDraw);

private:
    using Bank = HarmonicBankOperations::Bank;

    /**
        Paints bars along a left drag while draw mode is on, and opens the bin menu on a right click there.

        A separate listener on the scrolled content rather than this component, because the bars stop
        taking the mouse in draw mode and their events then land on the content panel instead.
    */
    class DrawGesture : public juce::MouseListener
    {
    public:
        explicit DrawGesture(HarmonicEditor& owner) : owner(owner) {}

        void mouseDown(const juce::MouseEvent& event) override;
        void mouseDrag(const juce::MouseEvent& event) override;
        void mouseUp(const juce::MouseEvent& event) override;

    private:
        HarmonicEditor& owner;
    };

    /**
        The component's authored geometry values. Pixels unless stated otherwise.

        Geometry only: the zoom, slope and snap values the control bar is tuned by live in
        HarmonicEditorConfig instead, because those are the ones worth editing live.
    */
    struct Layout
    {
        /** Height of the zoom/slope bar along the bottom. */
        int controlBarHeight = 12;

        /** Vertical gap between the slider viewport and the control bar. */
        int controlGap = 4;

        /** Inset above the volume row inside the scrolled content. */
        int contentPadding = 2;

        /** Height of the harmonic-number label strip, which separates the volume and phase rows. */
        int labelHeight = 14;

        /** Column width below which harmonic-number labels are hidden outright, not shrunk. */
        int textWidthThreshold = 12;

        /**
            Space between the control bar and the editor's left, right and bottom edges.

            Keeps the zoom/slope row off the border panel's outline instead of running into it. The
            top edge is not this value -- `controlGap` already separates the bar from the viewport.
        */
        int controlBarInset = 4;

        /** Horizontal gap between adjacent elements inside the control bar. */
        int controlElementGap = 4;

        /**
            Padding added on all four sides of a harmonic label's box, beyond its column and strip.

            The box is inflated so the number has room to breathe against the sliders above and
            below it; the font is then derived from the resulting height, so this value indirectly
            bounds the text size.
        */
        int harmonicLabelInflation = 3;
    };

    static inline constexpr Layout layout = { 12, 4, 2, 14, 12, 4, 4, 3 };

    const HarmonicEditorConfig& config;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    // The two arrays' entries, resolved once in the constructor. One handle per bank for all 512
    // bars: an entry is addressed as (handle, element), so the bar index is the only thing that
    // varies. Two entries rather than one strided one, so a phase edit does not tell the volume
    // bank to repaint -- a version counter belongs to an entry.
    DomainStateRegistry::Handle volumeHandle;
    DomainStateRegistry::Handle phaseHandle;

    // True for the duration of a bar drag on EITHER bank, and the whole reason the two refreshes
    // have a guard at all. Without it a drag fights its own echo: the value the drag writes comes
    // back through the watch a tick later, de-sloped and re-snapped, while the mouse is still down.
    // One bool rather than one per bank, because only one bar can be dragged at a time and the end
    // of that drag catches both banks up together.
    bool refreshSuspended = false;

    std::unique_ptr<PanelComponent>     harmonic_border_panel;
    std::unique_ptr<ViewportHorizontalComponent> harmonic_viewport;
    std::unique_ptr<PanelComponent>     harmonic_content_panel;

    // One editable per bar, declared BEFORE the bars so it is destroyed after them: a bar takes its
    // open popup down with it, and that popup deregisters from the editable on its way out. The
    // bars borrow these; nothing else could own them, since a bar is deliberately unaware of what
    // its typed entry writes to.
    //
    std::unique_ptr<DomainStateEditableParameter> harmonic_volume_editables[Constants::harmonicAmount];
    std::unique_ptr<DomainStateEditableParameter> harmonic_phase_editables[Constants::harmonicAmount];

    // Typed as the concrete bar rather than as juce::Slider, which is what they had always been
    // built as. The looser type predated there being anything to say beyond the juce::Slider API;
    // publishing each bar's parameter for typed entry is the first thing that needs saying.
    std::unique_ptr<BoxSliderVerticalComponent> harmonic_volumes[Constants::harmonicAmount];
    std::unique_ptr<BoxSliderVerticalComponent> harmonic_phases[Constants::harmonicAmount];
    std::unique_ptr<juce::Label>  harmonic_labels[Constants::harmonicAmount];

    std::unique_ptr<TextLabelStaticComponent> zoomLabel;
    std::unique_ptr<juce::Slider> zoomSlider;
    std::unique_ptr<TextLabelStaticComponent> slopeLabel;
    std::unique_ptr<juce::Slider> slopeSlider;

    int harmonicSliderWidth;

    // Every harmonic sounds until an owner says otherwise, so an editor built without one draws no
    // scrim rather than washing the whole bank.
    int harmonicCount = Constants::harmonicAmount;

    /**
        Constructs every child control and registers this object as a parameter listener.

        Called once, from the constructor, and not safe to call twice -- it would register a
        second listener per parameter. It does not position anything; resized() does that.
    */
    void  createControls();

    /**
        Rewrites every volume bar's displayed value and double-click target from domain state.

        The one place volume bars are refreshed: called by the watch, by the slope slider, and once
        at construction to seed the bank -- a watch never fires on registration, so without the seed
        an editor reopened over an edited patch would show the saw it opened on rather than the
        patch.

        Does nothing while `refreshSuspended` is set. Reads the Ctrl key live, so a fine drag is not
        re-snapped on its way back from storage.
    */
    void refreshVolumeBarsFromState();

    /**
        Rewrites every phase bar's displayed value from domain state.

        The volume refresh's counterpart, and deliberately a separate function called by a separate
        watch: the two entries carry separate version counters, so a phase edit must not walk the
        volume bank. Simpler than its counterpart because phase is untransformed -- display space and
        storage space coincide, so there is no slope to apply and no reset target to recompute.

        Does nothing while `refreshSuspended` is set.
    */
    void refreshPhaseBarsFromState();

    /**
        Both banks at once. What the end of a drag calls, since one drag suspends both.
    */
    void refreshBarsFromState();

    /**
        Places the viewport in `viewportArea`, resizes the scrolled content to the current zoom,
        and restores the scroll position.

        The position is restored by *fraction* of the content width rather than by pixel, so
        changing zoom keeps the same harmonics on screen instead of throwing the user to an
        unrelated part of the series. A view already near the left edge is pinned to 0 instead,
        so zooming out from the start does not drift.
    */
    void  repositionViewport(juce::Rectangle<int> viewportArea);

    /**
        Font height for a harmonic-number label, derived from the label strip rather than the column.

        Constant across the zoom range by design: the strip's height does not change with zoom, so
        neither does the text, and it therefore cannot outgrow its box at any zoom level.
    */
    [[nodiscard]] float harmonicLabelFontHeight(juce::Label& label) const;

    /** Width of `text` in the Zoom and Slope labels' font, rounded up, so the label is exactly as wide as its text. */
    [[nodiscard]] int controlLabelWidth(const juce::String& text) const;

    /** Vertical shift that puts a label's colon midpoint on the centre of the box it is drawn in. */
    [[nodiscard]] int colonCentreOffset() const;

    /** The Zoom and Slope labels' font at their configured text height. */
    [[nodiscard]] juce::Font controlLabelFont() const;

    /**
        Takes every bar above the harmonic count out of the input path, and puts the rest back.

        Both banks, because a truncated harmonic's phase is as inaudible as its volume. Called only
        when the count actually moves, which is what keeps a 15 Hz poller from walking 1024 bars a
        tick.
    */
    void applyHarmonicCountToBars();

    /**
        Opens the bin menu for bar `index` of `bank`, at `point` in this component's coordinates.

        Its first entry raises that bar's typed-entry popup, which is what right-clicking a bar did
        before the menu took the gesture.
    */
    void openBinMenu(Bank bank, int index, juce::Point<int> point);

    /** Runs a menu entry's id against bar `index` of `bank`. */
    void handleBinMenuChoice(const juce::String& id, Bank bank, int index);

    /** Applies `operation` to the whole of `bank`, around bar `index`, and writes the result to domain state. */
    void applyBankOperation(HarmonicBankOperations::Operation operation, Bank bank, int index);

    /** Copies every value of `bank` to the plugin clipboard. */
    void copyBank(Bank bank);

    /** Overwrites `bank` with a bank of the same kind from the plugin clipboard; does nothing when it holds another kind. */
    void pasteBank(Bank bank);

    /** `bank`'s values as stored in domain state. */
    [[nodiscard]] HarmonicBankOperations::Values readBank(Bank bank) const;

    /** Writes every value of `values` into `bank`'s domain state entry. */
    void writeBank(Bank bank, const HarmonicBankOperations::Values& values);

    /** The clipboard kind a copied `bank` is stored under, so a volume bank never pastes into phase. */
    [[nodiscard]] static juce::Identifier clipboardKind(Bank bank);

    /** The bar of `bank` at `index`. */
    [[nodiscard]] BoxSliderVerticalComponent& barAt(Bank bank, int index) const;

    /** The bank whose bars cover height `y` of the scrolled content, or nothing over the label strip. */
    [[nodiscard]] std::optional<Bank> bankAt(int y) const;

    /** The bar index under `x` of the scrolled content, clamped to the bank. */
    [[nodiscard]] int indexAt(int x) const;

    /**
        Sets bar `index` of `bank` to the display value at height `y` of the scrolled content, and stores it.

        Volume goes through the slope conversion exactly as a drag does, so drawing at slope 1 paints
        relative to the saw series. Bars above the harmonic count are skipped, as they take no input.
    */
    void drawBar(Bank bank, int index, float displayValue);

    /** The 0..1 display value height `y` of the scrolled content stands for on `bank`'s bars. */
    [[nodiscard]] float displayValueAt(Bank bank, int y) const;

    /** Draws from the last painted bar to (`x`, `y`) in content coordinates, filling every bar in between. */
    void drawTo(juce::Point<int> contentPoint);

    std::unique_ptr<MenuListComponent> binMenu;
    DrawGesture drawGesture { *this };
    bool drawMode = false;

    // The bank a draw stroke started in, and the bar and display value it last painted, so a fast
    // stroke fills the bars it skipped between two mouse events.
    std::optional<Bank> drawBank;
    int lastDrawIndex = 0;
    float lastDrawValue = 0.0f;

    juce::Random random;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicEditor)
};