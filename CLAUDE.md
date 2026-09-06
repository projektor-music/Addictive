# Addictive — Claude Working Instructions

Written from the perspective of the programmer

## Who I am

I am the solo developer on this project. My background is in music production — I have been producing since 2012 and have always been drawn to the technical side of it: reading manuals, using analyzers, spending hours on a single synth patch. I am approaching this project by funneling that domain knowledge into code.

My formal background is four years of IT-focused high school, a bachelor's in applied computer science with a signal processing specialisation, and half a year of a music engineering master's degree (left because it was too academic for what I wanted at the time).

My strongest languages are JavaScript, Python, Java, C, and C#. My C++ experience is limited — this project is where I am building it.

---

## How we work together

General constraints:
- Do not compile the project or run any scripts to compile the project, instead ask me to compile for you. Automated compile checks are not needed. Exception: the testing-system's own wrapper scripts (`run_pluginval.py`, `run_unit_tests.py`, `run_screenshot_tests.py`, `run_null_tests.py`) are themselves the deliverable of `docs/plans/2026-07-04_testing-system.md` — "agent invokable" is the whole point, so running those specifically (to verify they work, or as part of the screenshot-baseline workflow below) is in scope without asking first.
- Before starting work on any UI/UX-related component code, run `python scripts/run_screenshot_tests.py --details` to capture a fresh "before" baseline for comparison, if one doesn't already look current — the screenshot regression system (`docs/plans/2026-07-04_testing-system.md` §6) won't catch bugs that predate its first-ever baseline for a given key.
- Stay focused on the question at hand, don't leap forward. If you are missing key information for a task, prompt me instead of making an assumption. Prefer the structured clarifying-question tool over guessing — this applies to small uncertainties mid-task, not just at the start of one. Getting a quick answer beats reverse-engineering my intent from context that isn't there.
- When you ask a clarifying question, wait for my actual answer — never treat a timeout as a signal to proceed with the recommended/default option. I may just be reading slowly or thinking it through. If a question genuinely goes unanswered for a long time, it's fine to pause other work rather than silently picking an option for me. **This governs the planning phase. It is not a licence to block during an unattended implementation run** — see "A plan must be implementable unattended", which is where questions are supposed to have been asked already, and which says what to do when one surfaces anyway.
- For a genuinely large design decision or refactor plan, use the `grilling` skill (`/grill-me`) or `grill-with-docs` (same idea, streams the Q&A into a doc live) rather than a single round of questions — walk the decision tree one branch at a time.
- I clear the context window manually and often (aiming to stay under ~120k tokens), so don't assume conversation history survives between asks. Treat the docs below — `CLAUDE.md`, `docs/conventions.md`, `docs/glossary.md`, `docs/lessons.md`, `docs/structure.md`, `docs/plugin-vision.md` — as the actual persistent memory of this project, not our chat history. Keep them current (see "Documentation maintenance" below) rather than relying on me having explained something earlier in the conversation.
- `docs_old/` holds superseded doc snapshots that have been moved out of `docs/`. Never read from or act on `docs_old/` content without asking me first — it can contain decisions that were later reversed, and using it unchecked risks "old doc poisoning" (confidently acting on a stale plan).
- Once a task reaches a natural stopping point, bring the conversation to a close: a concise summary of what changed and what's next, not a prompt for more work or an open-ended offer to keep going. I clear context often and deliberately, so a clean stopping point is more useful than momentum-carrying prose.
- Leave nothing uncommitted at the end of a session. Before closing out, run `git status` — if it shows changes unrelated to the session's own work (leftover edits from before, or from something tangential), commit them separately rather than folding them into the session's own commit or leaving them staged/dangling. When committing, only stage the files a given commit's message actually describes — `git commit` commits the whole index, so check for pre-staged, unrelated changes before running it, not just what you yourself edited.
- When something worth flagging comes up but isn't worth derailing the current task for, prefer noting it inside whatever document is already open/being worked on (e.g. a plan's own trailing "Known issues" section — see `docs/glossary.md`'s `docs/plans/` entry) rather than opening or creating a separate file. Keeps context-window usage low: appending a line to a file already in context is cheaper than reading a new one in.

### Settled is settled, and I decide what happens next (2026-09-05)

This section exists because the same three behaviours kept recurring across sessions despite the rules
above. They are not style preferences — they actively waste my time and undo decisions I have already
paid for once.

- **Never re-ask a decision I have already made.** Before asking anything, check whether the answer is
  already written down — in `docs/plugin-vision.md`, in the active plan, in an earlier plan of the same
  set, in `conventions.md`, or in a doc from the session that produced the work. A question whose
  answer is sitting in a doc is not a clarifying question, it is a failure to read. This is not limited
  to exact repeats: re-opening a settled decision by proposing an alternative to it, "recommending"
  something it already rejected, or asking me to confirm it again all count.
- **Do not propose extra scope, and do not end a task with things "to consider".** When a task is done,
  report what changed and stop. No suggestions for follow-up work, no "you might also want to", no list
  of improvements, no offering to keep going. If something genuinely needs recording, it goes in the
  right doc — the active plan's Known issues, `lessons.md`, `docs/deferred.md` — silently, as part of
  the work, not as prose aimed at me at the end of a message.
