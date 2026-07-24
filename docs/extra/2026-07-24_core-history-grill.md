# Core/ History & Evolution — Grill Transcript

_Live-streamed Q&A session, 2026-07-24. Chapter 2 of `docs/plans/2026-07-17_codebase-cleanup.md`
(`Document src/Core/`, step (b)). Follows the mechanical reconstruction (step (a), committed `0712779`)._

**Purpose.** Clear the Core/ reconstruction gap list — the *why* behind decisions that code + git +
the old repo record only as facts. This file is the raw record, written live as the session happens
(the lesson of the lost history-grill: capture live or lose it). It is an **input**; the distilled
reasoning lands in the `History & evolution` sections of the `docs/human documentation/src/Core/` docs
afterward, inlined so nothing depends on this file.

**Rule for this session:** nothing here is inferred. Every answer is the developer's own words or a
faithful paraphrase confirmed with him. Gaps he can't fill stay marked as gaps.

**⚠ Incoming source (developer, 2026-07-24):** the developer is exporting his **full ChatGPT web-UI
history from early development** — expected to contain the original chats that drove much of Core's
design (the modular engine architecture, CORDIC, prepareToPlay/param-caching reasoning). It should
land in `docs/extra/` in "a few days" (their own ETA — may slip). **So this grill proceeds now on what
he recalls; questions whose real answer lives in those chats get marked `[ENRICH FROM CHATGPT EXPORT]`
for a later pass rather than forced now.** The one already-recovered ChatGPT artifact
(`ChatGPT Summary on modular PluginProcessor design.md`, in the old-repo vault) is a taste of what's coming.

---

## Gap list driving this session (from the step-(a) reconstruction)

1. **The `Core/` grouping criterion** — is "Core" = non-Graphics/non-Generator/non-Effects infrastructure,
   or something sharper? Was the `FileHandling`/`Managers`/`Parameters`/`Serialization`/`Util` subfolder cut
   deliberate or incidental at the CMake migration?
2. **How much of the ChatGPT-consulted architecture became binding** vs. was adapted/rejected — which
   principles were actually adopted, which proved right/wrong. _(Likely partly `[ENRICH FROM CHATGPT EXPORT]`.)_
3. **`ScopedTimer`'s removal** at the CMake migration — done being measured, or wanted back?
4. **The singleton choice for Managers** — same posture as `ConfigFactory` (pattern-matched vs. weighed)?
   Why `GlobalScaleManager` singleton rather than `PluginEditor`-owned?
5. **`ParameterRegistry`'s two constructors** (with / without `UndoManager`) — when is the UndoManager path
   used; is "global undo spans domain state" driving it?
6. **`ColourManager`→`ColorManager`** — convention pass, or deliberate? (low value)
7. **The human-readable-preset question** — current read given cross-plugin-compatibility pressure.
8. **Constants/ParameterConfigs centralization criterion** — deferred to Chapter 4.

---

## Session checkpoints

- **Checkpoint 1 (after Q3):** Core's identity + the two Managers-branch reversals/decisions are covered — Q1
  (what Core is), Q2 (the split→consolidate reversal + its reopening condition), Q3 (singleton posture: root
  managers pattern-of-their-time + unrecalled; `GlobalScaleManager` an AI decision now doubted). Two recurring
  meta-patterns already re-confirmed from the Graphics grill: **AI-suggested-and-accepted-on-trust** decisions
  (GlobalScaleManager singleton) sit at different confidence than developer-reasoned ones, and the
  **go-&-fix-later / provisional-pending-demo** posture governs Core too (manager consolidation, the singletons).

---

## Q&A

### Q1 — What *is* `Core/`? The grouping criterion.

**Core = the plugin's *general/main systems* — the ones any plugin could use — that handle neither audio
generation nor interface.** The through-line the developer named: **most of Core handles "paths to the
outside" — how the plugin deals with files, input streams, and DAW interactions.** Named future Core
residents make this concrete: **MIDI handling** (taking input MIDI and routing it where it's needed, or
providing a place for other parts to interact with MIDI), **MIDI CC, MPE, keyboard-input handling**. "General
systems the plugin might use."

