# Design quality 3 — a reopened preset still knows it was modified

Third of six sequenced plans (dq-1 → dq-2 → dq-3 → dq-4 → dq-5 → dq-6); finished.

## Status

- **Last completed:** chapter 2; the plan is finished.
- **Next:** dq-4.
- **Drift:** `EffectPresetTarget` also implements `readDefaultValues()`, from the defaults its `apply()` falls back to.

## Settled decisions

- A browser shows "Init" without `*` only when its values equal their defaults, whatever happened in earlier sessions (developer).
- The clean snapshot every browser compares against is saved with the plugin state and restored with it.
- A state saved before this plan, which carries no snapshot, compares an Init entry against the defaults and treats a file-backed entry as modified.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Presets/PresetSession.h/.cpp` | snapshots written and read with the entries |
| `src/Core/Presets/PresetTarget.h` | `readDefaultValues()` |
| `src/Core/Presets/ScopePresetTarget.h/.cpp`, `GlobalPresetTarget.h/.cpp` | `readDefaultValues()` |
| `src/Core/Parameters/DomainStateRegistry.h/.cpp` | `appendDefaultValues()` |
| `src/Core/Presets/PresetController.cpp` | the missing-snapshot fallback |
| `src/Tests/UnitTests/InitPresetTests.cpp` | the reopen cases, written first |
| `docs/human-documentation/src/...` | mirrors of every touched file (write-only) |

---

## 1. The reopen cases, written first

Two cases that fail today pin the behaviour before any code changes.

- [x] `InitPresetTests.cpp`: add a file-local `StubTarget final : public PresetTarget` holding `std::vector<float> values` and `std::vector<float> defaults`, whose `readOwnedValues()` copies `values`, `readDefaultValues()` copies `defaults`, `resetToDefault()` copies `defaults` into `values`, and whose other overrides return empty results.
- [x] Case "a modified Init survives a reopen": controller on a fresh session, `isModified()` is false, change one value, `isModified()` is true, `session.writeInto(tree)`, a new `PresetSession` `readFrom(tree)`, a new controller on it reports `isModified()` true.
- [x] Case "a state without snapshots compares Init to the defaults": a session read from a tree whose ENTRY has no `snapshot` property, with the stub's values changed, reports modified; with the values equal to the defaults, reports clean.
- [x] Run `python scripts/run_unit_tests.py --filter InitPreset` and see both new cases fail.
- [x] Commit `test(presets): a reopened modified preset stays modified`.

## 2. Persisted snapshots and the default fallback

The snapshot travels with the plugin state, and a missing one falls back to the defaults.

- [x] `PresetTarget.h`, after `readOwnedValues()`:
  ```cpp
  /** Clears `out` and fills it with the default of every value readOwnedValues() reads, in the same order. */
  virtual void readDefaultValues(std::vector<float>& out) const = 0;
  ```
- [x] `InitPresetTests.cpp`: mark the stub's `readDefaultValues()` `override`.
- [x] `DomainStateRegistry.h`, beside `appendValues()`:
  ```cpp
  /** Appends `handle`'s default values and its default active count, in the order appendValues() uses. */
  void appendDefaultValues(Handle handle, std::vector<float>& out) const;
  ```
- [x] `DomainStateRegistry.cpp`: `appendDefaultValues()` pushes each of `entry->defaults` then `(float) entry->defaultActiveCount`.
- [x] `ScopePresetTarget` and `GlobalPresetTarget`: `readDefaultValues()` mirrors `readOwnedValues()` with `parameter->getDefaultValue()` and `appendDefaultValues()`.
- [x] `PresetSession.h`: add `static inline const juce::Identifier snapshotProperty { "snapshot" };`; update `writeInto()`'s contract to "one ENTRY child per key holding an entry or a snapshot" and `readFrom()`'s to "restores every entry and snapshot".
- [x] `PresetSession::writeInto()`: iterate the union of `entries` and `snapshots` keys; an ENTRY whose key has a snapshot gets `snapshotProperty` set to `juce::MemoryBlock(values.data(), values.size() * sizeof(float)).toBase64Encoding()`.
- [x] `PresetSession::readFrom()`: an ENTRY with `snapshotProperty` decodes it with `MemoryBlock::fromBase64Encoding()` into `snapshots[key]`; an ENTRY whose path and name are both empty restores only its snapshot.
- [x] `PresetController::isModified()`: when there is no snapshot, store `target.readDefaultValues(scratch)` as the snapshot if `getCurrent().relativePath.isEmpty()`, otherwise store an empty snapshot, then compare as usual.
- [x] Run `python scripts/run_unit_tests.py --filter InitPreset`; both cases pass.
- [x] Run `python scripts/check_comments.py` and `python scripts/run_unit_tests.py`; both pass.
- [x] Commit `fix(presets): the modified mark survives closing the plugin`.
