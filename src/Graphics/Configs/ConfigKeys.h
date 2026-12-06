/*
  ==============================================================================

    ConfigKeys.h
    Created: 28 Jun 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

//==============================================================================

/**
    Config key & naming conventions — keep new types, maps and keys consistent with these:

    1. Enums (and their maps) are declared in alphabetical order, mirroring the alphabetical
       file order of the components in Graphics/Components.
    2. Component classes/filenames end in "Component", named primary function first then
       lesser, so relatives group together: TextLabelStaticComponent,
       TextLabelDraggableComponent, BoxSliderVerticalComponent, BoxSliderHorizontalComponent,
       ViewportHorizontalComponent.
    3. A component's related objects share its name: the config is the component name with
       "Config" instead of "Component" (TextLabelStaticConfig), and so is its ConfigFactory map.
    4. Keys are grouped by the element they configure; the group is sorted alphabetically
       within its enum and kept together, the general key first and more specific keys after.
       An underscore marks a key for one specific parameter/element, e.g.
       TuningTextLabelDraggable, TuningTextLabelDraggable_Octave.
    5. When one general config is not enough and a component needs several for different
       targets, append the distinguishing style to the name (no underscore), e.g.
       TuningTextLabelDraggableBold, TuningTextLabelDraggableItalic.
    6. A StateColorType key names one colour role (background/outline/text/...), not one
       component -- it resolves to a single StateColorConfig (base/hover/select) for that
       role alone.
    7. A StateColorType key may be shared across separate owning keys only when those owners
       are permanently co-located by design (same parent, fixed relationship, never expected
       to diverge) -- not because their colours merely happen to match today. The owning
       config keys themselves always stay separate; only the colour-role key is shared.
    8. Naming a shared StateColorType prefix: concatenate the owner responsible for the
       grouping with the component family being grouped into one unbroken token, then exactly
       one underscore before the role, e.g. HeaderButton_Background (Header owns close +
       minimize), PresetBrowserMenu_Background (PresetBrowser owns the dropdown + its rows).
       A field unique to only one merged owner keeps that owner's own key name instead, e.g.
       PresetBrowserMenuDropdown_ListBackground.
    9. For a rule-4 general-key/variant family, check the actual colour value per role first:
       identical across the general key and all variants -> drop the variant suffix and share
       one key off the general name (TuningTextLabelDraggable_Background); a variant needing
       its own distinct colour -> keep its full name and add the role suffix
       (TuningTextLabelDraggable_Octave_Background), where the second underscore signals
       a genuinely separate StateColorConfig.
   10. An EdgeType key names one box-model band -- margin or padding -- for one owner, never a
       whole component's spacing. It resolves to a single EdgeConfig carrying that band's four
       edges, so a component wanting both bands holds two separate keys. Names follow rule 8's
       concatenation unchanged (PresetBrowserButtonIcon_Margin), and rules 7 and 9 apply as
       written: two owners share one edge key only when permanently co-located by design, not
       because their spacing happens to match today. Edge keys are named after their OWNER and
       never after an abstract spacing role -- there is deliberately no WidgetGap/PanelInset
       palette, because a shared role name hides which component a number actually belongs to.

    These enums live here (not in ConfigFactory) so configs can hold child keys without a
    circular include against ConfigFactory.

    THIS IS THE ONE SCOPE IN THE PLUGIN THAT STAYS A NAMESPACE. The project's rule is that a
    scope holding shared functions or shared constants is a class with a deleted constructor;
    seven such scopes were converted on 2026-09-05 and this one deliberately was not.

    The reason is ConfigFactory.cpp's `using namespace ConfigKeys;`, which a class cannot
    support. That file names 218 of the enumerators below unqualified across 456 occurrences,
    and it is the single file whose readability matters most for authoring a new component --
    forcing a `ConfigKeys::` prefix onto every one of them would make the config table
    permanently noisier to read and to write. The seven converted scopes are namespaces used
    *as classes* (grouped functions, grouped state); this is a namespace used as a namespace.

    If ConfigFactory.cpp is ever split into smaller files, the `using namespace` may stop
    being load-bearing and this exemption is worth revisiting.
*/
namespace ConfigKeys
{
    enum AhdsrType
    {
        Ahdsr,                          // The anchor amplitude envelope card in the modulator panel
        Envelope,                       // An added envelope's card in the modulator rack
    };

    enum AhdsrGraphType
    {
        AhdsrGraph,                     // The anchor amplitude envelope's directly-editable curve graph
    };

    enum BoxSliderHorizontalType
    {
        ControlBoxSliderHorizontal,     // The zoom/slope sliders in the harmonic editor control bar
    };

    enum BoxSliderVerticalType
    {
        HarmonicBoxSliderVertical,      // The volume/phase sliders in the harmonic grid
    };

    enum ButtonIconType
    {
        AhdsrGraphButtonIcon,           // The envelope graph's absolute/fit view-mode toggle
        ConsoleButtonIcon,              // The console's send button
        ConsoleMenuButtonIcon,          // The console header's menu button
        PresetBrowserButtonIcon,        // Shared style for the preset browser's back/forward/menu icon buttons
        PresetBrowserButtonIconMain,    // The main window's preset browser buttons
        WaveformDisplayButtonIcon,      // The waveform display's options button, which opens its scale menu
        ModulationRowButtonIcon,        // The delete icon on a modulator row in the parameter popup -- the ONE way an assignment is removed
        ModMatrixCardButtonIcon,        // A Mod Matrix card's delete button and its blocks' remove buttons
        InsertSlotButtonIcon,           // An insert slot's pop-out button, which opens the effect's expanded editor
        VoiceKeyboardButtonIcon,        // The voice section's computer-keyboard toggle
        ManualModeButtonIcon,           // The global preset browser's latching manual-mode toggle
        NodePopupButtonIcon,            // The node popup's per-cable delete button
        EffectsCanvasButtonIcon,        // The canvas's Fit button
        MenuStepperButtonIcon,          // A menu stepper's back and forward arrows
        FloatingWindowMenuButtonIcon,   // The window menu's button, on a floating window's title bar and a detached window's strip
    };

    enum ButtonTextType
    {
        CloseButton,                    // Shared style for every header close (X) button
        MinimizeButton,                 // Shared style for every header minimize (-) button
        PopOutButton,                   // A header's pop-out button
        MusicalScaleToggleButton,       // The scale unit's full-width coarse-pitch toggle
        VoiceToggleButton,              // Legato and Scaled
        GlideOverlapButton,             // The Always / Overlap switch
        CurveEditorSnapButton,          // A curve editor's latching snap-to-grid toggle
        LfoSnapButton,                  // The LFO grid strip's snap toggle, which takes the card's styling rather than the shared curve editor's
        ModulationRowBipolarButton,     // A modulator row's latching unipolar/bipolar toggle
        ModMatrixCardButton,            // A Mod Matrix card's latching bypass
        ModMatrixPolarityButton,        // A Mod Matrix block's latching polarity toggle
        FloatingWindowCloseButton,      // A floating window's close (X) button
        InsertSlotToggleButton,         // Shared style for an insert slot's three latching target toggles
        OutputToggleButton,             // Shared style for the oscillator output module's mute and invert toggles
        TabButton,                      // The Generate/Mix/Effect/Assign tab buttons
        ManualViewerSidebarButton,      // One row of the manual viewer's contents sidebar
        ManualTooltipLinkButton,        // The manual tooltip's "Open in Manual" button
        EffectFaceBypassButton,         // An effect face's latching bypass toggle
        NodePopupToggleButton,          // Shared style for the node popup's mute and solo toggles
        ChannelStripButton,             // A mixer channel's Mute and Solo
        MatrixCellButton,               // A matrix cell's mode or count box
        ConfirmPopupButton,             // Shared style for the confirm popup's confirm and Cancel buttons
        EffectEditorToggleButton,       // An effect window's latching text toggles, such as Distortion's DC, Pre and Post Filter
    };

    //==============================================================================

