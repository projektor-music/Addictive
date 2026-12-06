/*
  ==============================================================================

    ManualAnchors.h
    Created: 4 Oct 2026 10:46:29pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================

/**
    Every hand-written manual anchor, so an anchor string is spelled once.

    An element bound to a parameter or domain-state entry takes that ID as its anchor and is not listed
    here. The interface's own anchor is named interfaceChapter because `interface` is a Windows macro.
*/
namespace ManualAnchors
{
    inline const juce::String interfaceChapter { "interface" };

    inline const juce::String manual { "manual" };

    /** The '+' slot at the end of the generator list. */
    inline const juce::String generatorAdd { "generator.add" };

    /** The Mix tab's grid. */
    inline const juce::String mixMatrix { "mix.matrix" };

    /** A mixer channel strip. */
    inline const juce::String mixStrip { "mix.strip" };

    /** A matrix output cell's level. */
    inline const juce::String mixSend { "mix.send" };

    /** A matrix output cell's unison. */
    inline const juce::String mixUnison { "mix.unison" };

    /** A matrix modulation cell's mode. */
    inline const juce::String mixModes { "mix.modes" };

    /** The cables on the OSC tab. */
    inline const juce::String routingCables { "routing.cables" };

    /** A matrix slot on the OSC tab. */
    inline const juce::String routingSlot { "routing.slot" };

    /** The header menu's Remove Generator entry. */
    inline const juce::String generatorRemove { "generator.remove" };

    inline const juce::String keyboardNavigation { "keyboardNavigation" };

    inline const juce::String header { "header" };
    inline const juce::String headerTabGenerate { "header.tabGenerate" };
    inline const juce::String headerTabMix { "header.tabMix" };
    inline const juce::String headerTabEffect { "header.tabEffect" };
    inline const juce::String headerTabAssign { "header.tabAssign" };
    inline const juce::String headerManualMode { "header.manualMode" };

    inline const juce::String presetBrowser { "presetBrowser" };
    inline const juce::String presetBrowserPrevious { "presetBrowser.previous" };
    inline const juce::String presetBrowserNext { "presetBrowser.next" };
    inline const juce::String presetBrowserPreset { "presetBrowser.preset" };
    inline const juce::String presetBrowserName { "presetBrowser.name" };
    inline const juce::String presetBrowserMenu { "presetBrowser.menu" };
    inline const juce::String presetBrowserManual { "presetBrowser.manual" };

    inline const juce::String panel { "panel" };
    inline const juce::String panelClose { "panel.close" };
    inline const juce::String panelMinimize { "panel.minimize" };
    inline const juce::String panelPopOut { "panel.popOut" };

    inline const juce::String windowMenu { "window.menu" };

    inline const juce::String generate { "generate" };

    inline const juce::String overtone { "overtone" };

    inline const juce::String tuning { "tuning" };

    inline const juce::String musicalScale { "musicalScale" };

    inline const juce::String harmonicEditor { "harmonicEditor" };
    inline const juce::String harmonicEditorZoom { "harmonicEditor.zoom" };
    inline const juce::String harmonicEditorSlope { "harmonicEditor.slope" };

    inline const juce::String waveform { "waveform" };
    inline const juce::String waveformViewComputed { "waveform.viewComputed" };
    inline const juce::String waveformViewMeasured { "waveform.viewMeasured" };
    inline const juce::String waveformViewSpectrum { "waveform.viewSpectrum" };
    inline const juce::String waveformScale { "waveform.scale" };
    inline const juce::String waveformTime { "waveform.time" };

    inline const juce::String output { "output" };

    inline const juce::String effectsStrip { "effectsStrip" };

    inline const juce::String harmonicGlobals { "harmonicGlobals" };

    inline const juce::String insertSlot { "insertSlot" };
    inline const juce::String insertSlotTargetVolume { "insertSlot.targetVolume" };
    inline const juce::String insertSlotTargetPhase { "insertSlot.targetPhase" };
    inline const juce::String insertSlotTargetRatio { "insertSlot.targetRatio" };
    inline const juce::String insertSlotDepthVolume { "insertSlot.depthVolume" };
    inline const juce::String insertSlotDepthPhase { "insertSlot.depthPhase" };
    inline const juce::String insertSlotDepthRatio { "insertSlot.depthRatio" };
    inline const juce::String insertSlotMenu { "insertSlot.menu" };
    inline const juce::String insertSlotPopOut { "insertSlot.popOut" };
    inline const juce::String insertSlotBypass { "insertSlot.bypass" };
    inline const juce::String harmonicFilter { "harmonicFilter" };
    inline const juce::String disperser { "disperser" };

    inline const juce::String remap { "remap" };

    inline const juce::String modulation { "modulation" };
    inline const juce::String modulationChip { "modulation.chip" };
    inline const juce::String modulatorAdd { "modulation.add" };

