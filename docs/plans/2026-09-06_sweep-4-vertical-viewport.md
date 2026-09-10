# Sweep plan 4 — `ViewportVerticalComponent`

> ✅ **FINISHED 2026-09-10.**
> This is plan **4 of a sequenced set of nine** cut from the 2026-09-06 testing sweep. The order is
> fixed: **1 phase engine → 2 locked slot → 3 empty slot → 4 vertical viewport → 5 editor layout →
> 6 insert face → 7 presentation → 8 parameter scopes → 9 testing dial-back.**
> Plans 1, 2 and 3 are finished.

This plan builds the component; **plan 5 wires it into the editor.** They are split because this one
is a widget with its own config, its own screenshot entry and its own suite, and that is a sensible
commit on its own — where the editor's layout rework is a different kind of change entirely.

Settled in
[`docs/overviews/2026-09-06_testing-sweep-triage.md`](docs/overviews/2026-09-06_testing-sweep-triage.md)
§3 (D9b/c): the tab area becomes vertically scrollable so the generator never has to render below its
223 px floor. Only the generate tab gets a viewport.

---

## Status

**Last completed:** Chapter 4 — the plan is finished.
**Next:** nothing; plan 5 is the next in the set.
**Drift/blockers:** `new_file.py --type component` would have scaffolded a second config over
Chapter 2's, so the pair came from `--type cpp` instead; `layOutContent` sizes the content in two
steps because the vertical bar's presence decides the visible width; the scroll amount reaches
`setSingleStepSizes` divided by JUCE's own 14× wheel factor.

---

## Files to be touched

| File | What happens to it |
|---|---|
| `src/Graphics/Configs/Components/ViewportVerticalConfig.h` | **New** |
| `src/Graphics/Components/Viewport/ViewportVerticalComponent.h` / `.cpp` | **New** |
| `src/Graphics/Configs/ConfigKeys.h` | New `ViewportVerticalType` enum with one entry |
| `src/Graphics/Configs/ConfigFactory.h` / `.cpp` | Getter, setter, map, registration |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | Round-trip case for the new config |
| `src/Tests/UnitTests/ViewportVerticalTests.cpp` | **New** |
| `src/Tests/ScreenshotTestRunner.cpp` | New entry |
| `docs/structure.md` | Three new files |
| `docs/human-documentation/src/Graphics/Components/Viewport/ViewportVerticalComponent.md` | **New** |
| `docs/human-documentation/src/Graphics/Configs/Components/ViewportVerticalConfig.md` | **New** |

Create the source pair with `python scripts/new_file.py --name ViewportVerticalComponent --type component --dest src/Graphics/Components/Viewport`, so it starts from the project template and is staged in git. CMake globs `src/`, so no build file changes.

---

## Chapter 1 — What this component is, and what it deliberately is not

`ViewportHorizontalComponent` exists for one reason: it remaps a **vertical** wheel gesture into
**horizontal** travel, because a user reaching for the wheel over a horizontal strip expects to
travel along it. A vertical viewport needs no such remapping — `juce::Viewport` already scrolls
vertically from a vertical wheel.

So this class is thinner than its sibling, and the thing worth stating in its doc is why it exists at
all rather than the editor just using a bare `juce::Viewport`: it participates in the **box model**.
`BaseViewportComponent` derives `LayoutParticipant`, which is what gives a viewport a config-driven
fixed size, margin and padding, and what lets `layoutRow()` place it. A bare `juce::Viewport` has
none of that and could not be laid out beside anything.

**It uses `juce::Viewport`'s own scrollbar**, exactly as the horizontal one does. There is no custom
scrollbar to build. `ScrollBarHorizontalComponent` is **not** a viewport scrollbar and must not be
taken as a model here — it is a standalone bar for the AHDSR graph's zoomable time axis, which has no
child component to scroll, which is why it takes start/visible/extent numbers directly and owns no
state. Say this in the class doc; the name similarity is otherwise a trap.