    /**
        One box-model band -- margin or padding -- for one owner, never a whole component.

        Each key resolves to a single EdgeConfig carrying that band's four edges, so a component
        needing both bands holds two keys. Margin is outside the border and padding inside,
        matching CSS; which band a key is comes from the owning config's field name, since
        EdgeConfig itself is a generic four-edge type with no opinion about what its numbers mean.
    */
    enum EdgeType
    {
        AhdsrCard_Padding,                  // Inset between the envelope card's border and its graph/knob-row split
        AhdsrTextLabelDraggable_Margin,     // Spacing around each of the envelope's five value readouts
        AhdsrTextLabelStatic_Margin,        // Spacing around each of the envelope's five stage-name labels
        AhdsrGraphButtonIcon_Margin,        // Spacing around the envelope graph's view-mode toggle button
        AhdsrGraph_Padding,                 // Inset between the graph's border and its plotting area at the top and right; none at the left or bottom, so the curve starts at the corner
        AhdsrPanel_Padding,                 // Inset of the amp envelope card's content; none at the top, so the graph meets the card's outline
        CurveEditor_Padding,                // The same inset for the remap curve editor, whose endpoint handles sit exactly on the axis ends
        LfoCurveEditor_Padding,             // The same inset again for the LFO's curve, which is drawn small enough that a clipped handle is the whole handle
        ModWheelCurveEditor_Padding,        // The same inset for the mod wheel's remap graph
        AhdsrKnob_Margin,                   // Spacing around each of the anchor envelope's five stage knobs
        ConfirmPopup_Padding,               // Inset between the confirm popup's box border and its message and buttons
        ModulationRow_Padding,              // Inset between a modulator row's bounds and the controls it lays across
        ModMatrixBlock_Padding,             // Inset between a Mod Matrix block's outline and its two rows
        ModMatrixTextLabelStatic_Margin,    // Spacing either side of a Mod Matrix card's name
        ModulationRowTextLabelDraggable_Margin, // Spacing around a modulator row's depth field
        ModulationRowButtonText_Margin,     // Spacing around a modulator row's bipolar toggle
        ModulationRowButtonIcon_Margin,     // Spacing around a modulator row's delete icon
        ModulationBar_Padding,              // Inset between the assignment bar's strip and the row of chips it tiles
        ModulationChip_Margin,              // Spacing around each chip, which is what keeps two neighbours from touching
        ModulationChipMenuItem_Padding,     // Left inset of a chip menu row's label text from its own edge
        LfoCard_Padding,                    // Inset between the LFO card's border and its editor/control-row split
        EnvelopeCard_Padding,               // Inset between an added envelope card's border and its graph/knob-row split
        LfoTextLabelStatic_Margin,          // Spacing around each of the LFO card's three descriptor labels
        LfoTextLabelDraggable_Margin,       // Spacing around the LFO card's rate field
        LfoMenuDropdown_Margin,             // Spacing around each of the LFO card's two setting dropdowns
        ControlBoxSliderHorizontal_Margin,  // Spacing around the harmonic editor's zoom and slope sliders
        ConsoleButtonIcon_Margin,           // Spacing around the console's send button
        ConsoleMenuButtonIcon_Margin,       // Spacing around the console header's menu button
        ConsoleComponent_Padding,           // Inset between the console's edge and its terminal and control row
        ConsoleMenuItem_Padding,            // Left inset of a console menu row's label text from its own edge
        ConsoleTextEntry_Margin,            // Spacing around the console's command field
        ConsoleTextEntry_Padding,           // Inset between the command field's border and its text
        ConsoleTextTerminal_Padding,        // Inset between the console terminal's border and its lines
        KeyboardStrip_Padding,              // Inset between the keyboard strip's edge and its sections
        BendRangeTextLabelDraggable_Margin, // Spacing around each of the pitch wheel's two range labels
        VoiceToggleButton_Margin,           // Spacing around Legato, Scaled and the Always / Overlap switch
        VoiceTextLabelDraggable_Margin,     // Spacing around the Voices and Glide values
        VoiceTextLabelStatic_Margin,        // Spacing around the Voices and Glide captions
        EffectsStripComponent_Padding,      // Inset between the harmonic chain strip's own bounds and the band its six slots tile
        FloatingWindowComponent_Padding,    // Inset between a floating window's border and the content it hosts
        InsertSlotComponent_Padding,        // Inset between an insert slot's own border and its three columns
        InsertSlotButtonText_Margin,        // Spacing around each of an insert slot's three target toggles
        InsertSlotTextLabelDraggable_Margin,// Spacing around each of an insert slot's three depth fields
        InsertSlotButtonIcon_Margin,        // Spacing around a node popup's icon buttons
        EffectsCanvasButtonIcon_Margin,     // Spacing around the canvas's Fit button
        EffectFaceTextLabelStatic_Margin,   // Spacing either side of an effect knob's name
        MenuStepperButtonIcon_Margin,       // Spacing around a menu stepper's arrows
        HarmonicGlobalsTextLabelDraggable_Margin, // Spacing around each of the locked slot's three value fields
        HarmonicGlobalsTextLabelStatic_Margin,    // Spacing around each of the locked slot's three descriptor labels
        CurveEditorTextLabelStatic_Margin,        // Spacing around each of a curve editor's three strip labels
        MenuDropdown_Padding,               // Left and right inset of an unpadded dropdown trigger's text from its border box
        MenuItem_Padding,                   // Left inset of a menu row's label text from its own edge
        MusicalScaleComponent_Padding,      // Inset between the scale unit's own border and its three rows -- its vertical edges must match TuningComponent_Padding's, or the two stacked units stop sharing a row pitch
        MusicalScaleMenuDropdown_Margin,    // Spacing around each of the scale unit's two dropdown triggers
        MusicalScaleMenuDropdown_Padding,   // Left inset of a scale-unit trigger's selected text from its border box
        MusicalScaleMenuItem_Padding,       // Left inset of a scale-unit menu row's label text from its own edge
        MusicalScaleTextLabelStatic_Margin, // Spacing around each of the scale unit's two descriptor labels
        MusicalScaleToggleButton_Margin,    // Spacing around the scale unit's coarse-pitch toggle -- mostly on the sides, so the toggle does not run the unit's full width the way the two rows above it do
        OutputKnob_Margin,                  // Spacing around the oscillator output module's volume knob
        OutputSectionComponent_Padding,     // Inset between the output module's own border and its stacked controls
        OutputClipPanel_Padding,            // Inset between the output module's clip sub-panel and its two toggles
        OutputTextLabelDraggable_Margin,    // Spacing around the output module's level readout
        OutputTextLabelStatic_Margin,       // Spacing around the output module's Volume label
        OutputToggleButton_Margin,          // Spacing around each of the output module's two toggles
        Panel_Padding,                      // Gap between a panel's header strip and its content, on panels that have a header
        ParameterPopup_Padding,             // Inset between the parameter popup's border and its three rows
        PresetBrowserButtonIcon_Margin,     // Spacing around each of the preset browser's back/forward/menu icon buttons
        PresetBrowserMenuDropdown_Margin,   // Spacing around the preset browser's preset-name dropdown
        PresetBrowserMenuDropdown_Padding,  // Left inset of the dropdown trigger's selected text from its border box
        TextEntry_Margin,                   // Spacing around an editable text field
        TextEntry_Padding,                  // Inset between an editable text field's border and its text
        TuningComponent_Padding,            // Inset between the tuning unit's own border and its two columns
        TuningTextLabelDraggable_Margin,    // Spacing around each of the tuning unit's draggable value fields
        TuningTextLabelStatic_Margin,       // Spacing around each of the tuning unit's descriptor labels
        WaveformDisplay_Padding,            // Inset between the waveform display's border and its trace, so a peak is not clipped by the frame
        WaveformDisplayButtonIcon_Margin,   // Spacing around the waveform display's options button
        WaveformDisplayMenuItem_Padding,    // Left inset of a waveform-display menu row's label text from its own edge
        Manual_Padding,                     // Inset between a manual document's edge and its text
        ManualModeButtonIcon_Margin,        // Spacing around the global preset browser's manual-mode toggle
    };

    enum HeaderType
    {
        FloatingWindowHeader,           // A floating window's title bar -- the strip it is dragged by, with a close button
        InsertSlotHeader,               // An insert slot's title strip -- the effect's name, its remove button and its pop-out button
        LfoHeader,                      // The LFO card's own title strip, which names the modulator
        ModWheelHeader,                 // The mod wheel card's title strip
        EnvelopeHeader,                 // An added envelope card's title strip
        ModulationHeader,               // The header for the modulation panel
        OscillatorHeader,               // The header for the overtone (oscillator) panel
        EffectFaceHeader,               // An effect face's title strip -- name, bypass, pop-out and remove
    };

