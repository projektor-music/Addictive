/*
  ==============================================================================

    Constants.h
    Created: 3 May 2026 6:14:15pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <array>

//==============================================================================
/**
    Compile-time values shared across the whole plugin, in one place so that no two files can
    disagree about them.

    Everything here is constexpr and header-only, so there is no initialization order to
    reason about and no owner: these are facts, not state. Anything that a user, a preset, or
    a host can change is by definition not a constant and belongs in the parameter or
    settings systems instead.

    Units are pixels for the width/height family and dimensionless ratios for the scale
    ladder.

    Widget-level tuning values do not belong here -- those live on a component's own config, so
    they can differ per instance and become live-editable. This file is for facts that are the
    same everywhere.
*/
class Constants
{
public:
    /** Nothing to construct: this type is a named scope for shared facts, not an object. */
    Constants() = delete;

    static constexpr int width = 1300;
    static constexpr int height = 700;

    static constexpr int minWidth = width / 2;
    static constexpr int maxWidth = width * 2;
    static constexpr int maxHeight = height * 2;

    /**
        Tab row along the top of the editor: its height, one button's width, and the gap between
        two buttons.

        headerHeight is also the Y at which every tab's panel starts, so the two cannot drift --
        a panel positioned below a differently-sized header would overlap it or leave a gap.
    */
    static constexpr int headerHeight = 28;
    static constexpr int tabButtonWidth = 80;
    static constexpr int tabButtonGap = 2;

    /**
        The modulator dock along the bottom of the editor, the strip reserved at its top, and the
        keyboard strip reserved BELOW it.

        modulatorPanelHeight does NOT flex with the window: the dock keeps this height at every
        editor size, and the tab area above it absorbs the whole of any resize. That is the point of
        it rather than a simplification -- modulator cards are themselves fixed size, so a container
        that also cannot change height means the two never have to negotiate. Minimizing the dock is
        the one thing that shortens it, and the editor asks getEffectiveHeight() to override this
        number rather than replacing it.

        The dock's contents are what fixes 270 rather than the other way round: 20 of header strip,
        3 of panel padding, 26 of assign bar, a 2 gap, 5 of rack inset, a 204-tall card and 10 of
        bottom gap sum to exactly it. It is not free space -- taking any of it without shrinking the card clips the
        card, because JUCE clips children to their parent and reports nothing.

        modulatorAssignBarHeight is the strip across the top of the dock, reserved for the secondary
        modulation add-bar. It is laid out but left empty; expect to revisit the number once the bar
        is real.

        keyboardStripHeight is the keyboard strip's own height; its 20px over the old reservation came
        out of the tab area, which is the remainder.
    */
    static constexpr int modulatorPanelHeight = 270;
    static constexpr int modulatorAssignBarHeight = 26;

    /** The gap between the assign bar's bottom and the modulator rack's top, in pixels. */
    static constexpr int modulatorAssignBarGap = 2;
    static constexpr int keyboardStripHeight = 80;

    /** The one-pixel separator between the tab area and the dock. Named so minHeight can include it. */
    static constexpr int editorSeparatorHeight = 1;

    /**
        The shortest the tab area is allowed to become. Unchanged at 200.

        It is no longer what stops the generator rendering broken -- the tab viewport does that, by
        holding the generator at generatorMinHeight and scrolling instead. This is now a usability
        floor: how much of the tab area is worth showing at all.
    */
    static constexpr int minTabAreaHeight = 200;

    /**
        The shortest the generator may be laid out at without its rows stopping fitting.

        No longer what the editor lays out against: as of 2026-09-10 the generator has an authored
        fixed height on its own PanelConfig, and the tab viewport's floor comes from there. This
        stayed because it is still true -- it is the number that authored height must never be set
        below, which EditorLayoutTests asserts.

        DERIVED, and re-derived by a test rather than by the compiler. The generator's content is its
        height minus OscillatorHeader's 20 and Panel_Padding's 3. That content splits 3/5 : 2/5, and
        both halves have a floor -- the top row must hold the tuning column's two fixed 60px units,
        and the strip must hold a 76px slot plus 2px of padding each side. 120 and 80 meet at exactly
        200 of content, so 223 of height.

        Authored rather than computed because the four numbers live in a runtime config singleton and
        no constexpr path reaches them. EditorLayoutTests re-derives it from the factory and fails if
        any of them moves, which is what keeps an authored number honest -- retune the split or
        either unit's fixed height and that test says this constant is stale.
    */
    static constexpr int generatorMinHeight = 223;