**The scroll amount is still a config field**, even though the wheel needs no remapping, because
`juce::Viewport`'s default single-step is not this plugin's to inherit silently. One number, authored
beside the horizontal viewport's, is what keeps the two feeling like one interface.

---

## Chapter 2 — `ViewportVerticalConfig`

Mirrors `ViewportHorizontalConfig` field for field. Same shape deliberately: two configs that differ
only in the axis they describe should not also differ in how they are written.

```cpp
//==============================================================================
/**
    Style/behaviour data for a ViewportVerticalComponent.

    The viewport has no colour styling of its own -- scroll feel and the per-axis fixed size are all
    it carries. Field-for-field identical to ViewportHorizontalConfig, deliberately: two configs that
    differ only in an axis should not also differ in shape.
*/
class ViewportVerticalConfig
{
public:
    /**
        @param scrollAmount Pixels travelled per unit of mouse-wheel movement.
        @param fixedWidth   Pixel width the viewport keeps on that axis, or std::nullopt if that axis flexes.
        @param fixedHeight  Pixel height, same rule as fixedWidth.
        @param marginKey    Key for the viewport's margin -- the band outside its border, which its
                            parent's layout leaves empty around it -- or std::nullopt for none.
        @param paddingKey   Key for the viewport's padding -- the band inside its border that its own
                            contents are inset by -- or std::nullopt for none.
    */
    explicit ViewportVerticalConfig(float scrollAmount,
                                    std::optional<int> fixedWidth = std::nullopt,
                                    std::optional<int> fixedHeight = std::nullopt,
                                    std::optional<ConfigKeys::EdgeType> marginKey = std::nullopt,
                                    std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)
        : scrollAmount(scrollAmount), fixedWidth(fixedWidth), fixedHeight(fixedHeight),
          marginKey(marginKey), paddingKey(paddingKey)
    {
    }

    [[nodiscard]] float getScrollAmount()             const { return scrollAmount; }
    [[nodiscard]] std::optional<int> getFixedWidth()  const { return fixedWidth; }
    [[nodiscard]] std::optional<int> getFixedHeight() const { return fixedHeight; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const { return marginKey; }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const { return paddingKey; }

    /**
        Field-by-field equality, so a whole config can be compared in one expression.

        Exists for the round-trip tests: comparing getter by getter meant naming every field, and a
        field added later than the assertion was written went unchecked.
    */
    bool operator==(const ViewportVerticalConfig&) const = default;

private:
    float scrollAmount;
    std::optional<int> fixedWidth;
    std::optional<int> fixedHeight;
    std::optional<ConfigKeys::EdgeType> marginKey;
    std::optional<ConfigKeys::EdgeType> paddingKey;
};
```

- [x] Write the file.
- [x] Add to `ConfigKeys.h`, beside `ViewportHorizontalType`:
      ```cpp
      enum ViewportVerticalType
      {
          TabAreaViewportVertical,    // The vertical viewport wrapping the generate tab's panel
      };
      ```
- [x] Add to `ConfigFactory.h`: the include, `getViewportVerticalConfig()`,
      `setViewportVerticalConfig()`, and
      `std::map<ConfigKeys::ViewportVerticalType, ViewportVerticalConfig> viewportVerticalConfigs;`
      — matching the horizontal one's placement in all four lists.
- [x] Register it in `ConfigFactory.cpp` beside the horizontal entry:
      ```cpp
      // The same 150 the harmonic editor's horizontal viewport uses. One number for both axes is
      // what makes a wheel gesture feel the same wherever it lands.
      viewportVerticalConfigs.emplace(TabAreaViewportVertical,
          ViewportVerticalConfig(150.0f));
      ```
- [x] Add the round-trip case to `src/Tests/UnitTests/ConfigFactoryTests.cpp`, copying the
      `ViewportHorizontalConfig` case at ≈ L340.
- [x] Run `python scripts/run_unit_tests.py --filter "ConfigFactory"`.
- [x] Commit.

---

## Chapter 3 — `ViewportVerticalComponent`

### Interface, complete