    enum FaderType
    {
        ChannelStripFader,              // A mixer channel's Volume fader
    };

    enum KnobType
    {
        AhdsrKnob,                      // Shared style for all five of the anchor amplitude envelope's stage knobs
        ChannelStripKnob,               // A mixer channel's Width knob
        ChannelStripPanKnob,            // A mixer channel's centre-out Pan knob
        MatrixDetuneKnob,               // An output cell's unison detune knob
        OutputKnob,                     // The oscillator output module's level knob
        EffectFaceKnob,                 // Shared style for an effect face's knobs
        NodePopupKnob,                  // Shared style for the node popup's per-cable gain knobs
    };

    enum MenuDropdownType
    {
        ConsoleMenuDropdown,            // The console header's menu list
        ConsoleCompletionMenuDropdown,  // The console's Tab-completion list
        MusicalScaleMenuDropdown,       // Shared style for the scale unit's key dropdown and its nested scale/mode dropdown
        KeyboardScaleMenuDropdown,      // The keyboard strip's key and scale dropdowns, which open upward
        PresetBrowserMenuDropdown,      // The preset-name dropdown in PresetBrowserComponent
        PresetBrowserMenuDropdownMain,  // The main window's preset-name dropdown
        FloatingWindowMenuDropdown,     // The window menu's list
        InsertSlotMenuDropdown,         // Style for an empty insert slot's effect picker -- a list style only, since the slot itself is the trigger
        WaveformDisplayMenuDropdown,    // Style for the waveform display's options menu -- a list style only, with no trigger box of its own
        ModMatrixAddMenuDropdown,       // The Mod Matrix's add-modulator and add-parameter cards
        LfoMenuDropdown,                // Shared style for the LFO card's trigger and timebase dropdowns
        ModulationChipMenuDropdown,     // The list a chip's right-click opens
        EffectsCanvasMenuDropdown,      // The canvas's right-click add menu
        HarmonicEditorMenuDropdown,     // The harmonic editor's right-click bin menu
        CardMenuDropdown,               // The Copy / Paste menu a card's header right-click opens
    };

    enum MenuItemType
    {
        ConsoleMenuItem,                // The console header menu's rows
        ConsoleCompletionMenuItem,      // The console's Tab-completion rows
        MusicalScaleMenuItem,           // Shared style for the scale unit's dropdown list rows
        PresetBrowserMenuItem,          // Shared style for the preset browser's dropdown list rows
        InsertSlotMenuItem,             // Shared style for the effect picker's rows
        LfoMenuItem,                    // Shared style for the LFO card's two dropdowns' rows
        WaveformDisplayMenuItem,        // Shared style for the waveform display options menu's rows
        ModulationChipMenuItem,         // The rows of a chip's right-click list
    };

    enum ScrollBarHorizontalType
    {
        AhdsrScrollBarHorizontal,       // The envelope graph's time-axis scrollbar, under the graph
        ModulatorRackScrollBarHorizontal, // The modulator rack's scrollbar, in the strip under its cards
    };

    enum PanelType
    {
        AhdsrPanel,                     // The anchor amplitude envelope card's own panel shell
        HarmonicBorderPanel,            // The border panel around the harmonic editor viewport
        HarmonicContentPanel,           // The scrolled content panel holding the harmonic sliders
        FloatingWindowPanel,            // A floating window -- headered, and fixed on neither axis, since the user resizes it
        InsertSlotPanel,                // One of the chain's five insert slots -- headered, and fixed on neither axis, for the same reason the locked slot is not
        HarmonicGlobalsPanel,           // The harmonic chain's locked slot -- headered, and fixed on neither axis, because the strip derives every slot's size
        LfoPanel,                       // The drawable LFO's card in the modulator rack -- headered, and fixed on both axes
        EnvelopePanel,                  // An added envelope's card in the modulator rack -- headered, and fixed on both axes
        ModWheelPanel,                  // The mod wheel's card in the modulator rack -- headered, and fixed on both axes
        MainPanel,                      // The root container panel that hosts everything
        ModulationPanel,                // The bottom modulation panel
        ModulatorRackPanel,             // The darker area of the modulation panel where non-anchor modulators spawn
        OscillatorPanel,                // The panel for the overtone component
        OutputClipPanel,                // The lighter sub-panel behind the output module's two clip toggles
        OutputSectionPanel,             // Dummy placeholder for the future oscillator output section -- fixed-width, outline-only
        TabPanel,                       // The Generate/Mix/Effect/Assign tab panels
        TuningPanel,                    // The headerless fixed-size panel wrapping TuningComponent + the future scale/key-lock slot
        WaveformDisplayPanel,           // The generator row's waveform display -- fully resizable, both axes flex
        EffectFacePanel,                // One effect instance on the canvas -- headered, fixed on both axes at the face size
        NodePopupPanel,                 // The hover panel listing one node's cables -- headerless
        UnisonPopupPanel,               // The headerless panel a matrix output cell's unison opens in
    };

    //==============================================================================

