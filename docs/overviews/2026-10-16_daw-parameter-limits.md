# DAW parameter limits for ~1,840 plugin parameters

## 1. Hard limits per host

- VST3 itself allows up to 2^31 parameter IDs ([VST3 dev portal, Parameters and Automation](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical+Documentation/Parameters+Automation/Index.html)).
- The JUCE VST3 wrapper already registers 16 × 130 = 2,080 extra "MIDI CC" parameters for any plugin with MIDI input, so Addictive (`NEEDS_MIDI_INPUT TRUE`, `CMakeLists.txt:28`) exports about 3,920 VST3 parameters at 1,840 own parameters (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp:102-106`, `:1611`, `:1777-1791`; `VST_SDK/vst3sdk/pluginterfaces/vst/ivstmidicontrollers.h:107`).
- Ableton Live 12: the manual documents no registration limit, only that plug-ins with more than 64 parameters open with an empty, user-configured panel ([Live 12 manual, Using Plug-ins](https://www.ableton.com/en/live-manual/12/using-plug-ins/)).
- Ableton Live 12: the 128-parameter cap on the configured panel comes from user reports, not from an Ableton document ([Ableton forum, "128 parameters limitation"](https://forum.ableton.com/viewtopic.php?p=448994); [JUCE forum, post 15](https://forum.juce.com/t/replicating-kontakts-parameter-hiding-behaviour/28759)).
- Bitwig Studio 5: the user guide documents a searchable, unbounded parameter list and no count limit ([Bitwig user guide, Plug-ins](https://bitwig.com/userguide/latest/vst_plug-ins)).
- FL Studio 2024: no VST3 limit is documented, and the only reported limit is FPSDK parameter indices above 32,767 never reaching `ProcessParam` ([Image-Line forum, FHD_ParamMenu](https://forum.image-line.com/viewtopic.php?p=1708747)).
- Reaper 7: no limit is documented, and the changelog records performance work for large parameter counts, e.g. v7.23 "improve performance with large numbers of automated parameters/plug-ins" and v7.67 "CLAP: optimize memory use for plug-ins with many parameters" ([REAPER whatsnew.txt](https://www.reaper.fm/whatsnew.txt)).
- Cubase 13/14: No primary source found.
- Studio One 6: No primary source found.
- Logic Pro (AU): no hard limit is documented, but a 3,000-parameter plugin made Logic X re-read every parameter on each meta-parameter change, taking several seconds ([JUCE forum, "Meta parameters and Logic X", post 1](https://forum.juce.com/t/meta-parameters-and-logic-x/19898)).
- Logic Pro (AU): a 72,000-parameter plugin reported AU-hosting overhead starting at as few as 1,000 parameters ([JUCE forum, sendAllParametersChangedEvents, posts 1 and 5](https://forum.juce.com/t/au-plugin-hosting-and-sendallparameterschangedevents/22041)).

## 2. Automation UX past a few hundred parameters

- Ableton Live: parameters past the auto-populate threshold appear only after being clicked in Configure Mode, or as temporary automation-chooser entries after being touched in the plug-in window ([Live 12 manual, Using Plug-ins](https://www.ableton.com/en/live-manual/12/using-plug-ins/)).
- Ableton Live: the auto-populate threshold is the `-_PluginAutoPopulateThreshold` Options.txt entry, default 32 ([JUCE forum, "Ableton plugin parameters with config", post 6](https://forum.juce.com/t/ableton-plugin-parameters-with-config/39212)).
- Bitwig Studio: every parameter appears in one long scrollable list with a search field and a "joker" knob following the last-touched parameter ([Bitwig user guide, Plug-ins](https://bitwig.com/userguide/latest/vst_plug-ins)).
- FL Studio: "Browse parameters" lists every automatable parameter in the Browser as one flat list ([FL Studio manual, Plugin Wrapper](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/plugins/wrapper.htm)).
- Reaper: the FX envelope dialog and parameter dropdown skip non-automatable and plugin-internal VST3 parameters since v5.211 ([REAPER whatsnew.txt](https://www.reaper.fm/whatsnew.txt)).
- Reaper: VST3 units and CLAP modules are exposed as parameter sections since v7.67 ([REAPER whatsnew.txt](https://www.reaper.fm/whatsnew.txt)).
- Cubase: the automation-lane "More..." entry opens the Add Parameter dialog listing all automatable parameters ([Nuendo 11 help, Assigning a Parameter to an Automation Track](https://archive.steinberg.help/nuendo/v11/en/cubase_nuendo/topics/automation/automation_assigning_a_parameter_to_an_automation_track_t.html)).
- Studio One 6: No primary source found.
- Logic Pro: the automation menu sorts alphabetically and had a display bug for 29-46 parameters in 10.4.1 ([JUCE forum, Logic automation display limit, posts 2 and 5](https://forum.juce.com/t/logic-parameter-automation-display-limit-for-juce-plugins/29113)).
- The VST3 validator recommends `IUnitInfo` units for sorting once a plugin exports more than 20 parameters (`VST_SDK/vst3sdk/public.sdk/source/vst/testsuite/general/scanparameters.cpp:62-67`).
- JUCE turns each `AudioProcessorParameterGroup` into a VST3 unit, so the group tree becomes the folder tree in unit-aware hosts (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp:418-450`, `:1745-1750`).