```cpp
//==============================================================================
/**
    A scrolling container that scrolls vertically, participating in the box model.

    Thinner than ViewportHorizontalComponent on purpose. That class exists to REMAP a vertical wheel
    gesture into horizontal travel, because a user reaching for the wheel over a horizontal strip
    expects to travel along it. Nothing needs remapping here -- juce::Viewport already scrolls
    vertically from a vertical wheel -- so this class overrides no mouse handling at all.

    **Then why does it exist, rather than a bare juce::Viewport?** The box model.
    BaseViewportComponent derives LayoutParticipant, which is what gives a viewport a config-driven
    fixed size, margin and padding, and what lets layoutRow() place it beside anything else. A bare
    juce::Viewport has none of that.

    **It uses juce::Viewport's own scrollbar.** ScrollBarHorizontalComponent is NOT a model for a
    vertical sibling and must not be read as one: it is a standalone bar for the AHDSR graph's
    zoomable time axis, which has no child component to scroll, which is why it takes start, visible
    and extent as numbers and owns no state about what it scrolls. Nothing in this plugin has ever
    styled a viewport's scrollbar, and this class does not start.

    It carries no styling of its own -- whatever it views paints itself. Does not set a viewed
    component; the owner does that.
*/
class ViewportVerticalComponent  : public BaseViewportComponent
{
public:
    /**
        Resolves `key`'s config and shows only the vertical scrollbar.

        Holds the config by reference for this object's lifetime. Throws if `key` was never
        registered.

        The horizontal bar is switched OFF rather than left to juce::Viewport's default of both:
        content narrower than the viewport would otherwise reserve a horizontal bar's height for a
        bar it never needs, and content wider than it should be clipped rather than scrolled
        sideways -- a tab area that could drift horizontally would hide the controls at its edges.
    */
    explicit ViewportVerticalComponent(ConfigKeys::ViewportVerticalType key);

    /**
        Sets the viewed component's width to this viewport's own, and its height to the larger of
        this viewport's height and `minimumContentHeight`.

        The one behaviour this class adds, and the reason it is not a bare juce::Viewport with a
        setViewedComponent() call. It expresses "fill the space, but never render below the floor --
        scroll instead", which is the rule the editor's tab area needs and which juce::Viewport has
        no notion of.

        Call it from the owner's resized(), after this viewport has been given its own bounds. No-op
        when nothing is being viewed.

        @param minimumContentHeight the shortest the viewed component may be laid out at. Below this,
                                    the viewport scrolls rather than compressing its content.
    */
    void layOutContent(int minimumContentHeight);

    /**
        The height the viewed component would be given for a viewport of `viewportHeight`.

        Pure and static so the rule can be asserted across a sweep of heights without a component or
        a viewed child -- the same split EffectsStripComponent::slotBoundsIn() makes, and for the
        same reason: a rule sampled at whatever height a test happened to pick is a rule half tested.

        @param viewportHeight       this viewport's own height.
        @param minimumContentHeight the floor below which the content does not compress.
    */
    [[nodiscard]] static int contentHeightFor(int viewportHeight, int minimumContentHeight) noexcept;

    /**
        This widget's fixed size per axis, forwarded straight from its config.

        The config's two per-axis optionals are the single source of truth; there is deliberately no
        isResizable() field of its own for them to disagree with.
    */
    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /** This viewport's margin and padding keys, forwarded straight from its config. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    const ViewportVerticalConfig& config;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ViewportVerticalComponent)
};
```

**No `mouseWheelMove()` override**, and that absence is deliberate enough to state in the class doc:
the horizontal sibling has one only because it remaps an axis.

**Internal data structure: none.** The class holds a config reference and nothing else. `juce::Viewport`
owns the scroll position, the clipping and the bar; duplicating any of that here would be a second
copy of state that can disagree — the same reasoning `ScrollBarHorizontalComponent` records for
owning no state about what it scrolls.

Implementation of the two non-trivial members:

```cpp
int ViewportVerticalComponent::contentHeightFor(const int viewportHeight,
                                                const int minimumContentHeight) noexcept
{
    // jmax, not a branch on "does it fit": at exactly the floor the two are equal and either answer
    // is the same, and expressing it as a maximum makes it obvious that content never compresses.
    return juce::jmax(viewportHeight, minimumContentHeight);
}

void ViewportVerticalComponent::layOutContent(const int minimumContentHeight)
{
    auto* content = getViewedComponent();

    if (content == nullptr)
        return;

    // getMaximumVisibleWidth() rather than getWidth(): once the vertical bar is showing it takes
    // width out of the visible area, and sizing the content to the viewport's full width would put
    // its right edge under the bar.
    content->setSize(getMaximumVisibleWidth(),
                     contentHeightFor(getMaximumVisibleHeight(), minimumContentHeight));
}
```

### Steps

- [x] **Test first.** New suite `src/Tests/UnitTests/ViewportVerticalTests.cpp`:
    - [x] `content fills the viewport when there is room` — `contentHeightFor(400, 223) == 400`.
    - [x] `content stops at the floor` — `contentHeightFor(100, 223) == 223`.
    - [x] `the floor is inclusive` — `contentHeightFor(223, 223) == 223`.
    - [x] `swept across heights, content is never below the floor and never below the viewport` —
          a loop from 0 to 1000, asserting both properties at every height. The sweep is what catches
          an off-by-one at the boundary that two hand-picked cases miss.
    - [x] `layOutContent does nothing without a viewed component` — no crash, no side effect.
    - [x] `the viewed component is sized to the visible width` — pose a viewport with a child taller
          than itself so the bar shows, and assert the child's width excludes the bar. This is the
          case that fails if `getWidth()` is used instead of `getMaximumVisibleWidth()`.
    - [x] `only the vertical scrollbar is shown` — `isHorizontalScrollBarShown()` is false with wide
          content.
- [x] Watch them fail.
- [x] Create the source pair via `scripts/new_file.py` and implement.
- [x] Add a screenshot entry beside the horizontal one (≈ L609 in `ScreenshotTestRunner.cpp`):
      ```cpp
      entries.push_back({ "ViewportVerticalComponent", "TabAreaViewportVertical", 150, 300,
          []() -> std::unique_ptr<juce::Component>
          { return std::make_unique<ViewportVerticalComponent>(ConfigKeys::TabAreaViewportVertical); } });
      ```
      An empty viewport renders as nothing, exactly as the horizontal entry does; the entry exists so
      that a later styling change to the scrollbar has a baseline to move.
- [x] Run `python scripts/run_unit_tests.py` and `python scripts/run_screenshot_tests.py --details`,
      approving the one new entry.
- [x] Commit.

---

## Chapter 4 — Documentation

- [x] Update `docs/structure.md` for the three new files. This is required by the "Project structure"
      rule and is the step most often forgotten when a plan adds files.
- [x] Write `docs/human-documentation/src/Graphics/Components/Viewport/ViewportVerticalComponent.md`
      and `.../Configs/Components/ViewportVerticalConfig.md`, following
      `docs/human-documentation/_process.md`'s current template. The reasoning to capture: why this
      exists rather than a bare `juce::Viewport` (the box model), why it is thinner than its
      horizontal sibling (no axis remap), why `ScrollBarHorizontalComponent` is not its model, and
      why the content-height rule is a pure static.
- [x] Run `python scripts/check_doc_links.py` — the two new docs must resolve, and adding files under
      `human-documentation/` is exactly the case that script exists for.
- [x] Run `python scripts/check_comments.py`; must report 0.
- [x] Commit.

---

## Conventions that apply

- **`docs/conventions.md` → Code comments**, three surfaces.
- **`src/` is the single include root**; all includes are relative to it with forward slashes.
- **A new `.h`/`.cpp` pair goes through `scripts/new_file.py`**, which applies the project templates
  and stages both.
- **A new file means `docs/structure.md` and a mirrored doc, in the same session.**
- **Pure statics for rules**, so they can be swept rather than sampled.
- **Config fields are the single source of truth for fixed size**; no component re-declares
  `isResizable()`.

---

## Known issues

*(Append anything found while implementing.)*