    /**
        One colour role for one owner -- background, outline, text -- never a whole component.

        Each key resolves to a single StateColorConfig carrying that role's base/hover/select
        colours. A key may be shared across separate owning keys only when those owners are
        permanently co-located by design, which is what the <Owner><Family>_<Role> names mark. Two
        colours merely happening to match today is not a reason to share a key.
    */
    enum StateColorType
    {
        AhdsrTextLabelDraggable_Background,          // Shared field fill color for every envelope value readout
        CardShadow,                                  // The slight shadow a free-standing card casts
        AhdsrTextLabelDraggable_Outline,             // Shared field outline color for every envelope value readout
        AhdsrTextLabelDraggable_ValueDisplay,        // Shared value-text color for every envelope value readout
        AhdsrTextLabelStatic_Text,                   // Shared text color for the five stage-name labels
        AhdsrGraphButtonIcon_Background,             // The envelope graph's view-mode toggle fill color
        AhdsrGraphButtonIcon_Icon,                   // The envelope graph's view-mode toggle glyph color
        AhdsrGraphButtonIcon_Outline,                // The envelope graph's view-mode toggle outline color
        AhdsrGraph_Background,                       // The envelope graph's plotting-area fill color
        AhdsrGraph_Curve,                            // The envelope curve line, and the translucent fill beneath it
        AhdsrGraph_Handle,                           // The four stage-boundary node handles
        AhdsrGraph_Outline,                          // The envelope graph's border and its sustain-plateau divider lines
        AhdsrGraph_TensionHandle,                    // The three mid-segment curve-bend handles, deliberately distinct from the node handles
        AhdsrKnob_Background,                        // The anchor envelope's stage knobs' dial fill color
        AhdsrKnob_Outline,                           // The anchor envelope's stage knobs' dial outline and unfilled-track color
        AhdsrKnob_ValueDisplay,                      // The anchor envelope's stage knobs' filled value-arc color
        ControlBoxSliderHorizontal_Background,       // The harmonic editor control bar's zoom/slope sliders' box fill color
        ControlBoxSliderHorizontal_Outline,          // The harmonic editor control bar's zoom/slope sliders' box outline color
        ControlBoxSliderHorizontal_ValueDisplay,     // The harmonic editor control bar's zoom/slope sliders' value-bar fill color
        ConsoleButton_Background,                    // Shared fill color for the console's send and menu buttons
        ConsoleButton_Outline,                       // Shared outline color for the console's two buttons
        ConsoleButton_Text,                          // Shared glyph and label color for the console's two buttons
        ConsoleComponent_Background,                 // Fill behind the whole console
        ConsoleHeader_Background,                    // Fill behind the console's header strip
        ConsoleMenu_Background,                      // Shared fill color for the console header menu's rows
        ConsoleMenu_BackgroundDeepest,               // Row fill for the innermost open level list
        ConsoleMenu_Outline,                         // Shared outline color for the console header menu's rows
        ConsoleMenu_Text,                            // Shared text color for the console header menu's rows
        ConsoleMenuDropdown_ListBackground,          // Fill color behind the console header menu's opened list
        ConsoleMenuDropdown_ListOutline,             // Border color around the console header menu's opened list
        ConsoleTextEntry_Background,                 // The command field's fill color
        ConsoleTextEntry_Caret,                      // The command field's caret color
        ConsoleTextEntry_Outline,                    // The command field's outline color
        ConsoleTextEntry_Selection,                  // The command field's fill behind selected text
        ConsoleTextEntry_Text,                       // The command field's text color
        ConsoleTextTerminal_Background,              // The console terminal's fill color
        ConsoleTextTerminal_Highlight,               // The console terminal's color for a line reporting a config change
        ConsoleTextTerminal_Outline,                 // The console terminal's outline color
        ConsoleTextTerminal_ScrollBar,               // The console terminal's scrollbar thumb
        ConsoleTextTerminal_Selection,               // The console terminal's fill behind selected text
        ConsoleTextTerminal_Text,                    // The console terminal's color for an ordinary line
        KeyboardStrip_Background,                    // The keyboard strip's fill behind every section
        KeyboardStrip_Outline,                       // The keyboard strip's top edge and the lines between its sections
        PianoKey_White,                              // A white key's fill; Select is the pressed colour
        PianoKey_Black,                              // A black key's fill; Select is the pressed colour
        PianoKey_Outline,                            // The line between two keys
        PianoKey_ScaleMarker,                        // The bar along the top of a key inside the keyboard's scale
        KeyboardWheel_Track,                         // A wheel's slot
        KeyboardWheel_Thumb,                         // A wheel's thumb; Hover and Select while dragged
        KeyboardWheel_Outline,                       // A wheel's slot outline
        BendRangeTextLabelDraggable_Background,      // The bend range labels' fill
        BendRangeTextLabelDraggable_Outline,         // The bend range labels' outline
        BendRangeTextLabelDraggable_ValueDisplay,    // The bend range labels' value text
        VoiceKeyboardBox_Background,                 // The box grouping the Keyboard caption and its toggle
        VoiceKeyboardBox_Outline,                    // That box's outline
        VoiceToggleButton_Background,                // The voice section's buttons' fill; Select while latched
        VoiceToggleButton_Outline,                   // The voice section's buttons' outline
        VoiceToggleButton_Text,                      // The voice section's buttons' label
        GlideOverlapButton_Text,                     // The Always / Overlap switch's label
        VoiceTextLabelDraggable_Background,          // The Voices and Glide values' fill
        VoiceTextLabelDraggable_Outline,             // The Voices and Glide values' outline
        VoiceTextLabelDraggable_ValueDisplay,        // The Voices and Glide values' text
        VoiceTextLabelStatic_Text,                   // The Voices and Glide captions' text
        HarmonicBorderPanel_Background,              // The harmonic editor's border panel fill color
        HarmonicBorderPanel_OutlineMain,              // The harmonic editor's border panel border color
        HarmonicBorderPanel_OutlineAccent,            // The harmonic editor's border panel accent color
        HarmonicBorderPanel_Selected,                 // Selected-state color passed down to the harmonic editor's border panel's children
        HarmonicBorderPanel_BackgroundHover,          // Hover background color passed down to the harmonic editor's border panel's children
        HarmonicBoxSliderVertical_Background,        // The harmonic grid's volume/phase sliders' box fill color
        HarmonicBoxSliderVertical_Outline,           // The harmonic grid's volume/phase sliders' box outline color
        HarmonicBoxSliderVertical_ValueDisplay,      // The harmonic grid's volume/phase sliders' value-bar fill color
        HarmonicEditor_Scrim,                        // The wash over the harmonics above the count -- drawn over the bars, which stay editable underneath
        Overtone_ExitArrow,                            // The generator's exit arrow, leaving the chain's locked slot upward into the tuning column -- static, so it has one tone and no states
        Overtone_RowDivider,                           // The rule between the generator's top row and its chain strip -- one owner for a line four panels used to draw two thirds of, and the locked slot's visible top edge
        EffectsStrip_Path,                             // The chain's flow line where it leaves a slot that acts on the signal
        EffectsStrip_PathInactive,                     // The chain's flow line where it leaves an EMPTY slot -- dimmed, so 'passes through untouched' reads
        FloatingWindowHeader_Text,                     // A floating window's title text color
        FloatingWindowDetachedStrip_Background,        // The fill of a detached window's strip
        FloatingWindowHeader_OutlineMain,              // A floating window's title bar border color
        FloatingWindowHeader_OutlineAccent,            // A floating window's title bar accent color
        FloatingWindowPanel_Background,                // A floating window's fill color
        FloatingWindowPanel_OutlineMain,               // A floating window's border color
        FloatingWindowPanel_OutlineAccent,             // A floating window's accent color
        FloatingWindowPanel_Selected,                  // Selected-state color passed down to a floating window's children
        FloatingWindowPanel_BackgroundHover,           // Hover background color passed down to a floating window's children
        InsertSlotHeader_Text,                         // An insert slot's title text color
        InsertSlotHeader_OutlineMain,                  // An insert slot's title strip border color
        InsertSlotHeader_OutlineAccent,                // An insert slot's title strip accent color
        InsertSlotPanel_Background,                    // An insert slot's fill color
        InsertSlotPanel_OutlineMain,                   // An insert slot's border color
        InsertSlotPanel_OutlineAccent,                 // An insert slot's accent color
        InsertSlotPanel_Selected,                      // Selected-state color passed down to an insert slot's children
        InsertSlotPanel_BackgroundHover,               // Hover background color passed down to an insert slot's children
        InsertSlotButtonText_Background,               // Fill color of an insert slot's target toggles
        InsertSlotButtonText_Outline,                  // Outline color of an insert slot's target toggles
        InsertSlotButtonText_Text,                     // Text color of an insert slot's target toggles
        InsertSlotTextLabelDraggable_Background,       // Fill color of an insert slot's three depth fields
        InsertSlotTextLabelDraggable_Outline,          // Outline color of an insert slot's three depth fields
        InsertSlotTextLabelDraggable_ValueDisplay,     // Text color of an insert slot's three depth fields
        InsertSlot_Disabled,                           // Label color of a target the occupying effect cannot reach -- painted, since no widget has a disabled state
        InsertSlot_Dummy,                              // Color of the "+" an EMPTY insert slot draws
        InsertSlotButtonIcon_Background,               // A node popup's icon button fill color
        InsertSlotButtonIcon_Outline,                  // A node popup's icon button outline color
        InsertSlotButtonIcon_Icon,                     // A node popup's icon button glyph color
        CurveEditor_Background,                        // A curve editor's plotting area fill color
        CurveEditor_Outline,                           // A curve editor's plotting area border color
        CurveEditor_Grid,                              // A curve editor's reference lines -- the remap's octave gridlines and its neutral-level line
        CurveEditor_Curve,                             // A curve editor's drawn line, and the translucent fill beneath it
        CurveEditor_Handle,                            // A curve editor's draggable control points
        CurveEditor_BendHandle,                        // A curve editor's mid-segment bend handles -- smaller, a secondary control on the line itself
        CurveEditor_SnapGrid,                          // A curve editor's snap grid -- the even divisions a drag lands on, behind the reference lines
        CurveEditor_GridStripText,                     // Text color of the division fields and snap toggle above the plotting area
        CurveEditor_GridStripOutline,                  // Outline color of those same three controls
        CurveEditorSnapButton_Background,              // Fill color of the snap toggle, whose Select entry is what keeps it lit while snap is on
        CurveEditorSnapButton_Text,                    // Text color of the snap toggle, which takes its own Select entry for the same reason
        CurveEditorTextLabelStatic_Text,               // Text color of the labels naming a curve editor's three strip controls
        HarmonicControlTextLabelStatic_Text,           // Text color of the harmonic editor's Zoom and Slope labels
        ModulationRow_Text,                            // Label colour of a modulator row's source name
        ModulationRowTextLabelDraggable_Background,    // Fill colour of a modulator row's depth field
        ModulationRowTextLabelDraggable_Outline,       // Outline colour of that field
        ModulationRowTextLabelDraggable_ValueDisplay,  // Text colour of that field
        ModulationRowButtonText_Background,            // Fill colour of a modulator row's bipolar toggle
        ModulationRowButtonText_Outline,               // Outline colour of that toggle
        ModulationRowButtonText_Text,                  // Text colour of that toggle
        ModulationRowButtonIcon_Background,            // Fill colour of a modulator row's delete icon
        ModulationRowButtonIcon_Outline,               // Outline colour of that icon
        ModulationRowButtonIcon_Icon,                  // Glyph colour of that icon
        ModulationBar_Background,                      // Fill of the assignment bar's background bar
        ModulationBar_Outline,                         // Outline of the assignment bar's background bar
        ModulationChip_Text,                           // Label colour of every assignment-bar chip; the FILL is the modulator's own accent, not a key
        ModulationChipMenu_Background,                 // Shared fill color for a chip menu's rows
        ModulationChipMenu_BackgroundDeepest,          // Row fill for the innermost open submenu, marking where the user currently is
        ModulationChipMenu_Outline,                    // Outline color for a chip menu's rows' bottom divider lines
        ModulationChipMenu_Text,                       // Text color for a chip menu's rows
        ModulationChipMenuDropdown_ListBackground,     // Fill color behind a chip menu's opened row list panel
        ModulationChipMenuDropdown_ListOutline,        // Border color around a chip menu's opened row list panel
        ModulatorAccent_AmpEnv,                        // The anchor amplitude envelope's type accent -- what identifies it wherever it is referenced
        ModulatorAccent_Lfo,                           // The drawable LFO's type accent, read the same way
        ModulatorAccent_ModWheel,                      // The mod wheel's type accent, read the same way
        ModMatrixStrip_Background,                     // Fill of a Mod Matrix strip
        ModMatrixStrip_Outline,                        // Outline of a Mod Matrix strip
        ModMatrixTextLabelStatic_Empty_Text,           // Text colour of the empty Mod Matrix tab's line
        ModMatrixTextLabelStatic_Name_Text,            // Text colour of a Mod Matrix strip's name
        ModMatrixTextLabelStatic_Amount_Text,          // Text colour of the label beside a Mod Matrix strip's amount
        ModMatrixAnalyzer_Background,                  // Fill of a Mod Matrix strip's analyzer
        ModMatrixAnalyzer_Base,                        // The analyzer's line where the user left the value
        ModMatrixAnalyzer_Live,                        // The analyzer's line where the modulation has the value now
        ModWheelCurveEditor_Marker,                    // The mod wheel graph's live marker
        LfoPanel_Background,                           // The LFO card's fill color -- the modulator cards' shared interior, not the panel's
        LfoPanel_OutlineMain,                          // The LFO card's border color
        LfoPanel_OutlineAccent,                        // The LFO card's accent color
        LfoPanel_Selected,                             // Selected-state color passed down to the LFO card's children
        LfoPanel_BackgroundHover,                      // Hover background color passed down to the LFO card's children
        LfoHeader_Text,                                // The LFO card's title text color
        LfoHeader_OutlineMain,                         // The LFO card's title strip border color
        LfoMenu_Background,                            // Fill color of the LFO card's two dropdowns and their rows
        LfoMenu_BackgroundDeepest,                     // Fill for a row in the innermost open submenu of those dropdowns
        LfoMenu_Outline,                               // Outline color of the LFO card's two dropdowns and their rows
        LfoMenu_Text,                                  // Text color of the LFO card's two dropdowns and their rows
        LfoMenuDropdown_ListBackground,                // Fill behind an open LFO dropdown's list, behind its rows
        LfoMenuDropdown_ListOutline,                   // Border color of that open list
        LfoTextLabelStatic_Text,                       // Text color of the labels naming the LFO card's three bottom controls
        LfoTextLabelDraggable_Background,              // Fill color of the LFO card's rate field
        LfoTextLabelDraggable_Outline,                 // Outline color of the LFO card's rate field
        LfoTextLabelDraggable_ValueDisplay,            // Text color of the LFO card's rate field
        LfoSnapButton_Background,                      // Fill color of the LFO's snap toggle, whose Select entry keeps it lit while snap is on
        LfoSnapButton_Text,                            // Text color of the LFO's snap toggle, with its own Select entry for the same reason
        HarmonicGlobalsPanel_Background,               // The locked slot's fill color
        HarmonicGlobalsPanel_OutlineMain,              // The locked slot's border color
        HarmonicGlobalsPanel_OutlineAccent,            // The locked slot's accent color
        HarmonicGlobalsPanel_Selected,                 // Selected-state color passed down to the locked slot's children
        HarmonicGlobalsPanel_BackgroundHover,          // Hover background color passed down to the locked slot's children
        HarmonicGlobalsTextLabelDraggable_Background,  // Fill color of each of the locked slot's three value fields
        HarmonicGlobalsTextLabelDraggable_Outline,     // Outline color of each of the locked slot's three value fields
        HarmonicGlobalsTextLabelDraggable_ValueDisplay,// Text color of each of the locked slot's three value fields
        HarmonicGlobalsTextLabelStatic_Text,           // Text color of each of the locked slot's three descriptor labels
        HarmonicContentPanel_Background,              // The harmonic editor's scrolled content panel fill color
        HarmonicContentPanel_OutlineMain,              // The harmonic editor's scrolled content panel border color
        HarmonicContentPanel_OutlineAccent,            // The harmonic editor's scrolled content panel accent color
        HarmonicContentPanel_Selected,                 // Selected-state color passed down to the harmonic content panel's children
        HarmonicContentPanel_BackgroundHover,          // Hover background color passed down to the harmonic content panel's children
        HeaderButton_Background,                    // Shared fill color for every header's close/minimize button
        HeaderButton_Outline,                       // Shared outline color for every header's close/minimize button
        HeaderButton_Text,                          // Shared glyph color for every header's close/minimize button
        MainPanel_Background,                        // The root container panel's fill color
        MainPanel_OutlineMain,                        // The root container panel's border color
        MainPanel_OutlineAccent,                      // The root container panel's accent color
        MainPanel_Selected,                           // Selected-state color passed down to the root panel's children
        MainPanel_BackgroundHover,                    // Hover background color passed down to the root panel's children
        ModulationHeader_Text,                         // The modulation panel's header title text color
        ModulationHeader_OutlineMain,                  // The modulation panel's header button-outline/divider-line color
        ModulationHeader_OutlineAccent,                // The modulation panel's header decorative bar/edge highlight color
        ModulationPanel_Background,                   // The bottom modulation panel's fill color
        ModulationPanel_OutlineMain,                  // The bottom modulation panel's border color
        ModulationPanel_OutlineAccent,                // The bottom modulation panel's accent color
        ModulationPanel_Selected,                      // Selected-state color passed down to the modulation panel's children
        ModulationPanel_BackgroundHover,               // Hover background color passed down to the modulation panel's children
        AhdsrScrollBarHorizontal_Track,                // The envelope scrollbar's groove color
        AhdsrScrollBarHorizontal_Thumb,                // The envelope scrollbar's thumb color; hover/select states carry its feedback
        ModulatorRackPanel_Background,                 // The modulator rack's fill color -- deliberately darker than the panel it sits in
        ModulatorRackPanel_OutlineMain,                // The modulator rack's border color
        ModulatorRackPanel_OutlineAccent,              // The modulator rack's accent color
        ModulatorRackPanel_Selected,                   // Selected-state color passed down to the modulator rack's children
        ModulatorRackPanel_BackgroundHover,            // Hover background color passed down to the modulator rack's children
        MusicalScaleComponent_Background,               // Fill behind the scale unit, drawn inside the same box as its outline
        MusicalScaleComponent_Outline,                   // The scale unit's own surrounding box outline color
        // One key per role across BOTH dropdowns and their rows, not per dropdown: key and
        // scale sit in adjacent rows of one unit, are built from one config key, and are the
        // rule-7 case of owners co-located by design rather than by coincidence.
        MusicalScaleMenu_Background,                     // Shared fill color for the scale unit's two triggers and their row lists
        MusicalScaleMenu_BackgroundDeepest,              // Row fill for the innermost open submenu, marking which collection the user is inside
        MusicalScaleMenu_Outline,                        // Shared outline color for both triggers and their rows' divider lines
        MusicalScaleMenu_Text,                           // Shared text color for both triggers and their row lists
        MusicalScaleMenuDropdown_ListBackground,         // Fill behind a whole open scale-unit list panel
        MusicalScaleMenuDropdown_ListOutline,            // Border around a whole open scale-unit list panel
        MusicalScaleTextLabelStatic_Text,                // Text color for the scale unit's Key and Scale labels
        MusicalScaleToggleButton_Background,             // The coarse-pitch toggle's fill color -- its Select state is what the latched toggle paints
        MusicalScaleToggleButton_Outline,                // The coarse-pitch toggle's border color
        MusicalScaleToggleButton_Text,                   // The coarse-pitch toggle's label color
        OscillatorHeader_Text,                          // The oscillator panel's header title text color
        OscillatorHeader_OutlineMain,                   // The oscillator panel's header button-outline/divider-line color
        OscillatorHeader_OutlineAccent,                 // The oscillator panel's header decorative bar/edge highlight color
        OscillatorPanel_Background,                    // The overtone (oscillator) panel's fill color
        OscillatorPanel_OutlineMain,                   // The overtone (oscillator) panel's border color
        OscillatorPanel_OutlineAccent,                 // The overtone (oscillator) panel's accent color
        OscillatorPanel_Selected,                      // Selected-state color passed down to the oscillator panel's children
        OscillatorPanel_BackgroundHover,               // Hover background color passed down to the oscillator panel's children
        OutputSectionPanel_Background,                 // Dummy output-section panel fill color (Transparent -- outline-only test placeholder)
        OutputSectionPanel_OutlineMain,                 // Dummy output-section panel border color
        OutputSectionPanel_OutlineAccent,               // Dummy output-section panel accent color
        OutputSectionPanel_Selected,                    // Selected-state color passed down to the dummy output-section panel's children
        OutputSectionPanel_BackgroundHover,             // Hover background color passed down to the output module's children
        OutputClipPanel_Background,                     // Fill of the output module's clip sub-panel -- lighter than the module, so the pair reads as connected
        OutputClipPanel_OutlineMain,                    // Border of that sub-panel -- Transparent, so it reads as a band rather than a second box
        // Kept separate from the envelope card's equivalents even though several currently resolve
        // to the same palette role. Rule 7 shares a colour key only between owners that are
        // permanently co-located by design; a modulator card and an oscillator's output module are
        // not, and merging them would make restyling one silently restyle the other.
        OutputKnob_Background,                          // The output module's level knob fill color
        OutputKnob_Outline,                             // The output module's level knob border color
        OutputKnob_ValueDisplay,                        // The output module's level knob value-arc color
        OutputTextLabelDraggable_Background,            // The output module's level readout fill color
        OutputTextLabelDraggable_Outline,               // The output module's level readout border color
        OutputTextLabelDraggable_ValueDisplay,          // The output module's level readout text color
        OutputTextLabelStatic_Text,                     // The output module's Volume label text color
        // One key per role across both toggles, not per toggle: mute and invert sit side by side in
        // one row, are created from one config key, and are the rule-7 case of owners that are
        // co-located by design rather than by coincidence.
        OutputToggleButton_Background,                  // Shared fill color for the output module's mute and invert toggles -- its Select state is what a latched toggle paints
        OutputToggleButton_Outline,                     // Shared border color for the output module's two toggles
        OutputToggleButton_Text,                        // Shared label color for the output module's two toggles
        ChannelStripKnob_Background,                  // A mixer knob's fill
        ChannelStripKnob_Outline,                     // A mixer knob's outline
        ChannelStripKnob_Value,                       // A mixer knob's arc
        ChannelStripTitle_Text,                       // A mixer channel's title
        ChannelStripLabel_Text,                       // A mixer knob's label
        ChannelStrip_Background,                      // A mixer channel's fill
        ChannelStrip_Outline,                         // A mixer channel's outline
        ChannelStrip_Meter,                           // A mixer channel's level
        MatrixCellButton_Background,                  // A matrix cell's mode or count box fill
        MatrixCellButton_Outline,                     // A matrix cell's mode or count box outline
        MatrixCellButton_Text,                        // A matrix cell's mode or count box text
        MatrixCellField_Background,                   // A matrix cell's value fill
        MatrixCellField_Outline,                      // A matrix cell's value outline
        MatrixCellField_Text,                         // A matrix cell's value text
        MixMatrix_ModTint,                            // The tint behind the matrix's modulation half
        MixMatrix_OutputTint,                         // The tint behind the matrix's output half
        MixMatrix_Label,                              // The matrix's row and column labels
        MixMatrix_Glow,                               // A matrix row's wayfinding glow
        MixMatrix_DiagonalTint,                       // The tint behind the matrix's self-modulation cells
        MixMatrix_LabelEmpty,                         // A matrix row label while no generator feeds its slot
        MixMatrix_Background,                         // The matrix card's fill
        MixMatrix_Outline,                            // The matrix card's outline
        MixMatrix_Arrow,                              // The arrow on each row of the matrix's divider
        ConfirmPopup_Backdrop,                        // The colour dimming the window behind a confirm popup, drawn at the config's opacity
        ConfirmPopup_Background,                      // The confirm popup box's fill color
        ConfirmPopup_Outline,                         // The confirm popup box's border color
        ConfirmPopupTextLabelStatic_Message_Text,     // The confirm popup's question
        ConfirmPopupButton_Background,                // Shared fill color for the confirm popup's two buttons
        ConfirmPopupButton_Outline,                   // Shared border color for the confirm popup's two buttons
        ConfirmPopupButton_Text,                      // Shared label color for the confirm popup's two buttons
        ParameterPopup_Background,                    // The parameter popup's fill color
        ParameterPopup_Outline,                       // The parameter popup's border color
        // Three variants and three roles rather than one shared role (rule 9): the three labels say
        // different things and have to read differently, so their colours genuinely differ.
        ParameterPopupTextLabelStatic_Name_Text,      // The parameter popup's title, naming which parameter it is about
        ParameterPopupTextLabelStatic_Range_Text,     // The parameter popup's dimmest line, showing the parameter's range
        PresetBrowserComponent_Background,           // Fill behind the whole browser strip, spanning the buttons and the dropdown together
        TuningComponent_Background,                  // Fill behind the tuning unit, drawn inside the same box as its outline
        PresetBrowserButtonIcon_Background,          // The preset browser's back/forward/menu icon buttons fill color
        PresetBrowserButtonIcon_Outline,             // The preset browser's back/forward/menu icon buttons outline color
        PresetBrowserButtonIcon_Icon,                // The preset browser's back/forward/menu icon buttons glyph color
        PresetBrowserMenu_Background,                // Shared fill color for the preset browser's dropdown trigger and its row list
        PresetBrowserMenu_BackgroundDeepest,         // Row fill for the innermost open submenu, marking where the user currently is
        PresetBrowserMenu_Outline,                    // Shared outline color for the dropdown trigger and its rows' bottom divider lines
        PresetBrowserMenu_Text,                       // Shared text color for the dropdown trigger and its row list
        PresetBrowserMenuDropdown_ListBackground,     // Fill color behind the dropdown's opened row list panel
        PresetBrowserMenuDropdown_ListOutline,        // Border color around the dropdown's opened row list panel
        TabButton_Background,                       // The Generate/Mix/Effect/Assign tab buttons background color
        TabButton_Outline,                          // The Generate/Mix/Effect/Assign tab buttons outline color
        TabButton_Text,                             // The Generate/Mix/Effect/Assign tab buttons text color
        TabPanel_Background,                          // The Generate/Mix/Effect/Assign tab panels' fill color
        TabPanel_OutlineMain,                          // The Generate/Mix/Effect/Assign tab panels' border color
        TabPanel_OutlineAccent,                        // The Generate/Mix/Effect/Assign tab panels' accent color
        TabPanel_Selected,                             // Selected-state color passed down to the tab panels' children
        TabPanel_BackgroundHover,                      // Hover background color passed down to the tab panels' children
        TextEntry_Background,                          // Editable text field fill color
        TextEntry_Caret,                               // Editable text field blinking caret color
        TextEntry_Outline,                             // Editable text field outline color
        TextEntry_Selection,                           // Editable text field fill behind a selected run of text
        TextEntry_Text,                                // Editable text field text color
        TuningComponent_Outline,                       // The tuning unit's own surrounding box outline color
        TuningPanel_Background,                        // The tuning wrapping panel's fill color (Transparent -- pure layout wrapper, the parent panel shows through)
        TuningPanel_OutlineMain,                       // The tuning wrapping panel's border color (Transparent -- PanelComponent skips the border)
        TuningPanel_OutlineAccent,                     // The tuning wrapping panel's accent color
        TuningPanel_Selected,                          // Selected-state color passed down to the tuning wrapping panel's children
        TuningPanel_BackgroundHover,                   // Hover background color passed down to the tuning wrapping panel's children
        // Colour is identical across the general key and both variants (rule 9), so all three
        // TextLabelDraggableType keys share one role each rather than getting their own.
        TuningTextLabelDraggable_Background,          // Shared field fill color for every tuning draggable text label
        TuningTextLabelDraggable_Outline,             // Shared field outline color for every tuning draggable text label
        TuningTextLabelDraggable_ValueDisplay,        // Shared value-text color for every tuning draggable text label
        TuningTextLabelStatic_Text,                    // Shared descriptor-label text color naming each tuning field
        SpectrumMeasuredView_AxisText,                  // The spectrum view's decade frequency labels
        SpectrumMeasuredView_Grid,                      // The spectrum view's frequency and decibel gridlines
        SpectrumMeasuredView_Trace,                     // The spectrum view's magnitude curve
        WaveformComputedView_Trace,                     // The computed view's reconstructed-cycle line color
        WaveformComputedView_PhaseLine,                 // The computed view's fixed centre line, where a cycle is triggered from at zero randomization
        WaveformMeasuredView_Trace,                     // The measured view's oscilloscope line color
        WaveformDisplay_Label,                          // The waveform display's current-view label text color
        WaveformDisplayButtonIcon_Background,           // The waveform display's options button fill color
        WaveformDisplayButtonIcon_Icon,                 // The waveform display's options button glyph color
        WaveformDisplayButtonIcon_Outline,              // The waveform display's options button outline color
        WaveformDisplayMenu_Background,                 // Row fill color in the waveform display's options menu
        WaveformDisplayMenu_BackgroundDeepest,          // Row fill color in the deepest open submenu of that menu, so nesting depth reads at a glance
        WaveformDisplayMenu_Outline,                    // Row outline color in the waveform display's options menu
        WaveformDisplayMenu_Text,                       // Row text color in the waveform display's options menu
        WaveformDisplayMenuDropdown_ListBackground,     // Fill behind the whole open options list
        WaveformDisplayMenuDropdown_ListOutline,        // Outline around the whole open options list
        WaveformDisplayPanel_Background,                // Waveform-display panel fill color
        WaveformDisplayPanel_OutlineMain,               // Waveform-display panel border color
        WaveformDisplayPanel_OutlineAccent,             // Waveform-display panel accent color
        WaveformDisplayPanel_Selected,                  // Selected-state color passed down to the waveform-display panel's children
        WaveformDisplayPanel_BackgroundHover,           // Hover background color passed down to the waveform-display panel's children
        Manual_Background,                              // Fill behind a manual document
        Manual_Text,                                    // A manual document's body text
        Manual_Heading,                                 // A manual document's heading text
        Manual_Link,                                    // A manual document's link text
        Manual_CodeBackground,                          // Fill behind a manual document's code blocks
        Manual_TableLine,                               // The lines around and between a manual table's cells
        ManualViewerSidebar_Background,                 // Fill behind the manual viewer's contents sidebar
        ManualViewerButton_Background,                  // Shared fill color for the manual viewer's buttons
        ManualViewerButton_Outline,                     // Shared outline color for the manual viewer's buttons
        ManualViewerButton_Text,                        // Shared label color for the manual viewer's buttons
        ManualTooltip_Outline,                          // The manual tooltip's outline
        ManualOverlay_Outline,                          // Manual mode's outlines; Hover marks the hovered element
        ManualModeButtonIcon_Background,                // The manual-mode toggle's fill; Select while armed
        ManualModeButtonIcon_Outline,                   // The manual-mode toggle's outline
        ManualModeButtonIcon_Icon,                      // The manual-mode toggle's glyph
        EffectsCanvas_Background,                       // The effects canvas fill
        EffectsCanvas_Cable,                            // A sounding cable
        EffectsCanvas_CableSilenced,                    // A muted cable, or one a solo silences
        EffectsCanvas_CableSoloed,                      // A soloed cable
        EffectsCanvas_CableDelete,                      // The cable Alt+click would delete
        EffectsCanvas_Marquee,                          // The canvas marquee
        EffectsCanvas_Toast,                            // A canvas toast text
        EffectsCanvasButtonIcon_Background,             // The canvas Fit button's fill
        EffectsCanvasButtonIcon_Icon,                   // The canvas Fit button's glyph
        EffectsCanvasButtonIcon_Outline,                // The canvas Fit button's outline
        MenuStepperButtonIcon_Background,               // A menu stepper arrow's fill
        MenuStepperButtonIcon_Outline,                  // A menu stepper arrow's outline
        MenuStepperButtonIcon_Icon,                     // A menu stepper arrow's glyph
        EffectFace_NodeInput,                           // An effect input node at rest
        EffectFace_NodeOutput,                          // An effect output node at rest
        EffectFace_NodeHover,                           // The node under the pointer, and the keyboard's rings
        EffectFace_Selection,                           // A selected face's outline
        EffectVisualizer_Background,                    // An effect Visualizer's fill
        EffectVisualizer_Trace,                         // An effect Visualizer's trace
        EffectVisualizer_Grid,                          // An effect Visualizer's grid and border
        EffectVisualizer_Text,                          // An effect Visualizer's text
        EffectVisualizer_Tail,                          // A reverb Visualizer's tail ticks
    };