    inline const juce::String ampEnv { "ampEnv" };
    inline const juce::String ampEnvGraph { "ampEnv.graph" };
    inline const juce::String ampEnvFit { "ampEnv.fit" };
    inline const juce::String ampEnvScroll { "ampEnv.scroll" };

    inline const juce::String envelope { "envelope" };

    inline const juce::String lfo { "lfo" };
    inline const juce::String lfoPopOut { "lfo.popOut" };

    inline const juce::String modWheelCard { "modWheelCard" };

    inline const juce::String parameterPopup { "parameterPopup" };
    inline const juce::String parameterPopupValue { "parameterPopup.value" };

    inline const juce::String modulationRow { "modulationRow" };
    inline const juce::String modulationRowDepth { "modulationRow.depth" };
    inline const juce::String modulationRowBipolar { "modulationRow.bipolar" };
    inline const juce::String modulationRowRemove { "modulationRow.remove" };
    inline const juce::String modMatrix { "modMatrix" };
    inline const juce::String modMatrixStrip { "modMatrixStrip" };
    inline const juce::String modMatrixStripBypass { "modMatrixStrip.bypass" };
    inline const juce::String modMatrixStripCloseAll { "modMatrixStrip.closeAll" };
    inline const juce::String modMatrixStripAmount { "modMatrixStrip.amount" };
    inline const juce::String modMatrixStripAnalyzer { "modMatrixStrip.analyzer" };
    inline const juce::String modMatrixAddModulator { "modMatrixStrip.addModulator" };
    inline const juce::String modMatrixAddParameter { "modMatrix.addParameter" };

    inline const juce::String keyboard { "keyboard" };
    inline const juce::String keyboardKeys { "keyboard.keys" };

    /** The keyboard's two bend range labels, one entry. */
    inline const juce::String keyboardBendRange { "keyboard.bendRange" };

    inline const juce::String voices { "voices" };
    inline const juce::String voicesQwerty { "voices.qwerty" };

    inline const juce::String keyboardScale { "keyboardScale" };

    inline const juce::String console { "console" };
    inline const juce::String consoleMenu { "console.menu" };
    inline const juce::String consoleTerminal { "console.terminal" };
    inline const juce::String consoleEntry { "console.entry" };
    inline const juce::String consoleSend { "console.send" };

    inline const juce::String effects { "effects" };
    inline const juce::String effectsCanvas { "effectsCanvas" };
    inline const juce::String effectsCanvasFit { "effectsCanvas.fit" };
    inline const juce::String effectFace { "effectFace" };
    inline const juce::String effectFaceBypass { "effectFace.bypass" };
    inline const juce::String effectFaceRemove { "effectFace.remove" };
    inline const juce::String effectParameter { "effectParameter" };
    inline const juce::String effectEditorMode { "effectEditor.mode" };
    inline const juce::String effectEditorOption { "effectEditor.option" };
    inline const juce::String nodePopup { "nodePopup" };
    inline const juce::String nodePopupGain { "nodePopup.gain" };
    inline const juce::String nodePopupMute { "nodePopup.mute" };
    inline const juce::String nodePopupSolo { "nodePopup.solo" };
    inline const juce::String nodePopupDelete { "nodePopup.delete" };
    inline const juce::String audioIn { "audioIn" };
    inline const juce::String audioOut { "audioOut" };

    inline const juce::String filter { "filter" };
    inline const juce::String filterType { "filter.type" };
    inline const juce::String filterSlope { "filter.slope" };
    inline const juce::String filterCutoff { "filter.cutoff" };
    inline const juce::String filterResonance { "filter.resonance" };
    inline const juce::String filterDrive { "filter.drive" };
    inline const juce::String filterKeyTrack { "filter.keyTrack" };
    inline const juce::String filterSpread { "filter.spread" };
    inline const juce::String filterPeakGain { "filter.peakGain" };
    inline const juce::String filterMix { "filter.mix" };
    inline const juce::String filterOutput { "filter.output" };

    inline const juce::String eq { "eq" };
    inline const juce::String eqCurve { "eq.curve" };
    inline const juce::String eqBandEnabled { "eq.bandEnabled" };
    inline const juce::String eqBandType { "eq.bandType" };
    inline const juce::String eqBandSlope { "eq.bandSlope" };
    inline const juce::String eqBandPlacement { "eq.bandPlacement" };
    inline const juce::String eqBandFreq { "eq.bandFreq" };
    inline const juce::String eqBandGain { "eq.bandGain" };
    inline const juce::String eqBandQ { "eq.bandQ" };
    inline const juce::String eqOutput { "eq.output" };
    inline const juce::String eqGainScale { "eq.gainScale" };

