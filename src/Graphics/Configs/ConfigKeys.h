/*
  ==============================================================================

    ConfigKeys.h
    Created: 28 Jun 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

//==============================================================================

/*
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
       TuningTextLabelDraggable, TuningTextLabelDraggable_CoarsePitch, TuningTextLabelDraggable_Octave.
    5. When one general config is not enough and a component needs several for different
       targets, append the distinguishing style to the name (no underscore), e.g.
       TuningTextLabelDraggableBold, TuningTextLabelDraggableItalic.

    These enums live here (not in ConfigFactory) so configs can hold child keys without a
    circular include against ConfigFactory.
*/
namespace ConfigKeys
{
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
        PresetBrowserButtonIcon,        // Shared style for the preset browser's back/forward/menu icon buttons
    };

    enum ButtonTextType
    {
        CloseButton,                    // Shared style for every header close (X) button
        MinimizeButton,                 // Shared style for every header minimize (-) button
        TabButton,                      // The GENERATE/MIX/EFFECT/ASSIGN tab buttons
    };

    enum HeaderType
    {
        ModulationHeader,               // The header for the modulation panel
        OscillatorHeader,               // The header for the overtone (oscillator) panel
    };

    enum PanelType
    {
        HarmonicBorderPanel,            // The border panel around the harmonic editor viewport
        HarmonicContentPanel,           // The scrolled content panel holding the harmonic sliders
        MainPanel,                      // The root container panel that hosts everything
        ModulationPanel,                // The bottom modulation panel
        OscillatorPanel,                // The panel for the overtone component
        TabPanel,                       // The GENERATE/MIX/EFFECT/ASSIGN tab panels
    };

    enum TextLabelDraggableType
    {
        TuningTextLabelDraggable,               // General whole-number tuning fields (semitone, cent, frequency offset)
        TuningTextLabelDraggable_CoarsePitch,   // The 2-decimal coarse-pitch field
        TuningTextLabelDraggable_Octave,        // The octave field (finer sensitivity)
    };

    enum TextLabelStaticType
    {
        TuningTextLabelStatic,          // The descriptor labels naming each tuning field
    };

    enum ViewportHorizontalType
    {
        HarmonicViewportHorizontal,     // The horizontal viewport inside the harmonic editor
    };

    //Units
    enum PresetType
    {
        PresetBrowserComponent,         // The default PresetBrowserComponent configuration (all except exceptions below)
    };
    enum TuningType
    {
        TuningComponent,                // The default TuningComponent configuration
    };


}