    /**
        Derived rather than authored, and declared after everything it is made of. An authored
        minimum would silently stop holding the moment the dock's height changed -- the exact drift
        this whole family is arranged to prevent.

        The generator no longer contributes to it: the tab viewport holds the generator at
        generatorMinHeight and scrolls below that, so the window's minimum is about how much is worth
        showing rather than about what renders correctly.
    */
    static constexpr int minHeight = headerHeight + editorSeparatorHeight + minTabAreaHeight
                                         + modulatorPanelHeight + keyboardStripHeight;

    /**
        Where the generator sits inside its tab panel: its inset on the vertical axis, and the
        asymmetric pair still governing the horizontal one.

        These are here for the same reason the tab-row values above are: PluginEditor resolves no
        config of its own, so its chrome has nowhere else to go. That is a stated exception rather
        than a pattern to copy -- a component that does resolve a config puts values like these on it.

        generatorMargin replaced an offset of 25 and a height reduction of 150, whose difference was
        a CONSTANT 125px of nothing below the generator at every window height. Dead space that did
        not shrink when the window did is what made the generator unusable at small sizes while
        nothing above it gave way, and PanelComponent hides a child pushed above its content top
        silently, so the controls vanished rather than merely crowded.

        The horizontal pair is deliberately untouched and still asymmetric: the generator is offset
        by 5 on the left and gives up 100 of the panel's width, so 95px of the space on its right is
        the larger share. The finding this replaces was about height, and the space on the right may
        yet be wanted -- naming the asymmetry does not endorse it.
    */
    static constexpr int generatorOffsetX = 5;
    static constexpr int generatorWidthReduction = 97;
    static constexpr int generatorMargin = 5;

    static constexpr int harmonicAmount = 512;

    /**
        How much finer a drag becomes while Ctrl is held, across every draggable control.

        A plugin-wide interaction feel rather than a per-widget style, which is why it is here and
        not a config field: three controls read it today and they are expected to agree, so three
        fields always holding the same number would be a live-editing knob nobody would ever move.

        Whether a reader multiplies or divides by it depends on that control's own sensitivity
        units, which are inverted between the two families -- the box sliders' dragSensitivity is
        pixels per full range (so multiplying slows the drag), while TextLabelDraggableComponent's
        sensitivity is value per pixel (so dividing does). Both mean "four times finer".
    */
    static constexpr int ctrlFineDragRatio = 4;

    /**
        Pixels of vertical drag spanning the whole modulation depth range, on EVERY control.

        200 because that is the octave field's own sweep, which the developer approved by feel. The
        rejected alternative was each family reusing its own value sensitivity, so that assigning
        felt like adjusting: it made a depth take 150px on a knob and 2000px on coarse pitch, which
        left the wide-range fields unassignable in one drag. Here rather than on a config because a
        depth assignment is one gesture with one feel, not a per-control style.
    */
    static constexpr int modulationDragPixels = 200;

    /** Drag pixels one arrow press stands for when a navigation key adjusts a value, on every control. */
    static constexpr int navigationKeyStepPixels = 2;