    enum TextEntryType
    {
        TextEntry,                              // The general editable text field, styled for a parameter value
        ConsoleTextEntry,                       // The console's command field
    };

    enum TextLabelDraggableType
    {
        AhdsrTextLabelDraggable,                // The envelope's four millisecond stage readouts
        AhdsrTextLabelDraggable_Sustain,        // The envelope's sustain readout, shown in decibels
        CurveEditorTextLabelDraggable,          // Shared style for a curve editor's two grid-division fields
        ModulationRowTextLabelDraggable,        // A modulator row's depth field, which reads as a percentage or in the target's own units
        ModMatrixTextLabelDraggable_Depth,      // A Mod Matrix block's depth field
        LfoTextLabelDraggable,                  // The LFO card's rate field, which shows either a frequency or a beat division
        BendRangeTextLabelDraggable,            // The pitch wheel's up and down range
        VoiceTextLabelDraggable,                // Voices and Glide
        InsertSlotTextLabelDraggable,           // Shared style for an insert slot's three depth fields
        HarmonicGlobalsTextLabelDraggable,      // Shared style for the locked slot's phase and randomization fields
        HarmonicGlobalsTextLabelDraggable_Count,// The locked slot's count field, whose 1..512 range needs a skewed drag
        MatrixCellField,                        // A matrix cell's value
        MatrixCellCountField,                   // An output cell's draggable unison voice count
        UnisonPopupField,                       // A value in the unison popup
        OutputTextLabelDraggable,               // The oscillator output module's level readout, shown in decibels
        TuningTextLabelDraggable,               // Every tuning field but octave (semitone, cent, coarse pitch, frequency offset)
        TuningTextLabelDraggable_Octave,        // The octave field (coarser sensitivity)
        EffectEditorValueField,                 // An effect editor window's value field under each knob
    };

