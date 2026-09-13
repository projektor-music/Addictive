# DomainStateWatcher.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/_module.md`](docs/human-documentation/src/Core/_module.md).
- The counters it polls, and the class it is useless without: [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md).
- Its owner: [`docs/human-documentation/src/PluginEditor.md`](docs/human-documentation/src/PluginEditor.md).
- [`docs/conventions.md`](docs/conventions.md) — the polling convention this class is the implementation of.
- The tier rule that decides which values reach the UI this way: [`docs/glossary.md#automatable-and-modulatable-vs-modulatable-only`](docs/glossary.md#automatable-and-modulatable-vs-modulatable-only).

## Role
Turns the registry's per-entry version counters into message-thread callbacks: one 60 Hz timer, owned by the editor, that compares each registered watch's last seen version against the entry's current one and calls back when they differ.

## Design reasoning

**The UI learns about domain-state changes by polling, not by being notified, and that is the decision this whole file exists to implement.** A push notification would have to marshal from whichever thread wrote to the message thread, and `MessageManager::callAsync` is a raw heap allocation per call (`juce_MessageManager.h:127`) — verified in the pinned JUCE submodule rather than assumed. Once the modulation router writes domain state from the audio thread, a marshalling listener therefore becomes a real-time violation *per value per tick*. Polling moves that cost off the write path entirely: a writer bumps one atomic counter and is done, and a 512-value preset load coalesces into a single refresh instead of 512 allocations and 512 callbacks.

*Rejected:* **a listener list on the registry**, the shape the APVTS path already uses and therefore the familiar one — it is exactly the shape that cannot survive an audio-thread writer. And **checking the version inside `paint()`**, which needs no timer at all and would be free — but JUCE only calls `paint()` when something has invalidated the component, so a version check there would never run without something else already triggering it. The cheap answer is not merely worse; it does not function.

**This is the plugin's first `juce::Timer`.** There was none anywhere in `src/` before it, and `BaseComponent` has no periodic hook — so there was no existing periodic mechanism to extend, and no established convention to follow. That is worth knowing before someone adds a second timer somewhere: the intended shape is one central poller with per-consumer rate divisors, not a timer per component.

**The editor owns it, so the timer lives and dies with the window.** A closed editor or a headless instance runs no timer at all — the poll exists to serve a visible UI and has no purpose without one. The processor was the alternative and would have made the watcher outlive every editor, which buys nothing: nothing off-screen needs to hear about a change.

**Rate divisors are per consumer, and the base interval is not the knob.** A slow consumer raises its own divisor rather than the shared interval being lowered, so one sluggish watcher cannot make every other one sluggish too.

**The divisor gates the version read, not just the callback — and that rule is the one correction the plan needed.** As originally written, the plan said to update `lastSeenVersion` on every tick and fire only on a gate tick. Taken literally that silently drops changes: a divisor-4 watch would fire only if the version happened to move during the one tick in four when the gate was open, and every change on the other three ticks would be absorbed into `lastSeenVersion` and never delivered. A divisor above 1 would then deliver almost nothing. Skipping the read on a gated-out tick fixes it: a change arriving on tick 1 is still waiting to be found on tick 4. Nothing is ever lost, several changes inside one window collapse into one callback, and the divisor does the work its name implies — a divisor-4 watch performs a quarter of the version reads. The only cost of raising a divisor is latency, bounded by `rateDivisor` ticks. Decided 2026-08-27.

*Rejected:* **a dirty flag** — read the version every tick, set a flag on any difference, and deliver it on the next gate tick. Delivery is identical to what shipped, with the same worst-case latency, but every watch then pays a full-rate version read regardless of its divisor, so the divisor saves only the callback and not the polling.

**A watch is seeded with the entry's current version, so registration never fires.** A consumer paints its own initial state; the watcher's job starts at the *next* change. Starting `lastSeenVersion` at 0 would have fired once for any entry that had ever been written — which, after a preset load, is every entry.

**Registrations are keyed by an owner pointer that is never dereferenced.** A component calls `unwatchAll(this)` in its destructor and is done, however many watches it registered. The pointer is stored and compared only, so it may safely dangle between the owner's destruction and its `unwatchAll()` — it must simply not still be registered by the time another object is allocated at the same address. Keying by owner rather than returning a per-watch token is what lets a component with several controls clean up in one line.

**A watch that could never fire is dropped at registration rather than carried and skipped.** An invalid handle means a caller resolved an ID that was never declared; keeping the registration would hide that behind a control that merely never updates, which is much harder to notice than nothing being registered at all. Same for an empty callback.

**`timerCallback()` is public, which is not the JUCE default and is deliberate.** The class inherits `juce::Timer` privately — the timer is a mechanism, not part of its interface — but the override itself is public so the unit tests can drive a deterministic tick. That matters more than it looks: a test that waited on the real timer would be asserting against the wall clock, could not assert "fired exactly once" at all, and would either be flaky or take seconds per case. The developer chose this over the two alternatives on 2026-08-27.

*Rejected:* **a public `poll()` that `timerCallback()` forwards to** — it names the operation and keeps the JUCE callback out of the public surface, at the cost of one more function. And **`friend class DomainStateWatcherTests`** — nothing public is added, but the production header then names a test file and the friendship has to be maintained if the suite is ever split or renamed.

## History & evolution

**Created 2026-08-27**, as the fourth and last source file of the domain-state layer, after [`DomainStateConfigs.h`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md), [`DomainStateRegistry.h`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md) and that registry's serialization. It has no history before that.

Its content comes from the same 2026-08-25 design session as the rest of the layer, which settled polling over push notification and editor ownership over processor ownership. Two things were settled during implementation rather than in that session: the divisor semantics above, and the visibility of `timerCallback()`.

**Its first consumer arrived 2026-08-27**: `OutputSectionComponent` registers one watch per toggle, both at **divisor 4**, both calling the same refresh. It reached the module by constructor injection down the chain the editor already builds — editor → `OvertoneComponent` → the module — which is why the editor still has no accessor for the watcher. An unused getter would have been dead public surface, and a used one would have been a second route to something that already has one.

**The no-fire-on-registration rule turned out to be the module's problem to solve**, not this class's. A watch starts from the entry's current version and reports the *next* change, so a consumer built over already-engaged state sees nothing until something moves. The module seeds itself from the registry before registering, and that seed is load-bearing — every editor reopen is exactly that case. Worth knowing before anyone "helpfully" makes registration fire once: it would make the seed a double refresh rather than removing the need for it, and would fire on every consumer that does paint its own initial state.

**A second registration kind arrived 2026-09-13: `watchTick()`, with no entry behind it.** Its
consumer is the on-control modulation marker, which follows a value the audio thread *publishes* —
there is no registry entry and therefore no version counter to compare against. It rides this one
poller rather than starting a second timer, which is the rule this class exists to keep: a widget
family that had started its own `juce::Timer` would have been one timer per modulatable control, at
60 Hz, for a display that is off most of the time. The tick registrant is distinguished by a
`everyTick` flag on `Watch` rather than by an invalid handle standing in for it — an invalid handle
already means "a caller resolved an ID that does not exist", which `watch()` drops on purpose, and
one sentinel cannot carry both meanings. It is checked BEFORE the version read, since `getVersion()`
on an invalid handle would answer the same number forever.

## Open questions / friction with Plugin-vision

- **The base interval is a guess, not a measurement.** 16 ms was chosen as "about a frame" before anything was polling. The first consumer runs at divisor 4 and would not notice a slower base, so nothing has yet established what the base actually needs to be. It is the number most likely to change once `HarmonicEditor` moves onto this path and a 512-element redraw is being triggered by it.
- **Re-entrancy is unhandled and unenforced.** A callback that calls `watch()`, `watchTick()` or `unwatchAll()` mutates the vector the poll is walking. The contract says not to, and nothing checks — there is no consumer yet that would want to, so an assertion would be guarding against a hypothetical.
- **Nothing coalesces across entries, and the first consumer already meets it.** `OutputSectionComponent` registers two watches that call the same refresh, so both entries changing in one tick produce two identical refreshes. Harmless — the second finds nothing to change, because `setToggleState()` ignores a value it already holds — but it is the case a coalescing watcher would collapse.
- **The owner-key lifetime rule now has a real consumer**, and its destructor calls `unwatchAll(this)` — asserted by a unit test that destroys a module and then polls. The failure it guards against, an owner destroyed without unregistering and its address reused, still cannot be *provoked* by a test; only its absence is checked.

## Reference

**Public types:**
- `ChangedCallback` — `std::function<void()>`. Named rather than spelled inline partly for readability and partly because `check_comments.py` cannot parse a `std::function<void()>` sitting in a parameter list: its declaration regex stops at the `)` inside the template argument, so the last parameter reads as undocumented. The alias is the same shape `DomainStateConfigs::DefaultGenerator` already uses.

**Construction:**
- `explicit DomainStateWatcher(const DomainStateRegistry&)` — stores the reference and starts the timer immediately. The registry must outlive the watcher.
- `~DomainStateWatcher()` — stops the timer. Any watch still registered is dropped without being called.

**Registration** (message thread only):
- `watch(const void* owner, DomainStateRegistry::Handle, int rateDivisor, ChangedCallback onChanged)` — registers a callback. `rateDivisor` is clamped up to 1. An invalid handle or an empty callback registers nothing. Never fires on registration. Registering the same owner repeatedly adds watches rather than replacing one.
- `watchTick(const void* owner, int rateDivisor, ChangedCallback onTick)` — registers a callback with no entry behind it, fired unconditionally on every tick the divisor lets through. `rateDivisor` is clamped up to 1; an empty callback registers nothing. Removed by `unwatchAll()` exactly like an entry watch, so a registrant makes one call in its destructor whichever kind it holds.
- `unwatchAll(const void* owner)` — removes every watch under `owner`. Calling it for an owner with nothing registered is normal.

**Polling:**
- `timerCallback()` — advances the tick counter, then for each watch whose `tickCounter % rateDivisor == 0` fires unconditionally if it is a tick registrant, and otherwise reads the entry's version and fires when it differs from the last one seen. Public only so tests can drive a tick; nothing in the plugin calls it by hand. A callback must not register or remove a watch.

**Private:**
- `struct Watch` — `owner`, `handle`, `rateDivisor`, `lastSeenVersion`, `onChanged`, `everyTick`.
- `registry` — the reference read for version counters, never written.
- `watches` — `std::vector<Watch>`, in registration order.
- `tickCounter` — incremented once per `timerCallback()`; what every divisor is measured against.
- `baseIntervalMs` — `16`, i.e. ~60 Hz. A slow consumer raises its own divisor instead of this being lowered.

## Source files

**Documents this file:**
- [`src/Core/Parameters/DomainStateWatcher.h`](src/Core/Parameters/DomainStateWatcher.h)
- [`src/Core/Parameters/DomainStateWatcher.cpp`](src/Core/Parameters/DomainStateWatcher.cpp)

**Related — source for files this doc refers to:**
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Tests/UnitTests/DomainStateWatcherTests.cpp`](src/Tests/UnitTests/DomainStateWatcherTests.cpp)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