## 3. Performance

- Host scan: with JUCE's default `VST3_AUTO_MANIFEST`, a `moduleinfo.json` lets compatible hosts scan without loading the plugin ([`lib/JUCE/docs/CMake API.md:697-707`](https://github.com/juce-framework/JUCE/blob/master/docs/CMake%20API.md)).
- Instantiation: JUCE allocates one `Vst::Parameter` object per parameter on the heap (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp:1747-1750`) and one more per MIDI-CC slot (`:1787-1789`).
- Instantiation: duplicate-ID checks use a set insert per parameter, so registration is no longer the linear scan reported in older JUCE (`lib/JUCE/modules/juce_audio_processors/processors/juce_AudioProcessor.cpp:487-492`; [JUCE forum, "Number of plugin parameters", posts 3 and 5](https://forum.juce.com/t/number-of-plugin-parameters-any-limit/26204)).
- ID lookup: the wrapper maps VST3 ID to parameter through a `std::map`, i.e. O(log n) per lookup (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp:533-537`, `:765`).
- ID lookup: the SDK's `ParameterContainer` also resolves IDs through a `std::map` (`VST_SDK/vst3sdk/public.sdk/source/vst/vstparameters.h:216-218`; `VST_SDK/vst3sdk/public.sdk/source/vst/vstparameters.cpp:389-398`).
- Audio thread, inbound: `processParameterChanges` loops only over the queues the host sent, applies only the last point of each, and does one map lookup per queue (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp:3615-3661`).
- Audio thread, outbound: every `process()` scans a 1-bit-per-parameter atomic flag array to report plugin-side changes, so 1,840 parameters cost 58 word exchanges per block (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp:3735-3746`; `lib/JUCE/modules/juce_audio_processors/utilities/juce_FlagCache.h:65-79`).
- Linear scan: `findCacheIndexForParamID` is an `Array::indexOf`, but it runs only at setup and on program change (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp:571`, `:1731`, `:1760`, `:1532`).
- Linear scan: every `updateHostDisplay()` with default flags re-reads name, short name, label, step count and default for every parameter (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp:1505-1515`, `:929-965`; `lib/JUCE/modules/juce_audio_processors/processors/juce_AudioProcessorListener.h:127-132`).
- Linear scan: `setComponentState` pushes every parameter value to the controller and then sends `kParamValuesChanged`, which makes the host re-read every value (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp:1194-1227`; `VST_SDK/vst3sdk/pluginterfaces/vst/ivsteditcontroller.h:130-134`).
- Preset load: per-parameter `setValueNotifyingHost` calls blocked Live's message thread for seconds on a VST3 with many parameters ([JUCE forum, "Ableton Live VST3 parameter changes slow", posts 1, 2, 11](https://forum.juce.com/t/ableton-live-vst3-parameter-changes-slow/50014)).
- Preset load: Reason and Live create an automation lane for every parameter notified with `performEdit` while recording ([JUCE forum, "VST3 parameter updates", posts 1, 3, 5](https://forum.juce.com/t/vst3-parameter-updates-automation-vs-host-refresh/67373)).
- State size: APVTS writes one `PARAM` element with `id` and `value` per parameter, serialised as single-line XML text (`lib/JUCE/modules/juce_audio_processors/utilities/juce_AudioProcessorValueTreeState.cpp:427-435`, `juce_AudioProcessorValueTreeState.h:655`; `lib/JUCE/modules/juce_audio_processors/processors/juce_AudioProcessor.cpp:938-951`).
- APVTS timer: the message-thread timer runs one atomic compare-exchange per parameter every 20-500 ms (`lib/JUCE/modules/juce_audio_processors/utilities/juce_AudioProcessorValueTreeState.cpp:120-125`, `:460-478`).
- Rule of thumb from a JUCE forum developer: hundreds are fine, thousands questionable, tens of thousands noticeable ([JUCE forum, "Number of plugin parameters", post 2](https://forum.juce.com/t/number-of-plugin-parameters-any-limit/26204)).
- Pro Tools took about a minute per instance for a 10,000-parameter plugin ([JUCE forum, sendAllParametersChangedEvents, post 4](https://forum.juce.com/t/au-plugin-hosting-and-sendallparameterschangedevents/22041)).
- A VST3 developer reports that 2,000+ MIDI-CC emulation parameters slow down both hosts and plugins ([Steinberg forum, "VST3 and MIDI CC pitfall", post 2](https://forums.steinberg.net/t/vst3-and-midi-cc-pitfall/201879/2)).

## 4. CLAP

- CLAP gives each parameter a plugin-chosen `cookie` the host hands back with every event, which removes the per-event ID lookup ([clap params.h:215-242](https://github.com/free-audio/clap/blob/be59f8417bc0415a129cbaa85af1cd0b20c91bd3/include/clap/ext/params.h#L215-L242)).
- CLAP separates automatable (`CLAP_PARAM_IS_AUTOMATABLE`) from host-modulatable parameters ([clap params.h:158-167](https://github.com/free-audio/clap/blob/be59f8417bc0415a129cbaa85af1cd0b20c91bd3/include/clap/ext/params.h#L158-L167)).
- CLAP parameters carry a `module` path the host shows as a tree, the CLAP equivalent of VST3 units ([clap params.h:249-251](https://github.com/free-audio/clap/blob/be59f8417bc0415a129cbaa85af1cd0b20c91bd3/include/clap/ext/params.h#L249-L251)).
- Adding or removing parameters still needs `CLAP_PARAM_RESCAN_ALL`, which is only allowed while the plugin is deactivated ([clap params.h:331-346](https://github.com/free-audio/clap/blob/be59f8417bc0415a129cbaa85af1cd0b20c91bd3/include/clap/ext/params.h#L331-L346)).
- The CLAP spec states no parameter count limit ([clap params.h](https://github.com/free-audio/clap/blob/be59f8417bc0415a129cbaa85af1cd0b20c91bd3/include/clap/ext/params.h)).
- The vendored JUCE 8.0.10 has no CLAP client; CLAP comes from `clap-juce-extensions`, which keys parameters in `std::unordered_map` and sets the cookie per parameter ([clap-juce-wrapper.cpp:1418, 2571-2573](https://github.com/free-audio/clap-juce-extensions/blob/7adee3a1bd4684d4caa5601100e364abccff4b4d/src/wrapper/clap-juce-wrapper.cpp#L1418)).
- CLAP does not add 2,080 MIDI-CC parameters, since CLAP carries MIDI as events (`clap-juce-wrapper.cpp` has no MIDI-CC parameter emulation; [source](https://github.com/free-audio/clap-juce-extensions/blob/7adee3a1bd4684d4caa5601100e364abccff4b4d/src/wrapper/clap-juce-wrapper.cpp)).

## 5. Hiding inactive parameters

- VST3 `kIsHidden` means "not displayed and cannot be changed from outside the plug-in", implying `kIsReadOnly` and no `kCanAutomate` (`VST_SDK/vst3sdk/pluginterfaces/vst/ivsteditcontroller.h:89-92`).
- A plugin may change flags at runtime and announce it with `restartComponent(kParamTitlesChanged)` (`VST_SDK/vst3sdk/pluginterfaces/vst/ivsteditcontroller.h:143-147`; [VST3 dev portal](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical+Documentation/Parameters+Automation/Index.html)).
- Steinberg's own HostChecker sample toggles `kIsHidden` at runtime exactly that way (`VST_SDK/vst3sdk/public.sdk/samples/vst/hostchecker/source/hostcheckercontroller.cpp:978-995`).
- The VST3 portal forbids reconfiguring a plugin into a different set of automatable parameters, so hiding must keep the parameter IDs registered ([VST3 dev portal](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical+Documentation/Parameters+Automation/Index.html)).
- Studio One 5 honours `kIsHidden` and Reaper did not as of August 2023, per Steinberg's Arne Scheffler ([Steinberg forum, "Hiding parameters", posts 2-3](https://forums.steinberg.net/t/hiding-parameters/864025)).
- Reaper clears all cached parameter info on `kParamTitlesChanged` since v6.57 ([REAPER whatsnew.txt](https://www.reaper.fm/whatsnew.txt)).
- Cubase, Live, Bitwig, FL Studio support for `kIsHidden`: No primary source found.
- Non-automatable parameters are hidden from automation lists by Cubase and Reaper but were shown by Bitwig 1.3 and Live ([JUCE forum, "Some DAWs ignoring isAutomatableParameter", posts 1, 2, 16](https://forum.juce.com/t/some-daws-ignoring-isautomatableparameter/31295)).
- JUCE's VST3 wrapper never sets `kIsHidden` (no occurrence in `lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp`).
- JUCE maps `isAutomatable()` to `kCanAutomate`, and a meter category to `kIsReadOnly`, only in the `Param` constructor (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp:916-924`).
- JUCE's `updateParameterInfo` refreshes title, short title, units, step count and default but not flags, so flipping `isAutomatable()` after construction never reaches a VST3 host (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp:929-965`).
- `isMetaParameter()` is ignored by the VST3 wrapper and maps only to `kAudioUnitParameterFlag_IsGlobalMeta` in AU (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_AU_1.mm:1075-1076`; `lib/JUCE/modules/juce_audio_processors/processors/juce_AudioProcessorParameter.h:225-235`).
- In AU, a non-automatable or empty-named parameter gets `kAudioUnitParameterFlag_NonRealTime` (`lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_AU_1.mm:1066-1068`).
- Logic hides parameters with empty names and Live shows them with default names ([JUCE forum, "Replicating Kontakt's parameter hiding behaviour", post 2](https://forum.juce.com/t/replicating-kontakts-parameter-hiding-behaviour/28759)).
- CLAP `CLAP_PARAM_IS_HIDDEN` marks a parameter "currently not used", and toggling it needs only `CLAP_PARAM_RESCAN_INFO`, which takes effect without deactivation ([clap params.h:141-143, 319-325](https://github.com/free-audio/clap/blob/be59f8417bc0415a129cbaa85af1cd0b20c91bd3/include/clap/ext/params.h#L141-L143)).
- Reaper hides non-automatable CLAP parameters from its automation interfaces since v7.80 ([REAPER whatsnew.txt](https://www.reaper.fm/whatsnew.txt)).
- Host support for `CLAP_PARAM_IS_HIDDEN` in Bitwig or Reaper: No primary source found.
- `clap-juce-extensions` never sets `CLAP_PARAM_IS_HIDDEN` and maps only `isAutomatable()` to `CLAP_PARAM_IS_AUTOMATABLE` ([clap-juce-wrapper.cpp:1424-1425](https://github.com/free-audio/clap-juce-extensions/blob/7adee3a1bd4684d4caa5601100e364abccff4b4d/src/wrapper/clap-juce-wrapper.cpp#L1424-L1425)).

## 6. Recommendation

- 1,840 parameters is safe to register: no host documents a lower limit, and JUCE's VST3 wrapper costs O(log n) per changed parameter on the audio thread, with the real costs being automation-list clutter, Live's Configure workflow, and preset-load notification bursts.
- If it must shrink, move the 976 cable gains off the host parameter list into non-host domain state, since neither JUCE wrapper can hide inactive parameters (no `kIsHidden`, no runtime flag updates, no `CLAP_PARAM_IS_HIDDEN`).