    /**
        How far a ButtonTextComponent darkens while the pointer is over it, as juce::Colour::darker's
        0..1 amount.

        This button dims on hover instead of resolving a Hover colour, because it is the only
        component in the family carrying a latch a hover colour can contradict -- swapping to Hover
        hid whether the button was on for as long as the pointer was on it. A dim reads on top of the
        on/off state rather than in place of it, so both stay legible at once.

        Deliberately a constant rather than a config field, and deliberately read by this one
        component rather than by the interactive base: the developer scoped it to
        ButtonTextComponent, so knobs, sliders, menu rows and icon buttons keep the skin's own Hover
        colours. Two hover conventions coexisting is the accepted consequence.

        0.12 was chosen against the default skin rather than by feel alone -- darker() scales each
        channel by 1/(1+amount), so it moves the resting background 262C32 by about 5 per channel,
        comparable to the Background_3 step the skin's own Hover used, and the latched Selected blue
        3EA8D8 by up to 24, which is plainly visible. Tune by eye; the number is here to be moved.
    */
    static constexpr float buttonHoverDim = 0.12f;

    /** Stroke width of the navigation ring while arrows move the selection. */
    static constexpr float navigationRingWidth = 1.5f;

    /** Stroke width of the navigation ring while arrows adjust a value, thicker so the two modes differ by shape as well as color. */
    static constexpr float navigationRingAdjustWidth = 2.5f;

    /** Pixels between a selected element's bounds and its ring. */
    static constexpr int navigationRingGap = 2;

    /** Corner radius of the navigation ring. */
    static constexpr float navigationRingCornerRadius = 3.0f;

    /**
        How hard a tension drag's response is bent toward the middle of its range, as the exponent
        AhdsrGraphComponent::shapeDragResponse() raises the drag's own progression to.

        Above 1 the middle of the range gets finer and the extremes get coarser; at exactly 1 the
        mapping is the identity, which is the linear behaviour this replaced -- the whole 0..1 shape
        range spent across one stage's pixel height, so extremes were easy to hit and the useful
        middle was not dialable. A plugin-wide interaction feel rather than a per-widget style, which
        is why it sits here beside ctrlFineDragRatio rather than on AhdsrGraphConfig.

        1.6 is a starting point tuned by hand, not a derived value. It is expected to move; the tests
        over the response curve are written to hold for any exponent above 1 rather than against this
        number, so retuning it breaks nothing.
    */
    static constexpr float tensionDragExponent = 1.6f;

    /**
        Inset of the anchor envelope card from the modulator panel's left edge, in pixels.

        Authored against the 1300x700 reference like every other layout constant here, and a
        placeholder in the sense that the two-tier modulator strip will eventually own where cards
        sit -- at which point this stops being a position and becomes the strip's own padding.
    */
    static constexpr int ahdsrCardOffsetX = 12;

    /** Gap between the bottom of the modulator cards and the bottom of the dock, in pixels. */
    static constexpr int modulatorCardBottomGap = 10;

    /** Gap between the bottom of the modulator rack and the bottom of the dock, in pixels. */
    static constexpr int modulatorRackBottomGap = 2;

    /** The rack's strip for its scrollbar, from the cards' bottom to the rack's bottom edge, in pixels. */
    static constexpr int modulatorRackScrollStrip = modulatorCardBottomGap - modulatorRackBottomGap;

    /**
        Gap between a rack card and the rack panel's border, in pixels.

        One number rather than one per axis, because the LFO card reads as placed in the rack only
        while its left and top gaps agree. The rack's RIGHT is deliberately not this: it is the space
        the next modulator card will be tiled into, and its bottom is the scrollbar's strip.
    */
    static constexpr int modulatorRackInset = 5;

    /**
        Polyphony ceiling: the fixed size of the engine's voice pool, allocated once in
        prepareToPlay() and never resized.

        A CPU/practical bound rather than a parameter-model one -- parameters are per-slot, not
        per-voice, so raising this does not consume the host's parameter budget. Voice count is
        planned to become user-selectable within 1..this, which is why the ceiling lives here
        instead of at its single point of use.
    */
    static constexpr int maxVoices = 32;

    /**
        How many samples a modulator advances at once, and so the granularity every modulated value
        moves at.

        A fixed grid rather than the host's block, and the difference is the whole point: the grid is
        anchored to a render counter, so a preset renders bit-identically at any buffer size and a
        null-test baseline stays valid across hosts. Advancing once per host block would make the
        baseline true only for the block size it was recorded at.

        Set to 1 to obtain genuinely sample-accurate modulation, which is what this number exists to
        make measurable rather than to approximate: nothing in the router assumes a chunk longer than
        one sample, so lowering it changes cost and not behaviour.

        32 samples is 0.7 ms at 44.1 kHz, below the zipper threshold for every control-rate source.
    */
    static constexpr int modulationChunkSamples = 32;