**Correction to my framing — reject "plumbing."** The developer explicitly pushed back on the word: plumbing
reads as *one connected thing* (a city's plumbing). Core is **not** that — it is **many separated small
systems**, each with **connections outward to the rest of `src/`** but **few interactions with each other**.
So the right mental model is a loose collection of low-inter-coupling boundary/service systems, not a single
integrated subsystem. _(Design implication worth carrying into the docs: intra-Core coupling is expected to be
low; a `Core/_module.md`, if written, should describe a *bag of independent systems*, not one architecture.)_

**The folder structure is needs-driven and demonstrably evolved — not designed up front.** "Based on what I
have needed so far, as the design progressed." He's certain "it did not start like this, and might not end
like this either." (Confirmed against git: `Core/Importers/` and `Core/Settings/` both existed and were later
dissolved; `Core/FileHandling/` was *added* at the 2026-07-12 manager merge — the structure visibly changed.)

**Why one `Core/` folder at all:** to **keep the number of top-level `src/` folders down** — these systems
are "key to the system but not big enough to get [their] own folder," and **"core" was chosen as the common
term** for exactly that kind of central-but-small main functionality.

_Status: Q1 answered — Core is a needs-driven, still-evolving bag of independent general/boundary systems
(files, input streams, DAW, future MIDI/MPE/keyboard), explicitly not audio or interface, low inter-coupling.
"Plumbing" rejected._

### Q2 — The manager split→consolidate reversal: why so fast, and is it settled?

**An almost-immediate recognition, not a slow change of mind — and it was driven by Core's own
segmented-systems philosophy (Q1), not by the resizes work.** The developer "pretty much immediately realized"
the Manager/Importer split would **grow to many many files per task**, and — the sharper point — that **it
would no longer be clear from the folder/file structure which parts interacted with which other part of the
Core codebase.** Given the segmented-systems model (independent small systems, low inter-coupling, connections
mostly *outward* to `src/`), the split actively **worked against** the very clarity Core is organized for. So
the deliberate trade was made: **allow a bit more complexity and responsibility per file** (each Manager owns
more, e.g. its own file I/O) **in exchange for fewer files and a structure that makes the systems legible.**
_(This corrects my recommended read: the trigger was the file-count/legibility problem seen right away against
the Core philosophy, not new information from the resizes pass.)_

**NOT settled — and there's already a concrete reopening path.** There are **already plans for systems to use
multiple "importers" for different file types**, which **might mean reintroducing the separated systems.** So
the consolidated single-file-manager shape is provisional: a future multi-file-type ingestion need is the
specific pressure that could bring Manager/Importer separation back. _(Consistent with the go-&-fix-later /
demo-is-the-checkpoint posture — record consolidation as current-rationale-with-a-named-reopening-condition,
not a locked end state.)_

### Q3 — The singleton posture, and `GlobalScaleManager` specifically.

**`ColorManager`/`FontManager` are the *root* singletons — the pattern everything else (incl. `ConfigFactory`)
was copied from.** Confirmed. **The developer does not remember *why* a singleton was chosen** for them
specifically — "I guess for the codebase of the time it worked." So the root justification is genuinely
unrecalled (an early-development decision — a candidate `[ENRICH FROM CHATGPT EXPORT]`, since it predates this
repo). Record it as pattern-of-its-time, reason-not-retained — do **not** back-fill a rationale.

**`GlobalScaleManager`'s singleton-ness was an AI decision in the resizes design stage.** The stated reason was
**structural consistency** — the assistant "mentioned wanting to keep the same structure" as the other
managers. Reflecting in-session, the developer now thinks **"it sounds like a bit much for 1 value"** (a
singleton holding a single `float` scale step) and is **openly unsure of the best approach** — "IDK what the
best approach is here." So this is an **AI-suggested-and-accepted-on-trust** decision (same category as the
bare-`Component` buttons in Graphics), now flagged by the developer himself as probably over-built and a live
open question. _(I proposed a "singleton purely for reach — every deep `BaseComponent` reads the step in
`paint()` without threading a reference down" rationale; the developer did **not** confirm that — the actual
stated reason is consistency, not reach — so it stays my unconfirmed inference, not recorded as his "why".)_

_Open forward-question this raises (not history): whether `GlobalScaleManager` should stay a singleton or become
`PluginEditor`-owned editor-lifetime state, and the latent two-instances-one-global-step hazard. Left as an
open design item for the developer, not resolved here._

### Q4 — `ParameterRegistry`'s unused `UndoManager` constructor.