    enum TextLabelStaticType
    {
        AhdsrTextLabelStatic,                   // The labels naming each of the envelope's five stages
        ModulationRowTextLabelStatic,           // The label naming which modulator a row in the parameter popup is
        CurveEditorTextLabelStatic,             // Shared style for the labels naming a curve editor's three strip controls
        HarmonicControlTextLabelStatic,         // Shared style for the harmonic editor's Zoom and Slope labels
        HarmonicGlobalsTextLabelStatic,         // Shared style for the labels naming the locked slot's three fields
        KeyboardHighlightTextLabelStatic,       // The "Keyboard Highlight" caption, centred over the scale section
        LfoTextLabelStatic,                     // Shared style for the labels naming the LFO card's three bottom controls
        MusicalScaleTextLabelStatic,            // The descriptor labels naming the scale unit's two menus
        VoiceTextLabelStatic,                   // The Voices and Glide captions
        ChannelStripTitle,                      // A mixer channel's title
        ChannelStripLabel,                      // A mixer knob's label
        OutputTextLabelStatic,                  // The label naming the oscillator output module's level knob
        ConfirmPopupTextLabelStatic_Message,    // The confirm popup's question
        ParameterPopupTextLabelStatic_Name,     // The parameter popup's title
        ParameterPopupTextLabelStatic_Range,    // The parameter popup's range hint
        TuningTextLabelStatic,                  // The descriptor labels naming each tuning field
        WaveformDisplayTextLabelStatic,         // The Scale and Time captions in the waveform display's bar
        EffectFaceTextLabelStatic,              // The name under each effect face knob
        NodePopupTextLabelStatic,               // The node popup's cable labels
        UnisonPopupLabel,               // A row label in the unison popup
        ModMatrixTextLabelStatic_Empty,         // The one line the Mod Matrix tab shows when nothing is modulated
        ModMatrixTextLabelStatic_Name,          // The name in a Mod Matrix strip's header
        ModMatrixTextLabelStatic_Amount,        // The label above a Mod Matrix card's amount field
        ModMatrixTextLabelStatic_BlockName,     // A Mod Matrix block's modulator name
    };