    /**
        How many modulation assignments may exist at once, across every modulator and every target.

        A pre-allocated bound in the same family as the oscillator, modulator and effect slot counts:
        the assignments live in one fixed-size domain-state entry, so this is its element count and
        the ceiling a "no free assignment slot" refusal reports against.
    */
    static constexpr int maxModulationAssignments = 128;

    /** How many stereo output buses the Output Mixer feeds the patcher; every Audio In count reads it. */
    static constexpr int outputBusCount = 8;

    /** How many instances of one effect type a patch may hold, which is also how many parameter sets that type pre-allocates. */
    static constexpr int effectInstanceCap = 8;

    /** How many instances of one modulator type a patch can hold. */
    static constexpr int modulatorInstanceCap = 8;

    /** How many generators a patch can hold, which is also the matrix's slot count. */
    static constexpr int generatorSlotCount = 8;

    /** How many slots M1 to M8 the Mixer Matrix holds, one per generator. */
    static constexpr int matrixSlotCount = generatorSlotCount;

    /** Extra harmonic states one generator holds, enough for eight voices of count 16. */
    static constexpr int unisonCopyPool = 128;

    /** The most copies one output cell can run. */
    static constexpr int maxUnisonCount = 16;

    /** The width of the rack's '+' card. */
    static constexpr int modulatorAddCardWidth = 44;

    /** How many cables one node may carry, which bounds the per-cable parameters a node pre-allocates. */
    static constexpr int effectCablesPerNode = 8;

    /**
        The tuning system's two conversion facts, in one place because the pitch math applies both
        and a scale system is planned that will read them from more places than it does today.

        Twelve-tone equal temperament is assumed throughout: pitch is summed into semitones and
        applied as one 2^(n/12) ratio.
    */
    static constexpr double semitonesPerOctave = 12.0;
    static constexpr double centsPerSemitone = 100.0;

    /**
        How much recent audio an analyzer tap keeps, and the arithmetic that decides it.

        AudioTap allocates once and never resizes, so this is a ceiling rather than a target: the
        ring is sized here for the highest rate worth supporting, and a session at a lower rate
        simply holds more time than it needs. The whole ring is `channels * capacity * 4` bytes,
        which at the 1 s ceiling is about 806 kB per mono tap -- it was 77 kB while the ceiling was
        50 ms. That is the price of the longest window, it is paid per tap rather than once, and
        the eight oscillator lanes this plugin is
        designed to grow to would pay it eight times over.

        The three numbers, in the order they were reasoned about:
        - **analysisMaxWindowMilliseconds = 1000.** The longest window a measured view may draw.

          It was 50 until 2026-09-05, reasoned as "a full cycle of the lowest note anyone can hear"
          -- one cycle of a 20 Hz fundamental -- with anything longer dismissed as showing a block of
          colour rather than a waveform. **The developer asked for it to be raised after using it**,
          and the original reasoning had the argument backwards for the case that matters: at a 50 ms
          ceiling a low note gets one or two cycles of a slow wave, which is exactly when the trace
          is hardest to read. What a long window shows is not the wave but its ENVELOPE, and that is
          the picture worth having on a bass note.

          The "block of colour" worry was real and is answered where it belongs, in the drawing: the
          trace reduces to one lowest/highest pair per pixel column, so a long window draws the
          amplitude envelope rather than a polyline hitting arbitrary samples. Raising this without
          that reduction would have produced the block the old comment predicted.
        - **analysisTriggerHeadroomMilliseconds = 50.** A triggered trace searches BACKWARDS from
          the newest sample that could start a full window, looking for a crossing, so it needs
          history older than the window it draws. Worst case that search covers one whole period of
          the lowest frequency, which is the same 50 ms.
        - **analysisMaxSampleRate = 192000.** The highest rate in common use. A host running faster
          still works -- the ring simply holds proportionally less time, degrading the longest
          window rather than breaking.

        This is a **shared ceiling, not a menu**: the millisecond options a view actually offers are
        that view's own config, and they must stay at or under analysisMaxWindowMilliseconds. Raising
        an option past it silently shortens the trigger's search rather than failing, so the two
        numbers have to be changed together.
    */
    static constexpr double analysisMaxWindowMilliseconds = 1000.0;
    static constexpr double analysisTriggerHeadroomMilliseconds = 50.0;
    static constexpr double analysisMaxSampleRate = 192000.0;