**Deliberate groundwork for the planned undo system.** Confirmed directly: "yes, it is deliberate groundwork
for the undo system to work well." Code state that frames it (verified this session): `PluginProcessor`
constructs the registry with the **one-arg** ctor (`registry(*this)`, `nullptr` UndoManager); the two-arg
`ParameterRegistry(processor, UndoManager*)` — which just forwards the pointer into APVTS's native
UndoManager slot — is **never called**, and no `UndoManager` is instantiated anywhere in `src/`. So it's the
same "capability present, consumer absent" pattern as the `resizable` flag: the seam sits in `ParameterRegistry`
now so wiring undo later is "construct with an `UndoManager`," no signature change. Ties to plugin-vision's
"global undo spans domain state."

_Not answered (left open, not forced): whether APVTS's built-in per-parameter undo — which is all this seam
covers — is enough, or whether plugin-vision's domain-state undo (topology, mode switches, non-APVTS state)
means this covers only part of what undo will eventually need. Flagged as a forward design consideration._

### Q5 — Preset serialization: current read on the human-readable question.

**"The demo decides indeed, but I'm leaning to not having it and sticking with the current system."** So:
demo remains the decider (go-&-fix-later posture intact), **but there is now a stated lean toward *keeping*
the normalized-APVTS dump and *dropping* the 2025 human-readable-domain-values idea.** This is an **update to
the plugin-vision §8 / Q7 capture**, which recorded the human-readable question as neutrally "pending demo-time
re-evaluation" — it now carries a directional lean (toward not reverting). Cross-plugin-preset compatibility
(the live pressure that keeps it open) is evidently not, in his current view, forcing a return to
human-readable. _(Graduation note for the write step: soften plugin-vision §8's "open" wording to "open, lean
toward keeping normalized-APVTS" — don't hard-close it, since the demo still decides.)_

_Two-flavor sub-question (packed-binary + plain-text-XML) left unanswered by the developer; git evidence stands
on its own: `b547ea6` added both together and the header documents the plain-text flavor as "test fixtures
only," so it reads as testing-driven — recorded as evidence, the "always intended two regardless of testing?"
intent marked unconfirmed._

### Q6 — `ScopedTimer`'s removal.

**Gone for good.** "It was an old debugging tool used to calculate how long a buffer block took to generate."
Its purpose (measuring the recurrence-oscillator generation cost during the old-repo era) was served, and it
was deliberately not carried into this repo at the CMake migration. Not framed as "will come back" — a retired
debugging aid, not a removed feature. _(If profiling instrumentation is wanted again for the oversampling/
CPU-budget work, that would be a fresh tool, not a `ScopedTimer` revival — noted as my read, not his claim.)_

---

## Checkpoint 2 — memory-answerable Core gaps CLEARED (after Q6)

The gaps the developer can answer from memory are now covered: Q1 (Core's identity), Q2 (manager split→consolidate
reversal + reopening condition), Q3 (singleton posture; `GlobalScaleManager` AI-decision-now-doubted), Q4
(`UndoManager` groundwork), Q5 (preset direction — lean toward keeping normalized-APVTS), Q6 (`ScopedTimer`
retired). **Remaining gaps are deliberately parked, not forced:**

- `[ENRICH FROM CHATGPT EXPORT]` **Root singleton "why"** for `ColorManager`/`FontManager` — reason not retained;
  early-dev decision likely in the incoming chats.
- `[ENRICH FROM CHATGPT EXPORT]` **How much of the modular-engine ChatGPT architecture became binding** vs.
  adapted/rejected — the recovered vault summary is primary evidence the modular structure (PluginProcessor-as-
  conductor, Editor→APVTS-only, per-block param caching, isolate-CORDIC) was *consulted*; which parts the
  developer held to, and which proved right/wrong, is best answered by the fuller export (and overlaps the later
  `Generators/OvertoneGenerator` pass).
- **`ColourManager`→`ColorManager` rename** — resolvable from git without grilling: `cb3710c` "Standardise code
  conventions and file structure across all source files" — the rename is part of that convention-standardization
  pass (American spelling adopted as the convention). Recorded as fact; no developer input needed.
- **Constants/ParameterConfigs centralization criterion** — belongs to **Chapter 4**, not this pass.

_This is a natural wrap of the memory-sourced grill; the parked items await the ChatGPT export (developer's ETA:
"a few days," may slip). Enough is captured to write the Core History sections, marking the ENRICH items as
open._
