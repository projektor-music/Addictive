/*
  ==============================================================================

    ManualAnchors.cpp
    Created: 4 Oct 2026 10:46:29pm
    Author:  Projektor

  ==============================================================================
*/

#include "ManualAnchors.h"

//==============================================================================

juce::StringArray ManualAnchors::all()
{
    return { interfaceChapter,
             manual,
             keyboardNavigation,
             header,
             headerTabGenerate,
             headerTabMix,
             headerTabEffect,
             headerTabAssign,
             headerManualMode,
             presetBrowser,
             presetBrowserPrevious,
             presetBrowserNext,
             presetBrowserPreset,
             presetBrowserMenu,
             presetBrowserManual,
             panel,
             panelClose,
             panelMinimize,
             panelPopOut,
             generate,
             overtone,
             tuning,
             musicalScale,
             harmonicEditor,
             harmonicEditorZoom,
             harmonicEditorSlope,
             waveform,
             waveformViewComputed,
             waveformViewMeasured,
             waveformViewSpectrum,
             waveformScale,
             waveformTime,
             output,
             effectsStrip,
             harmonicGlobals,
             insertSlot,
             insertSlotTargetVolume,
             insertSlotTargetPhase,
             insertSlotTargetRatio,
             insertSlotDepthVolume,
             insertSlotDepthPhase,
             insertSlotDepthRatio,
             insertSlotPopOut,
             remap,
             modulation,
             modulationChip,
             ampEnv,
             ampEnvGraph,
             ampEnvFit,
             ampEnvScroll,
             lfo,
             lfoPopOut,
             modWheelCard,
             parameterPopup,
             parameterPopupValue,
             modulationRow,
             modulationRowDepth,
             modulationRowBipolar,
             modulationRowRemove,
             keyboard,
             keyboardKeys,
             voices,
             voicesQwerty,
             keyboardScale,
             console,
             consoleMenu,
             consoleTerminal,
             consoleEntry,
             consoleSend };
}
