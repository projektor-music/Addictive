/*
  ==============================================================================

    ParameterScope.h
    Created: 11 Sep 2026 9:04:51pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>

//==============================================================================
/**
    Which part of the plugin a parameter or a domain-state entry belongs to.

    Exists so that "reset this component" is answerable at all. Before 2026-09-06 the only reset was
    the whole plugin, and the Init preset entry on the generator's and the modulation dock's own
    headers did nothing -- there was no way to say which parameters were theirs.

    **Declared at the parameter, not in a list somewhere else.** A separate list of IDs per component
    was the alternative and it loses silently: adding a parameter and forgetting to list it makes the
    init button quietly stop resetting it, with nothing to report. Stating the scope where the
    parameter is declared makes omitting it a compile error instead.

    **The same concept the local preset system will need.** Saving "the generator's preset" is the
    same question as resetting it -- which values are the generator's -- so this is a foundation
    rather than a fix for one menu entry.

    Nothing derives an index from the enum's value; the reset walk compares for equality, so the
    order is free to change.
*/
enum class ParameterScope
{
    /**
        Belongs to the plugin as a whole rather than to any one component.

        Currently EMPTY, and deliberately declared anyway: master output, global tuning reference and
        the interface's own settings all land here as soon as they exist, and an enumerator added
        later would need every declaration revisited to decide whether it moved. The exhaustiveness
        test in InitPresetTests covers it whether or not anything uses it.
    */
    Global,

    /** One overtone generator: its pitch, its harmonics, its chain, its output. */
    Oscillator1,
    Oscillator2, Oscillator3, Oscillator4, Oscillator5, Oscillator6, Oscillator7, Oscillator8,

    /**
        The modulation dock: the modulators themselves, and the wiring between them and everything
        else.

        The wiring is scoped HERE rather than to whatever it drives, because an assignment belongs to
        the modulator that makes it: initialising the dock clears every assignment, and initialising
        the generator leaves them standing over parameters that have just been reset.
    */
    Modulation,
    /** The Effects tab: every effect instance, its cables, and the canvas view. */
    Effects,

    /** The Mix tab: the cables into the slots, the matrix and the mixer channels. */
    Mix
};

/** The scope of generator `generator`, 0-based. */
[[nodiscard]] inline ParameterScope oscillatorScope(const int generator) noexcept
{
    constexpr std::array<ParameterScope, 8> scopes { ParameterScope::Oscillator1, ParameterScope::Oscillator2,
                                                     ParameterScope::Oscillator3, ParameterScope::Oscillator4,
                                                     ParameterScope::Oscillator5, ParameterScope::Oscillator6,
                                                     ParameterScope::Oscillator7, ParameterScope::Oscillator8 };
    return scopes[(size_t) generator];
}
