# ParameterFormats

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The one place that attaches what this vends: [`docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`](docs/human-documentation/src/Core/Parameters/ParameterRegistry.md).
- Where the steps that decide the printed decimals are authored: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- The tempo a note value resolves against: [`docs/human-documentation/src/Core/Timing/TempoSource.md`](docs/human-documentation/src/Core/Timing/TempoSource.md).
- The first UI consumer of the result: [`docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md).
- [`docs/conventions.md`](docs/conventions.md) → "A parameter owns its own presentation" — the settled rule this file implements, with the rejected alternatives.
- [`docs/lessons.md`](docs/lessons.md) — the `valueFromString`-has-no-failure-channel finding recorded 2026-08-24.

## Role
Decides how a parameter turns into text and how text turns back into a parameter, grouped by the kind of quantity being measured.

## Design reasoning

**The parameter owns its presentation, and that was the whole point of building this.** Before it, the plugin could not answer two questions about any parameter: what it is called, and what unit it is in. So the host's automation list read `harmonic_7_volume`, and the envelope card printed `-12.0` where it meant decibels. One source of truth is what stops the typed-entry popup, the draggable label, the host's parameter list and the automation lane printing the same value four different ways. Two alternatives were considered and lost, both recorded in [`docs/conventions.md`](docs/conventions.md): **the config** — a unit field on `TextLabelDraggableConfig` — widens a shared config and every widget using it, and is UI-side only, so the host keeps showing raw numbers; **the widget** gives no shared truth at all.

**Grouped by kind of quantity, not per parameter.** `Unit` has seven values, and a registration reads as *"this parameter is a time"*. Four times in milliseconds then cannot drift apart from one another, because there is nothing per-parameter to drift. **Rejected: one universal parser branching on `getLabel()`** — it puts everything in one place, but it makes the unit string load-bearing *logic* rather than display text, so renaming a label would silently change how the parameter parses. **Also rejected: hand-written lambdas at each registration site** — the note-value grammar would be written four times for four envelope times, inside a function that is already long.

**`SelfRef` exists because JUCE gives the parser no way to fail.** `valueFromString` is a `std::function<float(const juce::String&)>`: it must return a number for any input, garbage included. The plugin's own popup validates through `parse()` and simply refuses to close on bad text, so it never needs a failure value — but the **host's** typed-entry box calls `getValueForText()` directly, and whatever comes back is what the parameter becomes. The settled behaviour is that unparseable text leaves the value where it is, which needs the parameter's *current* value. The parameter does not exist when its own attributes are being built, and JUCE's attributes are constructor-only so it cannot be assigned in afterwards. `SelfRef` — a `shared_ptr` to an atomic pointer — is the one word of indirection that breaks the cycle: the factory captures the cell, and the registry fills it the instant the parameter is constructed.

**Two rejected answers to a typo, both defensible, both worse.** Snapping to the parameter's **default** is predictable, but a typo then silently discards the value that was being edited. Snapping to the range **minimum** answers a typo on sustain with -60 dB, which is silence.

**The number grammar is tolerant in exactly three ways and strict everywhere else.** Whitespace is trimmed; a trailing run of letters is dropped; out-of-range values are clamped by the caller. Dropping the unit rather than checking it matters because the fields now *print* their unit, so retyping what you just read has to work — and `500 dB` typed into a time field is a slip of attention, not a request for decibels. Beyond that, anything that is not a plain number is a **refusal, not a zero**. That is stricter than the original ruling ("text containing no digit at all is a refusal"), and deliberately so: `juce::String::getDoubleValue()` answers 0 for anything it cannot read, so `12ab34` and `ms500` would otherwise both come back as a number nobody typed. A silent wrong value is worse than a refusal the caller can show.

**Any fraction is a note value, not a table of standard divisions.** `3/16` — a dotted-eighth feel — works without anybody maintaining a list, and there is no table to keep in step with anything. A whole note is four beats and **no time signature is involved**, because note values are absolute durations rather than bar-relative ones.

**Every slash routes to the note-value parser, not only well-formed ones.** This is what stops `1/8` quietly becoming 1 on a decibel field and `5/` quietly becoming 5 on a time one: a slash means a fraction was intended, and a fraction only means something as a duration, so on any unit but milliseconds it is refused outright.

**The attribute lambdas return the parsed value unclamped.** JUCE puts it straight through `juce::RangedAudioParameter::convertTo0to1()`, which snaps to the range's interval *and* clamps to its ends — verified in the pinned submodule, not assumed. Clamping again in the lambda would only hide where that happens. A caller that does **not** go through a parameter — the typed-entry popup — still has to clamp for itself, which is why `parse()` documents that it does not.

**`format()` takes a `Unit` and, since 2026-08-27, one unit actually uses it.** The argument was pure future-proofing for three days: every unit rendered identically, and it existed only because the three functions are meant to be dispatched on one thing. The decibel silence case is the first thing to land in that home, which is the argument working rather than a new branch appearing at some call site.

**A decibel value at or below −60 prints `-inf`, not `-60.00`.** This is a display decision with an audio fact behind it: `juce::Decibels::decibelsToGain(db, -60.0f)` returns *exactly* 0 at −60, so a parameter floored there is genuinely silent — and `-60.00` reads as a quiet value, which is the opposite of what the bottom of that fader does. The difference between "very quiet" and "silent" is precisely what a user checks a fader's bottom for. It applies to the unit, so both dB parameters get it: `ampEnvSustain`, whose floor was already silent and had never said so, and `oscVolume`.

*Rejected:* **passing each parameter's own floor in**, so a dB parameter flooring somewhere other than −60 would declare its own silence point. More honest in principle, but it widens `format()`, `floatAttributes()` and every dB call site for a distinction nothing needs — no such parameter exists, and both that do floor at −60. *Also rejected:* **leaving it printing the number** and treating −∞ as cosmetic. The audio is identical either way; the readout is the only thing that tells a user the fader reaches silence at all.

**−60 is restated in `ParameterFormats.cpp` rather than read from `ParameterConfigs`, and a test holds the two together.** It is a fact about the decibel *scale* as this plugin presents it, not about any one parameter — reading it off `ampEnvSustainMinDb` would make the envelope's sustain parameter the definition of what silence means everywhere. The cost is a constant that could drift, and the answer to that is a `ParameterFormatsTests` case asserting that every dB parameter's declared floor is the value that prints as an infinity, and that `decibelsToGain` returns exactly 0 there. A new dB parameter with a different floor fails that test rather than quietly never showing silence.

**Input accepts more spellings than output produces.** The field prints only `-inf`, but `parse()` also takes `-infinity` and `-` followed by U+221E, in any case, with or without a `dB` suffix — the same retype-what-you-see tolerance every other decibel value gets. An *unsigned* `inf` is refused: on a level field it is as likely to mean the ceiling as the floor, and guessing would be worse than a refusal the caller can show. The check has to run **before** `parseNumber()`, which strips a trailing run of letters and would otherwise reduce `-inf` to a bare `-`.

**It also broke a screenshot baseline's premise, which is worth recording because nothing would have flagged it.** `Ahdsr_WidestValues` posed sustain at its floor, because `-60.00` is a character wider than `0.00`. Once the floor prints `-inf` — four characters — that pose silently turned the widest-value baseline into a narrow one, still passing and guarding nothing. It now poses one step above the floor. The general lesson: a widest-value entry's pose depends on how a value *renders*, so any change to rendering has to be checked against every entry that picked an extreme.

**The integer path prints through `juce::String(int)` rather than `format()`.** An integer has no decimals decision to share, so routing it through a double on its way to text buys nothing. What the two paths genuinely share is the parser and the label — which is where a disagreement would actually show.

## History & evolution

**Converted from a namespace to a class, 2026-09-05.** Part of the seven-scope normalization that opened the musical-scale work; see [`docs/conventions.md`](docs/conventions.md) -> "A scope holding shared functions or shared constants is a class with a deleted constructor". No call site, no behaviour and no rendered pixel changed -- `X::y` reads identically either way -- so the whole conversion touched only the declaring file. The point of the rule is that the deleted constructor states the intent a namespace leaves unsaid: this type is a named scope, never an object.

**Created 2026-08-24**, in two steps within the same day's work. `SelfRef` and `makeSelfRef()` landed first and alone, with `ParameterRegistry`'s every construction site routed through a `makeParameter()` helper so the publish step could not be forgotten. The cells were inert for exactly one commit. That split was deliberate: doing the mechanical "touch all fifteen construction sites" change separately kept the behavioural commit that followed readable, rather than burying it under a diff that renamed nothing and changed nothing.

**The grammar, the factories and the tests arrived next**, still 2026-08-24, and were attached to the parameters in the commit after that. Nothing about the file's shape changed between writing it and wiring it — the attribute factories were designed against the registry's needs before either existed.

**It has no predecessor.** Formatting lived nowhere before this: `TextLabelDraggableComponent::paint()` called `juce::String(value, config.getDecimalPlaces())` directly, and parsing did not exist at all because nothing could be typed into. The `decimalPlaces` field on [`TextLabelDraggableConfig`](docs/human-documentation/src/Graphics/Configs/Components/TextLabelDraggableConfig.md) is the closest thing to an ancestor, and it was deleted in the same day's work.

## Open questions / friction with Plugin-vision

- **A decimal comma is refused.** `12.5` parses and `12,5` does not. On a Dutch keyboard layout the numeric keypad's decimal key produces a comma, so this is a real papercut rather than a theoretical one. Left open on purpose: accepting a comma means first deciding whether `1,5` is one-and-a-half or a thousands separator, and whether the fields should also *print* a comma. Worth settling before the typed-entry popup ships.
- **One scale per quantity, in both directions.** A field printing `2000.00 ms` cannot be retyped as `2 s`, because `format()` renders one unit per quantity and `parse()` reads one. Fine while every time field is in milliseconds; the first field that prints seconds makes it a problem.
- **`Unit` is a flat closed enum, and the modulation systems in [`docs/plugin-vision.md`](docs/plugin-vision.md) will add quantities to it** — a ratio, a percentage, a frequency in a musical scale rather than in Hz. Nothing here resists that, but the enum is the thing every new quantity has to be threaded through.

## Reference

The public members below are `static` members of `class ParameterFormats`, whose constructor is deleted; `SelfRef` and `Unit` are member types, so a caller still spells them `ParameterFormats::Unit`. The `.cpp` already defined every function qualified, so it needed no change.

- `using SelfRef = std::shared_ptr<std::atomic<juce::RangedAudioParameter*>>` — a cell holding a parameter's own address, published after construction so its parser can read its current value.
- `[[nodiscard]] static SelfRef makeSelfRef()` — a fresh, empty cell. One per parameter.
- `enum class Unit { Milliseconds, Decibels, Semitones, Cents, Octaves, Hertz, Degrees, Percent, Normalised }` — the kinds of quantity a parameter can measure; what formatting and parsing dispatch on. `Degrees` and `Percent` joined on 2026-09-05 with the harmonic chain's locked slot.
- `[[nodiscard]] std::optional<double> parse(Unit unit, const juce::String& text, double bpm)` — the UI's validation entry point. Trims, drops a trailing unit, refuses anything that is not a plain number, and accepts note values only for `Milliseconds`. On `Decibels` only, also accepts `-inf` / `-infinity` / `-`U+221E as −60. Does **not** clamp. `bpm` is used only for note values.
- `[[nodiscard]] juce::String format(Unit unit, double value, int decimals)` — renders a denormalised value to `decimals` places, without the unit suffix. `decimals` of 0 means "as few as the value needs". On `Decibels`, −60 or below renders as `-inf` and `decimals` does not apply.
- `[[nodiscard]] juce::String label(Unit unit)` — the suffix: `"ms"`, `"dB"`, `"st"`, `"ct"`, `"oct"`, `"Hz"`, the degree sign, `"%"`, or empty for `Normalised`. The degree sign is built from its code point rather than typed into the source: every other suffix is ASCII, so it is the one string whose bytes would depend on the file's encoding, and a file that has to be saved as UTF-8 to render a label correctly fails as a mojibake suffix rather than as a build error.
- `juce::AudioParameterFloatAttributes milliseconds(const SelfRef&, const TempoSource&, int decimals)` — the only factory taking a tempo, captured **by reference**: the tempo source must outlive every parameter built from it, and only declaration order in `PluginProcessor` enforces that.
- `juce::AudioParameterFloatAttributes decibels(const SelfRef&, int decimals)` / `semitones(...)` / `degrees(...)` / `percent(...)` / `normalised(...)` — the unit-specific float factories; `normalised` carries an empty label. `percent` is distinct from `normalised` rather than a decoration of it: a percentage carries a suffix and a 0..100 scale, where a normalised value carries neither.
- `juce::AudioParameterIntAttributes integerUnit(const SelfRef&, Unit unit)` — takes no decimal count, because `juce::AudioParameterInt` builds its own range with an interval of 1 and there is no fractional part to print.

File-local helpers in the `.cpp`, all in an anonymous namespace:

- `constexpr double silenceFloorDb = -60.0` — the decibel value that means silence. Restated here rather than read from `ParameterConfigs`; a unit test holds it to every dB parameter's floor.
- `const juce::String silenceText = "-inf"` / `constexpr juce::juce_wchar infinitySign = 0x221e` — what silence prints as, and the sign accepted on input only.
- `bool isSilenceText(const juce::String&)` — whether text is one of the accepted spellings of negative infinity. Lowercases, removes spaces, drops a trailing `db`. Refuses anything unsigned.
- `bool isNumericText(const juce::String&)` — optional sign, digits, at most one decimal point, at least one digit.
- `std::optional<double> parseNumber(const juce::String&)` — drops a trailing run of letters, then validates through `isNumericText`.
- `std::optional<double> parseNoteValue(const juce::String&, double bpm)` — digits, slash, digits, optional case-insensitive `T` (× 2/3) or `D` (× 3/2). Refuses a zero denominator, a non-positive tempo, and any trailing junk.
- `float currentFloatValue(const SelfRef&)` / `int currentIntValue(const SelfRef&)` — the fallback readers; answer 0 for a cell that was never published, which can only happen if a parameter bypassed the registry's `makeParameter()`.
- `juce::AudioParameterFloatAttributes floatAttributes(const SelfRef&, Unit, int decimals, const TempoSource* tempo)` — the shared body of every float factory. Takes a raw pointer so one function serves both the tempo-needing and tempo-free cases; the public reference-taking factory is what states the lifetime requirement.

## Source files

**Documents this file:**
- [`src/Core/Parameters/ParameterFormats.h`](src/Core/Parameters/ParameterFormats.h)
- [`src/Core/Parameters/ParameterFormats.cpp`](src/Core/Parameters/ParameterFormats.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/ParameterRegistry.h`](src/Core/Parameters/ParameterRegistry.h)
- [`src/Core/Parameters/ParameterRegistry.cpp`](src/Core/Parameters/ParameterRegistry.cpp)
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
- [`src/Core/Timing/TempoSource.h`](src/Core/Timing/TempoSource.h)
- [`src/Core/Timing/TempoSource.cpp`](src/Core/Timing/TempoSource.cpp)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)
- [`src/Graphics/Configs/Components/TextLabelDraggableConfig.h`](src/Graphics/Configs/Components/TextLabelDraggableConfig.h)
- [`src/Tests/UnitTests/ParameterFormatsTests.cpp`](src/Tests/UnitTests/ParameterFormatsTests.cpp)
- [`src/Tests/UnitTests/ParameterRegistryTests.cpp`](src/Tests/UnitTests/ParameterRegistryTests.cpp)

## `adaptiveDecimals` (2026-10-04)

Passing `adaptiveDecimals` prints two places below 10, one below 100 and none from 100, judged on the rounded value, so a time field keeps three significant digits and stays short.