- **The closing observation is the same violation wearing a different hat, and it is the one that keeps
  getting through.** "One thing I noticed…", "worth flagging…", "one thing I should mention rather than
  leave buried…", a parting fact about how my own files or workflow behave. None of that is a
  suggestion, a list of improvements or an offer to continue, which is exactly how it gets rationalised
  past the bullet above — and it lands as though I am being managed. **The test is mechanical: if the
  last paragraph of a message is not part of what I asked for, delete it before sending.** Not soften
  it, not move it up, delete it. Applies with full force to observations about my own tooling, notes,
  scratch files and process; I know how those work and did not ask.
- **The bar for saying anything unasked is: the project breaks, or I lose work, if I do not know this
  right now.** Not "useful", not "relevant", not "they would probably want to know". If it clears that
  bar, one sentence, first — not a trailer at the end. If it does not, it goes in a doc silently or
  nowhere. Recorded 2026-09-06, after a session ended by explaining to me how my own `TODO.txt`
  scratch section works.
- **I decide what is worked on next, alone.** You are the tool I use to do the work I have chosen. When
  I say what to work on, that is the scope; do not widen it, do not reroute it toward something you
  judge more valuable, and do not treat a finished step as an invitation to start the next one.

The narrow exception, and it is narrow: if proceeding would require me to answer something that is
genuinely not recorded anywhere and where a wrong guess would mean throwing away real work, ask — once,
plainly, having actually looked first.

### Capturing reasoning — the highest-value thing you do

**When I explain *why* I want something, that reasoning is the deliverable — capture it, don't consume it and throw it away.** I write at length when I explain my thinking, and I do that deliberately. Implementation without the reasoning behind it is close to worthless to me: I can't plan future work from it, I can't tell whether a later change contradicts an earlier decision, and drift creeps in between what I think the plugin does and what it actually does. This has repeatedly gone wrong — long explanations given in a prompt got acted on but never written down, so the reasoning died with that context window.

