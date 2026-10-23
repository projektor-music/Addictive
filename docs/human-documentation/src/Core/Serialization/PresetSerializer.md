# PresetSerializer

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The state it serializes: [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md).
- The other half of the state it serializes since 2026-08-26: [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §11 "Preset System" and §12 "Serialization" — the design this file currently diverges from.
- Contrast with user-scoped state: [`docs/human-documentation/src/Core/Managers/UserSettingsManager.md`](docs/human-documentation/src/Core/Managers/UserSettingsManager.md).
- [`docs/glossary.md`](docs/glossary.md) — **preset version-gating**, **section-partitioned serialization**.

## Role
Converts a plugin state tree to and from two container formats that share one underlying ValueTree/XML representation: packed binary for real persistence, plain-text XML for test fixtures.

## Design reasoning

**Two flavours, one representation — and the split is by *consumer*, not by content.** Both paths serialize the identical `apvts.copyState()` tree. What differs is the container:

- **Packed binary XML** (`savePacked`/`loadPacked`) is the real, user-facing path — what `PluginProcessor::getStateInformation`/`setStateInformation` hand the host for session save and reload, and what presets use. It goes through JUCE's own `copyXmlToBinary`/`getXmlFromBinary`, so it is compact and opaque.
- **Plain-text XML** (`saveXmlFile`/`loadXmlFile`) exists **only for test fixtures**. It is readable and git-diffable, so a fixture can be hand-authored, reviewed in a pull request, and meaningfully diffed when a test breaks.

Keeping one representation under two containers is what makes the fixtures trustworthy: a test fixture exercises the same tree shape the host will actually load, so the readable format cannot silently drift from the real one.

**Every function is static and the class holds no state.** Serialization here is a pure transformation of a *tree* that someone else owns; there is nothing to configure and nothing to remember between calls.

**It transforms a tree rather than an APVTS as of 2026-08-26, and that widening was forced.** The saved state stopped being exactly one APVTS's when the domain-state layer began attaching its own child node before packing, so something had to serialize a tree that no single object owns. Each flavour now comes in two forms: the `ValueTree`-taking ones are the primitives, and the APVTS-taking ones are conveniences reimplemented over them for the common case. The four original signatures are untouched and behave identically, which the existing round-trip tests were run to prove before anything else in that change was written.

**The parse/load split exists because the tree-taking form has a caller who needs to know.** `parsePacked()` and `parseXmlFile()` return an invalid tree on failure; `loadPacked()` and `loadXmlFile()` swallow that and leave the state untouched. The processor uses the parse form precisely so it can abandon a corrupt load before touching either registry, rather than half-applying one.

**A binary property survives both paths with no encoder here**, which is what makes the domain-state blob affordable. JUCE writes a binary `var` as a `base64:`-prefixed XML attribute and decodes it back to binary on the way in, so a packed array is base64 text in a readable fixture and binary everywhere else. Verified by a round trip through the real packed container rather than assumed.

**Loading is failure-tolerant.** `loadPacked` and `loadXmlFile` both no-op when the input does not parse — the state simply stays as it was, with no error signalling of any kind. The parse functions are the form that can tell a caller.

**A JUCE constraint shows in the signature:** `copyState()` is non-`const`, so `savePacked`/`saveXmlFile` take a **non-`const` `apvts&`** despite conceptually being read-only operations. Worth knowing before anyone tries to tighten it.

## History & evolution

**New to this repository** (`b547ea6`, 2026-07-05). It closed the previously-empty `getStateInformation`/`setStateInformation` stubs — before this, the plugin genuinely did not persist state at all.

**Its shape was driven by the testing system.** The plain-text flavour is not a convenience feature added alongside; the null-testing work needed fixtures that a human could author and review, and that requirement is what produced the two-flavour design rather than a single binary path.

**Widened from an APVTS to a tree, 2026-08-26**, when the domain-state layer needed its node packed alongside the parameters. Nothing about the representation, the packed/plain-text split, or any existing fixture changed — only what the functions accept. The original four signatures were kept as conveniences rather than migrated away from, because every existing caller and test is correct as written, and rewriting them would have put behaviour-preserving churn in the same change as new behaviour.

An earlier version of that plan claimed this file needed no change at all. That was wrong for a reason worth keeping: `getStateInformation` can be called from a thread that is neither the audio nor the message thread, which is precisely why `copyState()` exists — so attaching the domain-state node by mutating `apvts.state` in place would have been a data race. The tree has to be copied first and augmented second, and only a tree-taking serializer can then pack the result.

### The deliberate divergence from the 2025 value-domain contract

This is the most important thing to know about this file, and it is a **decision, not an oversight**.

The old repository's `Harmonic slider scaling issue.md` (2025) worked out a four-layer contract for which representation each part of the plugin uses. Its preset layer was explicit: **presets store human-readable domain values**, for two stated reasons — scripting presets is more intuitive, and *a later range change does not break existing presets*. Storing more than a bare number was accepted because the extra information is useful.

Today's implementation does the opposite: it saves the **raw normalized APVTS ValueTree**. The "readable" flavour is git-diffable *test fixtures*, not human-readable domain values — the two senses of "readable" are easy to conflate and are not the same thing.

**Why the change:** it was a deliberate pragmatic simplification made during the null-testing work, to use the standard JUCE import path "to make everything easier."

**What it costs:** exactly the failure the 2025 reasoning existed to prevent — **presets today would break on a parameter range change.**

**Settled 2026-08-19: this is an accepted trade-off, not an open question and not a defect.** The 2026-07-24 lean — keep the normalized-APVTS system, drop the human-readable requirement — is now the decision. Presets may break across plugin builds, and that is acceptable while ranges are still moving; freezing them to protect presets nobody has authored yet would cost more than it saves. The record previously framed this as drift awaiting the demo's verdict, which read as a bug someone should eventually fix.

**The recorded future direction is a version stamp, not a return to domain values.** A **version number / version tracker in the preset format** would let a range change be rectified retroactively — read an old preset, know which ranges it was written against, migrate it. That is a *different* mechanism from the version-gating in [`docs/plugin-vision.md`](docs/plugin-vision.md) §11/§12, which **blocks** a newer-than-current preset rather than **repairing** an older one. Neither is built or scheduled. The remaining live pressure is unchanged: **cross-plugin preset compatibility** between the separable plugins (§17) may still push toward a more portable representation — but that is a question about portability, no longer about whether this file's current design was a mistake. See `docs/conventions.md` → "Preset storage today".

## Open questions / friction with Plugin-vision

- **No whole-preset version stamp.** [`docs/plugin-vision.md`](docs/plugin-vision.md) §11/§12 require presets to carry a version and for the plugin to **refuse newer-version presets** (presets are explicitly *not* retroactively version-compatible). Nothing here writes or checks one, so a preset from any build loads into any other build and silently mismatches if the parameter layout changed. Half-closed since 2026-08-26: the domain-state node stamps its own layout version, but stamping one node while the parameter tree carries none would leave a preset half-checked if anything acted on it, which is why nothing does yet.
- **No section partitioning.** §17 (SEP5) specifies section-partitioned, "ingest-what-you-understand" serialization, so a derived plugin's global preset equals the main plugin's section preset. This class serializes one flat tree with no section concept at all.
- **No preset hierarchy.** §11's three-tier model (component ⊂ section ⊂ global) has no representation here; there is one whole-APVTS blob.
- **Silent load failures.** Both load paths no-op on unparseable input with no logging and no return value, so a corrupt preset is indistinguishable from a preset that loaded correctly. That is a weaker contract than the Managers', which at least log — see [`docs/human-documentation/src/Core/Managers/_module.md`](docs/human-documentation/src/Core/Managers/_module.md).
- ~~**The human-readable question is open by decision**, not by neglect.~~ **Closed 2026-08-19** — the normalized-APVTS design is the accepted answer, with presets breaking across builds as its accepted cost. See History above.

## Reference

All eight members are `static`; the class is never instantiated and holds no state. The four tree-taking forms are the primitives; the four APVTS-taking forms are implemented over them.

**Packed binary — the real persistence path:**
- `static juce::MemoryBlock savePacked(const juce::ValueTree&)` — `createXml()`, then `juce::AudioProcessor::copyXmlToBinary` into the returned block. An invalid tree yields an empty block.
- `static juce::MemoryBlock savePacked(juce::AudioProcessorValueTreeState&)` — `savePacked(apvts.copyState())`. Non-`const` reference because `copyState()` is non-`const`.
- `static juce::ValueTree parsePacked(const void* data, int sizeInBytes)` — `getXmlFromBinary`, then `ValueTree::fromXml`; an invalid tree if the data does not yield XML. The only failure channel in the class.
- `static void loadPacked(juce::AudioProcessorValueTreeState&, const void* data, int sizeInBytes)` — `parsePacked`, then `replaceState` if the result is valid; no-ops otherwise.

**Plain-text XML — test fixtures only:**
- `static void saveXmlFile(const juce::ValueTree&, const juce::File&)` — the same tree written as readable XML.
- `static void saveXmlFile(juce::AudioProcessorValueTreeState&, const juce::File&)` — `saveXmlFile(apvts.copyState(), file)`.
- `static juce::ValueTree parseXmlFile(const juce::File&)` — `XmlDocument::parse`, then `ValueTree::fromXml`; an invalid tree on a parse failure.
- `static void loadXmlFile(juce::AudioProcessorValueTreeState&, const juce::File&)` — `parseXmlFile`, then `replaceState` if valid.

## Source files

**Documents this file:**
- [`src/Core/Serialization/PresetSerializer.h`](src/Core/Serialization/PresetSerializer.h)
- [`src/Core/Serialization/PresetSerializer.cpp`](src/Core/Serialization/PresetSerializer.cpp)

- 2026-10-23: the processor now stamps the root with `PresetFormat` before packing, so this class stays version-agnostic.