    /**
        Ring room a single read must leave unasked-for, so the read can be validated at all.

        A read is checked by asking whether the writer advanced further than the ring's SPARE room
        while the copy was happening -- so a read that asks for every sample has no spare room, and
        one pushed sample invalidates it. On a running audio thread that means always: the view holds
        its previous frame forever and looks exactly like a frozen picture.

        That is not hypothetical. Until 2026-09-05 the measured view clamped its read to the capacity
        itself, and at 192 kHz the 50 ms option asked for `(50 + 50) x 192 = 19,200` samples against a
        19,200-sample ring -- zero slack, every read refused. The comment beside it claimed the window
        would shorten instead; it did not, because clamping TO the capacity is what produces the
        broken case rather than what avoids it.

        50 ms is 9,600 samples at the rate the ring is sized for, comfortably past the largest block
        any host asks for. It is spent only at the extreme: it shortens the longest window at the
        highest rate and costs nothing at any ordinary one.
    */
    static constexpr double analysisReadSlackMilliseconds = 50.0;

    /** How many lines one instance's log keeps; the console's scrollback. */
    static constexpr int logHistoryCapacity = 2000;

    // Derived rather than authored, and declared after the three values it is made of -- the same
    // arrangement minHeight uses above, and for the same reason: an authored sample count would
    // silently stop matching the durations the moment any of them changed.
    static constexpr int analysisTapCapacitySamples =
        (int) ((analysisMaxWindowMilliseconds + analysisTriggerHeadroomMilliseconds)
               * analysisMaxSampleRate / 1000.0);

    // Fails the build if the capacity above ever stops covering the durations it is named after --
    // whether because the cast truncated a fractional sample away, or because someone replaced the
    // expression with a literal that then went stale. It is a compile-time check rather than a test
    // because the value is compile-time: a stale ceiling should not reach a running plugin at all,
    // where its only symptom is a longest window that quietly draws short.
    static_assert(analysisTapCapacitySamples * 1000.0 / analysisMaxSampleRate
                      >= analysisMaxWindowMilliseconds + analysisTriggerHeadroomMilliseconds,
                  "The analysis tap's capacity no longer covers its own window plus trigger headroom");

    /**
        Downscale-only ladder for the single, editor-wide component scale. GlobalScaleManager
        takes editorWidth / width and snaps it DOWN to the largest rung here that is <= that
        ratio (falling back to the floor rung if even that doesn't fit);
        BaseComponent::layoutRow() then renders every fixed-axis child at that one step via a
        uniform AffineTransform::scale().

        WIDTH only, since 2026-09-10. It used to be the smaller of the width and height
        ratios, so a wide short editor shrank every control; a window too short for its
        contents now scrolls instead, and nothing outside the tab area flexes with height.

        Must stay sorted ascending -- the snap-down search walks it in reverse and takes the
        first rung that fits, and treats the first element as the floor.

        Deliberately capped at 1.0, and NOT the place for a future user-facing global-zoom
        feature. That would need its own separate list with values above 1.0 (e.g. 1.5f/2.0f),
        which this ladder's steps would apply on top of as a *base* scale. The two can't share
        one list because they are materially different mechanisms: this one is automatic and
        driven by available space, whereas auto-upscaling from available space is circular --
        growing a fixed component starves its flexible siblings, which changes the very
        measurement the decision came from.
    */
    static constexpr std::array<float, 6> componentScaleSteps { 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f };
};