    inline const juce::String comp { "comp" };
    inline const juce::String compGraph { "comp.graph" };
    inline const juce::String compMode { "comp.mode" };
    inline const juce::String compDetector { "comp.detector" };
    inline const juce::String compThreshold { "comp.threshold" };
    inline const juce::String compRatio { "comp.ratio" };
    inline const juce::String compUpThreshold { "comp.upThreshold" };
    inline const juce::String compUpRatio { "comp.upRatio" };
    inline const juce::String compAttack { "comp.attack" };
    inline const juce::String compRelease { "comp.release" };
    inline const juce::String compKnee { "comp.knee" };
    inline const juce::String compDetectorLowCut { "comp.detectorLowCut" };
    inline const juce::String compStereoLink { "comp.stereoLink" };
    inline const juce::String compMakeup { "comp.makeup" };
    inline const juce::String compMix { "comp.mix" };

    inline const juce::String dist { "dist" };
    inline const juce::String distMode { "dist.mode" };
    inline const juce::String distDrive { "dist.drive" };
    inline const juce::String distBias { "dist.bias" };
    inline const juce::String distCharacter { "dist.character" };
    inline const juce::String distPreLowCut { "dist.preLowCut" };
    inline const juce::String distPreHighCut { "dist.preHighCut" };
    inline const juce::String distPostLowCut { "dist.postLowCut" };
    inline const juce::String distPostHighCut { "dist.postHighCut" };
    inline const juce::String distPostTilt { "dist.postTilt" };
    inline const juce::String distMix { "dist.mix" };
    inline const juce::String distOutput { "dist.output" };
    inline const juce::String distAutoGain { "dist.autoGain" };
    inline const juce::String distDcFilter { "dist.dcFilter" };
    inline const juce::String distPreFilter { "dist.preFilter" };
    inline const juce::String distPostFilter { "dist.postFilter" };

    inline const juce::String chorus { "chorus" };
    inline const juce::String chorusMode { "chorus.mode" };
    inline const juce::String chorusVoices { "chorus.voices" };
    inline const juce::String chorusRate { "chorus.rate" };
    inline const juce::String chorusDepth { "chorus.depth" };
    inline const juce::String chorusDrift { "chorus.drift" };
    inline const juce::String chorusDelay { "chorus.delay" };
    inline const juce::String chorusFeedback { "chorus.feedback" };
    inline const juce::String chorusSpread { "chorus.spread" };
    inline const juce::String chorusCharacter { "chorus.character" };
    inline const juce::String chorusLowCut { "chorus.lowCut" };
    inline const juce::String chorusHighCut { "chorus.highCut" };
    inline const juce::String chorusMix { "chorus.mix" };

    inline const juce::String delay { "delay" };
    inline const juce::String delayMode { "delay.mode" };
    inline const juce::String delayTimeMode { "delay.timeMode" };
    inline const juce::String delayTime { "delay.time" };
    inline const juce::String delayTime2 { "delay.time2" };
    inline const juce::String delayFeedback { "delay.feedback" };
    inline const juce::String delayFeedback2 { "delay.feedback2" };
    inline const juce::String delayLowCut { "delay.lowCut" };
    inline const juce::String delayHighCut { "delay.highCut" };
    inline const juce::String delayDrive { "delay.drive" };
    inline const juce::String delayModRate { "delay.modRate" };
    inline const juce::String delayModDepth { "delay.modDepth" };
    inline const juce::String delayMix { "delay.mix" };
    inline const juce::String delayWidth { "delay.width" };
    inline const juce::String delayDuckAmount { "delay.duckAmount" };
    inline const juce::String delayDuckRelease { "delay.duckRelease" };
    inline const juce::String delayDiffusion { "delay.diffusion" };

    inline const juce::String reverb { "reverb" };
    inline const juce::String reverbMode { "reverb.mode" };
    inline const juce::String reverbTonality { "reverb.tonality" };
    inline const juce::String reverbMix { "reverb.mix" };
    inline const juce::String reverbPreDelay { "reverb.preDelay" };
    inline const juce::String reverbSize { "reverb.size" };
    inline const juce::String reverbWidth { "reverb.width" };
    inline const juce::String reverbBalance { "reverb.balance" };
    inline const juce::String reverbErSize { "reverb.erSize" };
    inline const juce::String reverbErDiffusion { "reverb.erDiffusion" };
    inline const juce::String reverbErLowCut { "reverb.erLowCut" };
    inline const juce::String reverbErHighCut { "reverb.erHighCut" };
    inline const juce::String reverbDecay { "reverb.decay" };
    inline const juce::String reverbDiffusion { "reverb.diffusion" };
    inline const juce::String reverbDamping { "reverb.damping" };
    inline const juce::String reverbBassDecay { "reverb.bassDecay" };
    inline const juce::String reverbModRate { "reverb.modRate" };
    inline const juce::String reverbModDepth { "reverb.modDepth" };
    inline const juce::String reverbLowCut { "reverb.lowCut" };
    inline const juce::String reverbHighCut { "reverb.highCut" };
    inline const juce::String reverbDuckAmount { "reverb.duckAmount" };
    inline const juce::String reverbDuckRelease { "reverb.duckRelease" };
    inline const juce::String reverbShimmer { "reverb.shimmer" };
    /** Every hand-written anchor, top-level ones included, for the coverage test. */
    [[nodiscard]] juce::StringArray all();
}