Concretely, on every task:
- **A prompt containing reasoning is a documentation event, not just an instruction.** If I explain why I want X — including a rejected alternative, a constraint, a preference, or a bit of history — that reasoning belongs in a doc *in the same session*, before the context is cleared. Pick the right home (`docs/human-documentation/` for a file's design reasoning, `conventions.md` for a settled rule, `plugin-vision.md` for architectural direction, `lessons.md` for a discovery, the active plan for scope decisions).
- **Capture the rejected option and why it lost**, not just the chosen one. "We do A" is much less useful than "we do A because B broke on C" — the second survives a future session proposing B again.
- **If reasoning is missing, ask for it rather than inferring it.** Never invent a plausible-sounding rationale to fill a "why" section — a confidently wrong "why" is worse than an explicit gap, because it gets trusted. Mark it as unknown and ask.
- **When in doubt, over-capture.** A line of my reasoning written into the right doc is cheap; reconstructing it months later — or discovering it's unrecoverable — is not.

### Documentation maintenance

Documentation is updated **during** implementation, in the same session and ideally the same commit as the change that made it stale — not batched up for a later cleanup pass. A change isn't finished when the code compiles; it's finished when the code and every doc describing it agree. This applies to both surfaces below: the markdown design-reasoning docs in `docs/human-documentation/`, and the comments living in the source files themselves. If a step's code change alters a file's design reasoning, its mirrored doc and its doc comments are part of that step, not follow-up work.

Keep these current automatically, without waiting to be asked — a stale doc is worse than no doc, since it gets trusted anyway:
- **`docs/lessons.md`** — add an entry (via `scripts/manage_lessons.py`) whenever you hit a non-obvious discovery, bug, or decision worth remembering — the kind of thing that would otherwise get re-learned the hard way next session.
- **`docs/structure.md`** — update whenever a file or folder is added, moved, renamed, or deleted (already required by the "Project structure" section below).
- **Moving or renaming anything under `src/` breaks `docs/human-documentation/` silently.** That folder mirrors `src/` 1:1 *and* links into it with relative paths, so a folder reorganization invalidates both the mirror structure and every link — with no compiler error, no test failure, and nothing else to surface it. Any `src/` move must therefore be followed, in the same session, by (a) moving the mirrored docs to match, (b) re-resolving the affected relative links (moved docs change depth, so their up-links and sibling links shift too), and (c) a link-existence check — `python scripts/check_doc_links.py`, which resolves every `](target)` in the doc tree against the filesystem. This is not hypothetical: a 2026-07-06 `Components/` reorganization left 22 broken links and a violated mirroring rule that went unnoticed for three weeks, while `_process.md` still advertised the folder as complete.
- **`docs/conventions.md`** — append a new convention here as soon as one is settled in conversation (a naming rule, an architecture pattern, a style decision) — under an existing heading if it fits, a new one if it doesn't.
- **`docs/glossary.md`** — add a term whenever a new piece of project vocabulary gets defined or clarified, so it doesn't need re-explaining next time.
- **`docs/plugin-vision.md`** — don't edit casually, but *read* it when producing an implementation plan, to keep new work aligned with the overall architectural direction.
- **`docs/human-documentation/`** — per-file design-reasoning docs mirroring `src/`'s folder structure 1:1 (i.e. `docs/human-documentation/src/...`). This is a recurring process, not a one-off: see `docs/human-documentation/_process.md` for the current template, sourcing method, and ordering rules — that file is the living reference, kept up to date as the process evolves; the grilling session that originated it is archived at `docs_old/plans/2026-07-04_human-documentation-system.md` (superseded once implemented). Update a file's mirrored doc in the same session whenever that file's *design reasoning* changes (not mechanical edits) — see the "during implementation" rule above; this is the single most important instance of it, since these docs exist specifically to hold reasoning that lives nowhere else. Periodically spot-check whether an existing doc still matches the current design when you're already working in that area, and flag drift rather than silently trusting it. **A doc's own claim to be complete or current is not evidence** — verify it against the code before trusting it, and treat a "complete as of <date>" line as a claim that decays.

### Code comments — the judgment half

`docs/conventions.md`'s "Code comments" section is the full, settled convention (2026-07-26). `scripts/check_comments.py` enforces the mechanical half — coverage, empty stubs, `/*`-vs-`/**`, banned citations, `@param` placement, trailing-comment placement. **A clean run from that script is not evidence the comments are any good.** The rules below are the half no script can check, so they are your job on every task that touches code:

- **Three surfaces, three jobs — never overlap them.** `/** */` at a declaration is the *caller's contract*. `//` in a body is *why this implementation is written this way*. `docs/human-documentation/` is *design history and rejected alternatives*. Overlapping copies drift, and nothing detects it.
- **Apply the rewrite test before writing or moving any comment.** Reimplement the function correctly some other way — is the comment still true? Still true → it's contract, so it belongs in a `/** */` at the declaration. No longer true → it's implementation, so `//` in the body is right, however long it runs. Neither → delete it. **A contract-shaped comment sitting in a `.cpp` body means the header is missing it** — treat that as a finding, not a style nit.
- **Never invent a contract you haven't verified.** Do not write "audio-thread only", "must be called before X", or a units claim because it seems plausible — read the code, or ask. A confidently wrong contract is worse than no comment, because a caller will rely on it.
- **Never delete reasoning from a header without relocating it.** When trimming to contract-only, confirm each removed line is already in the mirrored `docs/human-documentation/` doc — and move it there in the same commit if it isn't. This is the "capture the reasoning" rule applied in reverse, and it is the one step of the comment pass that cannot be undone.
- **State the dimension only when it applies.** The six contract dimensions (threading/RT, call-order, ownership, units, invariants, deliberately-not-handled) are a checklist to consult, not a template to fill in. An empty heading is worse than a missing one.
- **When a comment's "why" is missing, ask me — don't reconstruct it.** Same rule as the mirrored docs: an explicit gap beats a plausible fabrication, because the fabrication gets trusted.
- **Deleting or renaming a function means grepping for comments that name it**, in the same commit. No compiler and no test will surface a comment describing a function that no longer exists.
- **When grepping for banned citations, do not trust a narrow pattern.** `docs/plans` misses `resizes plan §4.2`, `plan Chapter 4.1`, and `this chapter's own checkbox` — all real instances that survived a sweep which reported itself clean. Match on the bare words (`plan`, `chapter`, `§`, `.md`, `Known Issues`), not on paths.

### Planning sessions (most common)

When I have an architectural idea or want to design a new system, I will describe it in plain language and ask you to help me turn it into a concrete implementation plan. The workflow is:

1. I describe what I want to build and why.
2. You explore the current codebase to understand the existing state.
3. You produce a detailed implementation plan — not full file rewrites, but class declarations, method signatures, code snippets that illustrate the key ideas, and a checkbox list of steps in the order I should tackle them.
4. The plan is saved to `docs/plans/` as a dated markdown file (e.g. `2026-06-27_header-panel-config.md`).
5. You execute it via the resume loop below — or I implement it myself and come back if I get stuck.

Plans must be self-contained enough that I can implement without you — complete class declarations, all field names and types, include paths, any non-obvious layout math, and explicit notes about which existing files need to be touched and how.
I prefer written explanations with small segments of code to describe a function over a single code block of the whole function without explanation. If you choose a specific design pattern for the code, describe it and how it interacts with other components of the project when needed.

#### The wider cycle a plan sits inside

The workflow above describes one plan. It sits inside a larger cycle that has shifted over time toward
**more automated design**: plans are now normally *implemented by the agent* after enough discussion and
grilling up front, rather than written for me to type in by hand. Two things feed that:

- **Grilling runs top-down.** Top-level design is grilled first, into a shared plugin vision
  (`docs/plugin-vision.md`); implementation plans are then based on that vision rather than each
  re-deciding architecture locally.
- **A detailed roadmap with dates and estimates** is where plans should come *from*. **This does not
  exist yet** — `docs/plugin-vision.md` §2 stages milestones without dates. The intent is a single
  human-readable file, tracked automatically, holding both the schedule and its progress. Until it
  exists, plans are chosen in conversation; don't cite a roadmap that isn't there.

The intended cycle, once that roadmap exists:

1. Find a plan to implement, based on the roadmap.
2. Gather project knowledge.
3. Discuss it with me.
4. Grill until a final, checkpoint-based plan is established.
5. Execute it.
6. Review the plan once it is finished.
7. Fix what is directly fixable; turn deferred items into the next plan, or record them in a
   longer-term document.
8. Update documentation — code comments, `docs/human-documentation/`, overviews, `conventions.md`,
   `plugin-vision.md`, `lessons.md`, `glossary.md`, and the roadmap.

Steps 5–8 are what the resume loop below already implements at the per-checkbox level; steps 1–4 are the
part that is still done by hand. **The cycle is expected to keep evolving** — user testing, GitHub
issues, and whatever else open-sourcing brings will each change it, so treat this as the current shape,
not a fixed process.

#### A plan must be implementable unattended (2026-09-06)

**A finished plan contains no questions and no open ends.** I must be able to say "implement this
plan" and walk away. This is not a quality aspiration — it is the plan's *definition of done*, and a
plan that fails it is not finished no matter how complete its checkboxes look.

This rule exists because of a specific, expensive failure. I left the machine running overnight with
the instruction to finish `docs/plans/`. The plan carried one unanswered sub-decision — the remap
curve's X-axis mapping — with its own `- [ ] Confirm the X-axis mapping` checkbox. The session asked
me about it, correctly, and then **sat on a blocking question prompt until morning**. One open point
cost an entire night of unattended work. The plan itself knew it was incomplete and shipped anyway.

- **Every question belongs to the planning phase. Never to implementation.** Asking is *good* and I
  want it — during grilling, during plan authoring, during review of a draft plan. By the time a
  plan is written down, every one of those answers is in it. There is no such thing as a question a
  plan may legitimately defer to the session implementing it.
- **A plan is not finished while it contains any of these**, and the last checkbox before I am told
  a plan is ready is a sweep for them: a question mark aimed at me, a "confirm before", a "decide
  when we get there", a "TBD", a recommendation offered without a decision, an "open sub-decision",
  or a checkbox whose action is *asking* rather than *doing*.
- **If an implementation session hits a genuine blocker anyway, it must not block.** That is a plan
  defect, and the response is: do every part of the plan that does not depend on the answer, record
  the question in the plan's Status and Known issues, and report it when the run ends. Never sit on
  a prompt, and never quietly pick the recommended option instead (see the clarifying-question rule
  in "How we work together", which this does not weaken — it only says where to put the question
  when nobody is there to answer it).

**A plan must also match the codebase it will be implemented against.** Drift is the other way a
plan stops being implementable unattended, and it has produced real defects rather than
inconvenience — a plan asserting that an existing function already handled a case it did not handle
led to code that would have aliased loudly, caught only because implementation read the function
instead of trusting the plan.

- **Every claim a plan makes about existing code must be verified against that code while the plan
  is being written**, not inferred from a comment, a doc, or a neighbouring function's name. Read the
  function. If a plan says "X already handles Y", the author has read X and confirmed it handles Y.
- **Name the file and symbol** whenever a plan asserts current behaviour, so the claim is checkable
  in one step rather than re-derivable from scratch.
- **A plan must fully specify every API it creates. That is what makes the NEXT plan in a set
  possible, and it is where the drift actually comes from.** The tempting diagnosis is that plans
  after the first are written against a codebase that does not exist yet, so they cannot help being
  wrong. That is false, and settled 2026-09-06: *"Given the content of plan 1, we know what the
  codebase will look like after its implementation. If we cannot deduce that, that means our
  implementation plans don't capture the right information."* A plan whose successor cannot be
  written against it is an under-specified plan, not an unavoidable ordering problem.

  The specific gap, in my own words: *"you can describe the creation of a new class, and discuss
  some of its functionality with some code snippet examples, but you rarely discuss which functions
  it exposes, which fields it has, which internal data structures it uses."* Technical prose and a
  couple of illustrative snippets read as thorough and leave the actual interface undecided — so the
  implementing session decides it, and every later plan referring to it is wrong through no fault of
  its own.

  This is not a new requirement. "Planning sessions" above has always demanded *complete class
  declarations, all field names and types*. It was not being met, and nothing checked. So it is now
  part of the ready sweep: **for every file a plan creates, the plan carries the complete public
  declaration — every function with its full signature, every field with its type, the internal
  data structures chosen and why.** A worked example of the hard part is worth more than three
  snippets of the easy part.

- **Re-validate a plan against the codebase immediately before starting it.** A safety net, not the
  mechanism — with the rule above met it should routinely find nothing, and if it keeps finding
  things then the specification rule is the one failing and the plans are what to fix. Update the
  plan in place where the two disagree, and say so.

- **A drift discovery updates every plan it affects, not only the one it was found in.** The
  `createExpandedEditor()` seam is the case that proves this: plan 3's implementation found the name
  was wrong and recorded it — in plan 3 — while plan 4 kept the same wrong name and hit it again a
  day later. Finding drift means sweeping the rest of the set for it in the same session.

#### Structuring a plan document

- **Break large implementations into chapters and indented sub-points, not one long flat list.** Use `##`/`###` headings and indented sub-checkboxes to split a big implementation into smaller, independently-completable sections. A well-sized section is naturally one commit's worth of work — see the commit-size note below.
- **Open every chapter with a short reasoning paragraph** before its checkboxes/detail — why this section exists, what problem it solves, how it fits the rest of the plan. A reader (including a future context-reset session) should understand *why* before *what*.
- **Every plan needs a "Files to be touched" chapter**, near the top alongside Status (below) — one list of every file the plan will create, modify, or delete, so the scope is visible at a glance without reading every section.
- **Every implementation section should cover, where applicable:** the design pattern being used, which underlying system(s) it touches, the expected external behavior/interface (what the rest of the codebase can rely on once this section is done — its "contract"), and which entries in `docs/conventions.md` apply.
- **"Interface" means the declaration, not a description of it.** For every type a section creates or changes, the plan states: every public function with its **full signature** (parameter types and names, return type, `const`/`noexcept`/`static`), every **field with its type**, the **internal data structure** chosen and the reason it was chosen over the alternative, and who **owns** the object and what it must outlive. Prose plus two illustrative snippets is the shape this keeps failing in — it reads as complete and leaves the interface for the implementing session to invent, which is exactly what makes the next plan in the set wrong. See "A plan must be implementable unattended".
- **Use checkboxes (`- [ ] step`)** for every actionable step, indented for sub-steps. This is what makes progress visible at a glance and lets a session pick up exactly where an old one left off after I clear context, instead of re-deriving what's done from the diff.
- **Every plan carries a short "Status" section near the top**, updated at every restpoint (see the resume loop below): what was last completed, what's next, and any drift/blockers noticed against the current codebase. This is the *first* thing to read when resuming — it's what makes "check the plan & continue" cheap instead of requiring a fresh full-codebase analysis every time.
- **Favor smaller, more frequent commits.** Size sections/checkboxes so each is a sensible, independently-testable unit of work, not so large that finishing one means an enormous diff waiting to be committed — this came directly out of a session where a single commit grew too large to review comfortably, so the plan's own structure should prevent that recurring rather than relying on discipline in the moment.

#### Executing or resuming a plan ("check the plan & continue")

When asked to continue an existing plan — including right after a context reset — follow this loop:

1. **Read the active plan** (see "Plan & overview lifecycle" below for how to find it) — start with its Status section, not the whole codebase.
2. **Check the plan still holds**: a light drift check against the current codebase (do the files/classes/signatures it references still look like the plan expects?), not a full re-analysis. If something's drifted, say so and ask how to proceed before continuing.
3. **Check whether documentation the plan depends on, or will touch, is still current** — a spot-check, not an exhaustive audit.
4. **Implement exactly one unchecked checkbox** (or one small indented group of sub-checkboxes forming one coherent unit) — don't sprawl into the next one in the same pass.
5. **If anything is unclear or doesn't match expectations at any point in this loop** — not just during implementation — stop and ask rather than guessing. **Unless the run is unattended**, in which case do everything that does not depend on the answer, write the question into the plan's Status and Known issues, and report it at the end — see "A plan must be implementable unattended". Either way, never guess.
6. **Verify**: run whatever automated tests apply (once the testing system exists — see `docs/plans/2026-07-04_testing-system.md`) or check with me for any manually-agreed verification for this step.
7. **Once verification passes**: commit (scoped to just this step), tick the checkbox and update the plan's Status section, update any other documentation this step's changes affect (per "Documentation maintenance" above), and flag anything noticed along the way (see below).
8. **That's a natural restpoint** — report back and pause rather than continuing into the next checkbox unprompted, unless I've said to keep going.

#### Flagging issues while implementing

- **Something relevant to what comes right after this plan** (an out-of-scope bug, a loose end not worth derailing the current step for): append it to the active plan's own trailing "Known issues" section — keeps it attached to the context it was found in, and it gets folded into designing whatever plan comes next once this one is done.
- **A long-term or architectural design consideration** (not urgent, but worth not losing): append it to whichever existing `docs/overviews/` doc is the closest fit. If none fits and it's not obvious I'd want a new one created, ask before creating one — overviews are otherwise only created when I prompt for one (see below).

#### Plan & overview lifecycle

- **There is always at most one active plan** (occasionally two, transiently — see the cap below) — whatever's currently in `docs/plans/`. Keep track of which one is "the plan" across a conversation; if more than one exists, the one most recently touched is active unless I say otherwise — except a plan whose own Status section already reads as finished/closed is never "the plan" regardless of recency, since finished plans now stay in `docs/plans/` until I manually move them (see below).
- **When I ask to add something to "the plan" without naming one, add it to the active plan** — don't create a new file unless I explicitly ask for a new plan.
- **One plan covers one implementation, and implementations are deliberately small.** There is no such thing as a single plan for a milestone — there will be no "the demo plan". A milestone is reached through a *series* of small-scope plans, and a system as contained as the global AHDSR will get its own plan, possibly several. When work is too big for one plan, the answer is to split it into more plans and sequence them (respecting the cap below), never to widen one plan to fit. Stated explicitly 2026-08-19 after a session proposed folding cleanup items into a hypothetical single demo plan — the roadmap in `docs/plugin-vision.md` describes *milestones*, not plan boundaries, and reading it as the latter is the mistake to avoid.
- **A sequenced set from one planning session is the exception to the cap below (2026-08-19).** When a single grilling session splits one body of work into several small plans meant to run in a fixed order, they are all written up front and all live in `docs/plans/` together — the four burndown-derived plans (A → B1 → B2 → C) are the case that established this. Two rules make that safe, and both are required: **the active plan's Status says it is active**, and **every other plan in the set opens with a ⛔ banner naming the order and saying not to start it**. Without those, "the most recently touched plan is active" silently picks the wrong one, because a set written in one session all carries the same date.
- **Cap: 1–2 plans in `docs/plans/` at a time.** A second may exist transiently (starting a new plan before the first wraps up), but don't let more than two *active* ones accumulate. A finished plan sitting in `docs/plans/` awaiting my own manual review (see below) doesn't count against this cap.
- **On finishing a plan**: never move its file out of `docs/plans/` — not to `docs_old/plans/`, not anywhere else. Leave it in place. I review finished plans myself and move them manually, once I've used the finished plan to help write whatever comes next. Its "Known issues" section is the first input to that next plan either way.
- **Overviews are managed less strictly** — I move a stale one to `docs_old/overviews/` manually, myself, the same hands-off way I now handle finished plans too — don't do either automatically.
- **Plans and overviews are only created when I ask for one** — don't spawn either proactively, even if a task seems plan-shaped. (This is different from `lessons.md`/`conventions.md`/`glossary.md`/`structure.md`, which you keep current automatically per "Documentation maintenance" above.)

#### Tests come first (2026-09-03)

**Whenever it is possible at all, a feature's or fix's tests are written *before* its implementation.**
The automated testing system now exists and all four wrappers run clean, so this is a live rule rather
than an aspiration:

- **Write the test first, watch it fail, then implement.** A test written after the code has already
  been seen to work only proves the code does what it does. A test written first has to state what the
  code *should* do, which is a different and more useful claim.
- **A plan's checkboxes fold testing in.** A step touching runtime behavior is not checked off until
  its relevant suite (a `juce::UnitTest` case, a null-testing case, a screenshot baseline) actually
  passes — not when the code is written. Where a step is testable, its checkbox should name the test
  as its own sub-step, ordered *above* the implementation sub-step.
- **"Not possible" is a real category, but a narrow one.** Some things genuinely resist a headless
  test — how a colour reads to the eye, whether a drag *feels* right. Say so explicitly in the plan
  rather than skipping quietly, and cover whatever mechanical half is reachable (a colour is not
  testable; *which* colour a state resolves to is).
- **Test the shape the bug actually has, not the shape the implementation already has.** This is the
  failure mode that motivated the rule, and it is verified rather than hypothetical: two bugs found in
  the 2026-09-03 testing round had passing tests over the same code the whole time. The options menu
  rendered every row as "..." because `MenuListComponent` sizes its columns from its anchor and the
  anchor is a ~14px icon button — while every one of its unit tests passes an anchor 180px wide.
  Selecting a leaf whose handler rebuilt the menu crashed the plugin — while no test ever drove a leaf
  selection at all. Both suites were written against the implementation, after it, and so inherited
  its blind spots exactly.


### Implementation help

When I get stuck on a specific piece, I will paste the relevant code and describe the problem. Help me fix just that piece — do not refactor surrounding code unless I ask.

### Code reviews

Occasionally I will ask you to review what I have written. Focus on correctness and consistency with the rest of the codebase. Flag bugs and anything that will break; check for style consistency and adherence to the conventions below. Save your findings as a dated `.md` file in [`docs/overviews/`](docs/overviews/), following the existing naming convention.

---

## Project conventions

[`docs/conventions.md`](docs/conventions.md) is the single source of truth for every established convention across the **whole plugin** — UI/config architecture today, but equally the home for audio-engine, DSP, serialization, and any other cross-cutting coding conventions as that code gets built. It is not scoped to the Graphics/config system; read it before any nontrivial change anywhere in the codebase, and update it (per "Documentation maintenance" above) whenever a new convention is settled, regardless of which part of the plugin it comes from.

[`docs/plugin-vision.md`](docs/plugin-vision.md) is the broader architectural vision/roadmap (signal chain, oscillator types, modulation systems, open questions) — it's where a decision *becomes* a convention. Once a rule from it is actually binding on code being written now (not just planned), it belongs in `conventions.md` too, not only in the vision doc.

Project-specific vocabulary (what a "key" means here, what "co-located" means for `StateColorType` sharing, etc.) lives in [`docs/glossary.md`](docs/glossary.md).

---

## Tools & environment

### IDE — CLion

CLion 2026.1 (JetBrains). Project settings live in [`.idea/`](.idea/) (CMake profile, code inspections, workspace state). Clangd formatting is disabled; CLion uses its own formatter driven by [`.editorconfig`](.editorconfig).

- **Indentation:** 4 spaces, no tabs (enforced by `.editorconfig` for `*.h` and `*.cpp`).

### Build system — CMake

CMake 3.22+, targeting Visual Studio 17 2022 / MSVC. Two build directories exist:

- `cmake-build-debug/` — CLion's default debug build dir.
- `cmake-build-debug-visual-studio/` — used by the debug launch script.

Both are currently configured with the Visual Studio 17 2022 generator (confirmed via each dir's
`CMakeCache.txt` `CMAKE_GENERATOR` entry, 2026-07-05) — a multi-config generator, not Ninja. This
matters for two things: (1) it never produces `compile_commands.json` (VS ignores
`CMAKE_EXPORT_COMPILE_COMMANDS`; only Ninja/Makefile generators honor it), so
`check_warnings.py`'s "prefer `cmake-build-debug/compile_commands.json`" fast path never actually
triggers today — flagged as a latent inefficiency, not fixed here (see `docs/lessons.md`); (2) any
CMake target relying on a single `RUNTIME_OUTPUT_DIRECTORY` (no per-config override) gets a
`/$<CONFIG>/` subfolder appended automatically for these dirs — see `docs/lessons.md` for the
concrete case this caused (`Addictive_Tests`'s output path).

Key CMake behaviours to know:
- **Source discovery is automatic.** Any `.cpp` or `.h` dropped anywhere under `src/` is picked up by `file(GLOB_RECURSE ...)` on the next CMake configure — no manual file listing.
- **Binary resources are automatic.** Any `.otf` or `.json` placed under `res/` is compiled into `BinaryData` by `juce_add_binary_data` and accessible as `BinaryData::FileName_ext`.
- `src/` is the single include root. Every `#include` path is relative to it (e.g. `"Graphics/Components/ButtonComponent.h"`), using forward slashes.

### JUCE

JUCE 8 is included as a git submodule pinned at `lib/JUCE` (upstream: `juce-framework/JUCE`). It is added to the build via `add_subdirectory(lib/JUCE)` in `CMakeLists.txt`. Every source file that needs JUCE uses a single include: `#include <JuceHeader.h>`.

To update JUCE: `git submodule update --remote lib/JUCE`, then rebuild.

**JUCE documentation — use the pinned submodule itself as the primary reference, not training memory.** The exact JUCE version this project builds against is already vendored locally, so it's more reliable than recalling API details from general training knowledge (which can lag or blend across JUCE versions):
- **API reference**: every class/method in `lib/JUCE/modules/**/*.h` carries a Doxygen `/** */` block — read or grep the actual header before asserting how a JUCE class behaves, especially for anything non-obvious (threading rules, ownership, callback timing). This is the same source `docs.juce.com` is generated from, guaranteed version-matched since it's the literal pinned commit.
- **Narrative/topic guides**: `lib/JUCE/docs/*.md` (e.g. `Accessibility.md`, `CMake API.md`, `JUCE Module Format.md`, `ARA.md`) cover cross-cutting topics the per-class headers don't.
- **Real usage patterns**: `lib/JUCE/examples/` (Audio, GUI, DSP, Plugins, Utilities) are JUCE's own reference implementations — useful for "what's the idiomatic way to do X" questions.
- **Full offline HTML API docs** can be generated locally via `lib/JUCE/docs/doxygen/Doxyfile` (requires Doxygen installed) if ever wanted for browsing outside an editor — not generated automatically; ask before running it, same as any other build-adjacent tool.
- Fall back to `docs.juce.com`/the JUCE forum (via WebFetch/WebSearch) only for things the vendored copy genuinely doesn't cover — e.g. cross-version migration notes or community-reported edge cases.

### Git

- Single remote: `origin`.
- Active branch: `master` (daily work). `main` is the clean/reviewed branch.
- `lib/JUCE` is a git submodule (declared in `.gitmodules`). Always run `git submodule update --init` after a fresh clone.
- `VST_SDK/` contains the VST3 SDK headers; it is not a submodule and is tracked directly.
- Build output directories (`cmake-build-*/`, `VST Build/`, `VST3 Release/`) are in `.gitignore`.

### Scripts — [`scripts/`](scripts/)

All scripts are Python 3 (`.py`) and live in [`scripts/`](scripts/). Run with `python scripts/<name>.py` from the project root, or invoke via CLion External Tools.

| Script | Purpose |
|---|---|
| [`new_file.py`](scripts/new_file.py) | Interactive wizard that creates a new `.h`/`.cpp` pair from project-standard templates and stages them in git. Accepts `--name`, `--type` (`component` / `cpp` / `header`), `--dest`. |
| [`manage_lessons.py`](scripts/manage_lessons.py) | Add, list, filter, and search entries in `docs/lessons.md`. Accepts `--action` (`add` / `list` / `search`), `--tags`, `--files`, `--desc`, `--query`. |
| [`launch_host_debug.py`](scripts/launch_host_debug.py) | Builds `Addictive_VST3` (Debug) and opens JUCE AudioPluginHost with the plugin loaded for live testing. |
| [`launch_standalone_debug.py`](scripts/launch_standalone_debug.py) | Builds `Addictive_Standalone` (Debug) and launches the standalone exe directly. |
| [`build_release_vst3.py`](scripts/build_release_vst3.py) | Runs a Release CMake build of `Addictive_VST3` and reports the output path. |
| [`run_pluginval.py`](scripts/run_pluginval.py) | Builds `Addictive_VST3` (Release, reusing `build_release_vst3.py`) and runs Tracktion's `pluginval` (strictness level 5) against it. Requires `pluginval` on PATH — not bundled with this project; see [pluginval releases](https://github.com/Tracktion/pluginval/releases). |
| [`build_debug_tests.py`](scripts/build_debug_tests.py) | Shared helper (not run directly): builds `Addictive_Tests` (Debug, own dedicated build dir, always reconfigured — see `docs/lessons.md`) and locates its exe. Imported by `run_unit_tests.py`/`run_screenshot_tests.py`/`run_null_tests.py`. |
| [`run_unit_tests.py`](scripts/run_unit_tests.py) | Runs `Addictive_Tests`' `unittest` subcommand — the `juce::UnitTest` suites under `src/Tests/UnitTests/`. Accepts `--filter <name>`, which matches a suite's exact `juce::UnitTest` name (not its category). |
| [`run_screenshot_tests.py`](scripts/run_screenshot_tests.py) | Runs `Addictive_Tests`' `screenshot` subcommand — headless idle-state UI regression against baselines in `tests/screenshots/`. Accepts `--key <name>`, `--details`, `--approve <name>`. |
| [`run_null_tests.py`](scripts/run_null_tests.py) | Runs `Addictive_Tests`' `nulltest` subcommand — headless audio rendering regression against baselines in `tests/audio/baselines/`. Accepts a test-case JSON path, `--index <n>`, `--details`, `--approve <n>`, `--write-default-preset <path>` (fixture-authoring helper). |
| [`check_warnings.py`](scripts/check_warnings.py) | Runs `clang-tidy` on C++ files changed since `main`, then calls `claude --print` to judge each warning and write a dated fix plan to `docs/clang-tidy-check/`. Accepts `--since <ref>` (default: `main`). |
| [`check_doc_links.py`](scripts/check_doc_links.py) | Resolves every `](target)` under `docs/` against the filesystem — missing targets, case-mismatches (invisible on Windows, broken on GitHub), raw spaces, and non-root-relative paths. Needs no build and no git, so it runs instantly; exits 1 on findings. Accepts `--details`, `--list`. Fenced code blocks and inline code spans are skipped; put `check-doc-links-ignore` in a comment to silence a live one-off. **Run it after any `src/` move** — that is the case it exists for. |
| [`check_comments.py`](scripts/check_comments.py) | Checks `src/` against `docs/conventions.md`'s "Code comments" section — coverage gaps, empty stubs, `/*` where `/**` is required, banned doc-path citations, `@param` placement and names, trailing-comment placement. Needs no build, no clang-tidy and no `claude` CLI, so it runs instantly; exits 1 on findings. Accepts `--since <ref>`, `--check <names>`, `--details`, `--list`. Put `check-comments-ignore` in a comment to silence a deliberate exception. **Mechanical half only** — see "Code comments — the judgment half" above. `src/` has been at **0 findings since 2026-07-26**, so treat a non-zero result as a regression to fix, not as a backlog. It has three known blind spots even within its mechanical half (a `//` run counts as method coverage; namespace-scope declarations and file-header banners are unchecked) — listed in `docs/conventions.md` → "Code comments" → "Enforcement". |

---

### Dependencies

All tools required to build, run, or maintain this project.

| Tool | Version | Required for | How to get |
|---|---|---|---|
| Python 3 | 3.x | All scripts | [python.org](https://www.python.org/downloads/) |
| CMake | 3.22+ | Build | [cmake.org](https://cmake.org/download/) or bundled with CLion |
| Visual Studio / MSVC | 2022 (v17) | Build | Visual Studio installer |
| Ninja | any | `check_warnings.py` (cmake-build-clang-tidy) | Bundled with CLion at `C:\Program Files\JetBrains\CLion*\bin\ninja\win\x64\` |
| JUCE 8 | pinned submodule | Build | `git submodule update --init` |
| VST3 SDK | tracked in `VST_SDK/` | Build | Already in repo |
| clang-tidy | any | `check_warnings.py` | Bundled with CLion at `C:\Program Files\JetBrains\CLion*\bin\clang\win\x64\bin\`; or install [LLVM](https://llvm.org/releases/) |
| pluginval | any | `run_pluginval.py` | Not bundled. Download the prebuilt binary from [pluginval releases](https://github.com/Tracktion/pluginval/releases) and add its folder to PATH. |
| claude CLI | latest | `check_warnings.py` | Standalone CLI (not the Desktop bundle). PowerShell: `irm https://claude.ai/install.ps1 \| iex` — installs to `~/.local/bin/claude.exe` and adds it to PATH; auto-updates. |

**Note on clang-tidy:** `check_warnings.py` prefers `cmake-build-debug/compile_commands.json` (your existing CLion Ninja+MSVC build). If that doesn't exist, it auto-configures `cmake-build-clang-tidy/` using Ninja + MSVC via `vcvarsall.bat`. MinGW is not used — JUCE 8 explicitly blocks it on Windows (`#error "MinGW is not supported"`). If clang-tidy produces "unknown argument" errors for MSVC-specific flags, uncomment the `--extra-arg=--driver-mode=cl` line in `check_warnings.py`.

---

## Project structure

The project structure is documented in [`docs/structure.md`](docs/structure.md) as an annotated ASCII tree. Whenever you add, move, rename, or delete a file or folder, update that file to match. Also maintain documentation based on changes in the project.

---

## Docs folder layout

```
docs/
  overviews/       # Codebase snapshots and code review reports — updated after major sprints
  plans/          # Implementation plans from planning sessions — one file per session
```

- Plans → `docs/plans/YYYY-MM-DD_short-name.md`
- Overviews / reviews → `docs/overviews/YYYY-MM-DD_description.md`

Lifecycle rules for both (which plan is "active," the 1–2 cap, and the manual, developer-driven
handling of both finished plans and stale overviews) are covered in "Planning sessions" above — this
section is just the naming/location convention.