    enum TextTerminalType
    {
        ConsoleTextTerminal,            // The console's scrolling log
    };

    enum ViewportHorizontalType
    {
        HarmonicViewportHorizontal,     // The horizontal viewport inside the harmonic editor
        ModMatrixViewportHorizontal,    // The Mod Matrix tab's sideways-scrolling strip row
        ModulatorRackViewportHorizontal, // The modulator rack's sideways-scrolling row of cards
        ModulationBarViewportHorizontal, // The assignment bar's sideways-scrolling row of chips
    };

    enum ViewportVerticalType
    {
        TabAreaViewportVertical,        // The vertical viewport wrapping the generate tab's panel
        ManualViewport,                 // The manual viewer's document and sidebar, and the manual tooltip's document
        ModMatrixBodyViewport,          // A Mod Matrix strip's scrolling list of assignment blocks
    };

    //==============================================================================

    /** Which harmonic editor instance to tune. */
    enum HarmonicEditorType
    {
        HarmonicEditor,                 // The default HarmonicEditor configuration
    };

    /** Which harmonic-chain strip to style. */
    enum EffectsStripType
    {
        EffectsStripComponent,          // The generator's lower bar -- six slots right to left, with the flow drawn between them
    };

    /**
        Which floating-window style to draw.

        One entry, and expected to stay one: every floating window is the same object hosting
        different content, so a second style would be a second place for the same numbers.
    */
    enum FloatingWindowType
    {
        FloatingWindow,                 // The one floating-window style, shared by every pop-out editor
    };

