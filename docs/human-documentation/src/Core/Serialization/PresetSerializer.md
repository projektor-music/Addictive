# PresetSerializer

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The state it serializes: [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §11 "Preset System" and §12 "Serialization" — the design this file currently diverges from.
- Contrast with user-scoped state: [`docs/human-documentation/src/Core/Managers/UserSettingsManager.md`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md).
- [`docs/glossary.md`](docs/glossary.md) — **preset version-gating**, **section-partitioned serialization**.

## Role
Converts an `AudioProcessorValueTreeState`'s state to and from two container formats that share one underlying ValueTree/XML representation: packed binary for real persistence, plain-text XML for test fixtures.

## Design reasoning

**Two flavours, one representation — and the split is by *consumer*, not by content.** Both paths serialize the identical `apvts.copyState()` tree. What differs is the container:

- **Packed binary XML** (`savePacked`/`loadPacked`) is the real, user-facing path — what `PluginProcessor::getStateInformation`/`setStateInformation` hand the host for session save and reload, and what presets use. It goes through JUCE's own `copyXmlToBinary`/`getXmlFromBinary`, so it is compact and opaque.
- **Plain-text XML** (`saveXmlFile`/`loadXmlFile`) exists **only for test fixtures**. It is readable and git-diffable, so a fixture can be hand-authored, reviewed in a pull request, and meaningfully diffed when a test breaks.

Keeping one representation under two containers is what makes the fixtures trustworthy: a test fixture exercises the same tree shape the host will actually load, so the readable format cannot silently drift from the real one.

**All four functions are static and the class holds no state.** Serialization here is a pure transformation of an APVTS that someone else owns; there is nothing to configure and nothing to remember between calls.

**Loading is failure-tolerant and silent.** `loadPacked` and `loadXmlFile` both no-op when the input does not parse — the state simply stays as it was. There is no error signalling of any kind.

**A JUCE constraint shows in the signature:** `copyState()` is non-`const`, so `savePacked`/`saveXmlFile` take a **non-`const` `apvts&`** despite conceptually being read-only operations. Worth knowing before anyone tries to tighten it.

## History & evolution

**New to this repository** (`b547ea6`, 2026-07-05). It closed the previously-empty `getStateInformation`/`setStateInformation` stubs — before this, the plugin genuinely did not persist state at all.

**Its shape was driven by the testing system.** The plain-text flavour is not a convenience feature added alongside; the null-testing work needed fixtures that a human could author and review, and that requirement is what produced the two-flavour design rather than a single binary path.

### The deliberate divergence from the 2025 value-domain contract

This is the most important thing to know about this file, and it is a **decision, not an oversight**.

The old repository's `Harmonic slider scaling issue.md` (2025) worked out a four-layer contract for which representation each part of the plugin uses. Its preset layer was explicit: **presets store human-readable domain values**, for two stated reasons — scripting presets is more intuitive, and *a later range change does not break existing presets*. Storing more than a bare number was accepted because the extra information is useful.

Today's implementation does the opposite: it saves the **raw normalized APVTS ValueTree**. The "readable" flavour is git-diffable *test fixtures*, not human-readable domain values — the two senses of "readable" are easy to conflate and are not the same thing.

**Why the change:** it was a deliberate pragmatic simplification made during the null-testing work, to use the standard JUCE import path "to make everything easier."

**What it costs:** exactly the failure the 2025 reasoning existed to prevent — **presets today would break on a parameter range change.**

**Settled 2026-08-19: this is an accepted trade-off, not an open question and not a defect.** The 2026-07-24 lean — keep the normalized-APVTS system, drop the human-readable requirement — is now the decision. Presets may break across plugin builds, and that is acceptable while ranges are still moving; freezing them to protect presets nobody has authored yet would cost more than it saves. The record previously framed this as drift awaiting the demo's verdict, which read as a bug someone should eventually fix.

**The recorded future direction is a version stamp, not a return to domain values.** A **version number / version tracker in the preset format** would let a range change be rectified retroactively — read an old preset, know which ranges it was written against, migrate it. That is a *different* mechanism from the version-gating in [`docs/plugin-vision.md`](docs/plugin-vision.md) §11/§12, which **blocks** a newer-than-current preset rather than **repairing** an older one. Neither is built or scheduled. The remaining live pressure is unchanged: **cross-plugin preset compatibility** between the separable plugins (§17) may still push toward a more portable representation — but that is a question about portability, no longer about whether this file's current design was a mistake. See `docs/conventions.md` → "Preset storage today".

## Open questions / friction with Plugin-vision

- **No version stamp.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §11/§12 require presets to carry a version and for the plugin to **refuse newer-version presets** (presets are explicitly *not* retroactively version-compatible). Nothing here writes or checks a version, so a preset from any build loads into any other build and silently mismatches if the parameter layout changed.
- **No section partitioning.** §17 (SEP5) specifies section-partitioned, "ingest-what-you-understand" serialization, so a derived plugin's global preset equals the main plugin's section preset. This class serializes one flat tree with no section concept at all.
- **No preset hierarchy.** §11's three-tier model (component ⊂ section ⊂ global) has no representation here; there is one whole-APVTS blob.
- **Silent load failures.** Both load paths no-op on unparseable input with no logging and no return value, so a corrupt preset is indistinguishable from a preset that loaded correctly. That is a weaker contract than the Managers', which at least log — see [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md).
- ~~**The human-readable question is open by decision**, not by neglect.~~ **Closed 2026-08-19** — the normalized-APVTS design is the accepted answer, with presets breaking across builds as its accepted cost. See History above.

## Reference

All four members are `static`; the class is never instantiated and holds no state.

- `static juce::MemoryBlock savePacked(juce::AudioProcessorValueTreeState&)` — `copyState().createXml()`, then `juce::AudioProcessor::copyXmlToBinary` into the returned block. Non-`const` reference because `copyState()` is non-`const`.
- `static void loadPacked(juce::AudioProcessorValueTreeState&, const void* data, int sizeInBytes)` — `getXmlFromBinary`, then `replaceState(ValueTree::fromXml(...))`; no-ops if the data does not yield XML.
- `static void saveXmlFile(juce::AudioProcessorValueTreeState&, const juce::File&)` — same tree written as plain-text XML. **Test fixtures only.**
- `static void loadXmlFile(juce::AudioProcessorValueTreeState&, const juce::File&)` — `XmlDocument::parse`, then `replaceState`; no-ops on a parse failure. **Test fixtures only.**

## Source files

**Documents this file:**
- [`src/Core/Serialization/PresetSerializer.h`](src/Core/Serialization/PresetSerializer.h)
- [`src/Core/Serialization/PresetSerializer.cpp`](src/Core/Serialization/PresetSerializer.cpp)