    /** Which harmonic-chain insert slot to style. */
    enum InsertSlotType
    {
        InsertSlotComponent,            // One of the chain's five insert slots -- empty dummy or an effect's compact face
    };

    enum EffectFaceType
    {
        EffectFace,                     // The one face every effect type shares
    };

    enum NodePopupType
    {
        NodePopup,                      // The canvas's node popup
    };

    enum EffectsCanvasType
    {
        EffectsCanvas,                  // The Effects tab's canvas
    };

    /** Which confirm popup style to draw. */
    enum ConfirmPopupType
    {
        ConfirmPopup,                   // The one confirmation box, raised before a destructive action
    };

    /** Which channel strip to draw. */
    enum ChannelStripType
    {
        ChannelStrip,                   // One mixer channel
    };

    /** Which mixer matrix to draw. */
    enum MixMatrixType
    {
        MixMatrix,                      // The Mix tab's 8x16 grid
    };

    /** Which routing strip to draw. */
    enum RoutingStripType
    {
        RoutingStrip,                   // The OSC tab's slots and cables
    };

    /** Which generator list to draw. */
    enum GeneratorListType
    {
        GeneratorList,                  // The OSC tab's stack of generators
    };

    /** Which '+' slot to draw at the end of a generator list. */
    enum GeneratorAddSlotType
    {
        GeneratorAddSlot,               // The slot that adds a generator
    };

    /** Which console style to draw. */
    enum ConsoleType
    {
        ConsoleComponent,               // The logging and command window
    };

    /** Which manual style to draw. */
    enum ManualType
    {
        Manual,                         // The manual's document, viewer, tooltip and overlay
    };

    /** Which keyboard strip style to draw. */
    enum KeyboardStripType
    {
        KeyboardStrip,                  // The performance strip along the editor's bottom edge
    };

    /** Which mod wheel card style to draw. */
    enum ModWheelType
    {
        ModWheel,                       // The mod wheel's card in the modulator rack
    };

    /** Which voice section style to draw. */
    enum VoiceSectionType
    {
        VoiceSection,                   // The keyboard strip's voice and glide controls
    };

    /** Which wheel style to draw. */
    enum WheelType
    {
        KeyboardWheel,                  // Both wheels on the keyboard strip
    };

    /** Which drawable-curve editor style to draw. */
    enum CurveEditorType
    {
        RemapCurveEditor,               // The remap insert's curve, opened in a floating window
        LfoCurveEditor,                 // The LFO's curve, on the card face and in its pop-out
        ModWheelCurveEditor             // The mod wheel's remap graph on its card
    };

    /** Which harmonic-chain locked slot to style. */
    enum LfoType
    {
        Lfo                             // The drawable LFO's card in the modulator rack
    };

    enum ModulationRowType
    {
        ModulationRow                   // One assignment's row inside the parameter popup
    };

    enum ModulationBarType
    {
        ModulationBar                   // The always-present assignment bar across the top of the modulator dock
    };

    enum ModMatrixType
    {
        ModMatrix                       // The Assign tab's Mod Matrix: its strip row, strips, blocks and analyzers
    };

    enum ModulationChipType
    {
        ModulationChip                  // Shared style for every chip on that bar -- the fill is the modulator's accent, not this key
    };

    enum HarmonicGlobalsType
    {
        HarmonicGlobalsComponent,       // The chain's locked slot -- phase, randomization and harmonic count
    };

    /** Which per-oscillator musical scale unit to style. */
    enum MusicalScaleType
    {
        MusicalScaleComponent,          // The per-oscillator key/scale unit, shared by every oscillator type
    };

    /** Which overtone generator instance to configure. */
    enum OutputSectionType
    {
        OutputSectionComponent,         // The per-oscillator output module, shared by every oscillator type
    };

    enum OvertoneType
    {
        OvertoneComponent,              // The default OvertoneComponent configuration
    };

    /** Which preset browser instance to style. */
    enum ParameterPopupType
    {
        ParameterPopup,                         // The one per-parameter popup, raised by right-click on any parameter control
    };

    enum PresetType
    {
        PresetBrowserComponent,         // The default PresetBrowserComponent configuration (all except exceptions below)
        PresetBrowserComponentMain      // The preset browser for the main window.
    };
    /** Which menu stepper to style. */
    enum MenuStepperType
    {
        EffectEditorMenuStepper,        // Every effect editor's mode and option menus
    };

    enum TuningType
    {
        TuningComponent,                // The default TuningComponent configuration
    };

    /** Which computed-waveform view instance to style. */
    enum WaveformComputedViewType
    {
        WaveformComputedViewComponent,  // The waveform display's computed-cycle view
    };

    /** Which measured-spectrum view instance to style. */
    enum SpectrumMeasuredViewType
    {
        SpectrumMeasuredViewComponent,  // The waveform display's spectrum analyser view
    };

    /** Which measured-waveform view instance to style. */
    enum WaveformMeasuredViewType
    {
        WaveformMeasuredViewComponent,  // The waveform display's triggered oscilloscope view
    };

    /** Which waveform display instance to style. */
    enum WaveformDisplayType
    {
        WaveformDisplayComponent,       // The generator row's computed-waveform block
    };


}
