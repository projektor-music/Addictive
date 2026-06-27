# Header / Panel Separation + ConfigFactory

_Planned: 2026-06-27_

---

## Goal

Extract the header drawing logic and buttons out of `PanelComponent` into a standalone `HeaderComponent`, introduce typed config objects for both, and build a `ConfigFactory` singleton that owns all config instances so that shared style settings live in exactly one place and can be refreshed on a skin change.

---

## Current State

- `PanelComponent` — monolithic: draws its own header, owns close/minimize `ButtonComponent`s, handles `mouseUp` to detect which button was clicked, calls `close()` / `minimize()` on itself.
- `HeaderComponent` — skeleton. Paint body copy-pasted from PanelComponent but references ~10 undefined member variables. Does not compile on its own yet.
- `HeaderConfig` — fields correct, but `hasClose` is missing from the constructor initialiser list (bug), and all fields are private with no getters.
- `PanelConfig` — skeleton. Wrong include paths (backslash, typo `ColorMananger`, non-existent directory `Graphics\Managers\`). Constructor body is empty; fields aren't stored.
- `ConfigFactory` — empty skeleton.
- `OvertoneComponent` — constructed with the same parameter list as `PanelComponent` plus `ParameterRegistry&`, so it almost certainly extends `PanelComponent`. Will need updating in lockstep.
- `PluginEditor` — constructs 7 PanelComponents inline with 15+ arguments each. The tab panels (generate/mix/effect/matrix/settings) are identical except for header text.

---

## Bugs to fix first (blocks compilation)

| File | Problem |
|---|---|
| `HeaderConfig.cpp` | `hasClose` missing from constructor initialiser list |
| `PanelConfig.h` | `#include "Graphics\Managers\ColorMananger.h"` — wrong path, wrong directory, wrong spelling. Remove it (`ColorManager` comes in transitively via `HeaderConfig`) |
| `PanelConfig.cpp` | Constructor body is empty — fields are never stored |
| `HeaderComponent.cpp` | Paint body references ~10 variables (`italic`, `headerHeight`, `lowerOffset`, etc.) that don't exist as members yet |

---

## Q1 — How HeaderComponent and PanelComponent connect

**Data flow (construction):** `PanelComponent` owns a `std::unique_ptr<HeaderComponent>` as a child component. It passes the config and the panel's title string to the header at construction time.

**Event flow (close / minimize):** `HeaderComponent` exposes two `std::function<void()>` callbacks, matching the pattern already used by `ButtonComponent::onClick`. `PanelComponent` wires them in its constructor body:

```cpp
// HeaderComponent.h
std::function<void()> onClose;
std::function<void()> onMinimize;

// PanelComponent constructor body
headerComp = std::make_unique<HeaderComponent>(config.getHeaderConfig(), title,
                                               config.isFloating(), config.hasOutline());
addAndMakeVisible(headerComp.get());
headerComp->onClose    = [this]() { close(); };
headerComp->onMinimize = [this]() { minimize(); };
```

`HeaderComponent` fires `onClose`/`onMinimize` from its own `mouseUp`. `PanelComponent` no longer owns or knows about the individual buttons — that is `HeaderComponent`'s private concern.

**Layout:** `PanelComponent::resized()` sets the header's bounds to a top strip; `HeaderComponent::resized()` positions its own buttons internally.

---

## Q2 — Config abstraction level

**Keep two tiers (HeaderConfig + PanelConfig) — no additional shared-style layer.**

The five tab panels (generate/mix/effect/matrix/settings) share the same visual style. The right place to eliminate that duplication is the **ConfigFactory** — it holds one `PanelConfig` instance for "tab panel" and all five panels reference the same object. Adding a third shared-style struct would just move the duplication one level up without removing it.

- `HeaderConfig` — everything the header draws (colours, hasClose, hasMinimize, italic, textHeight, textOffset).
- `PanelConfig` — everything the panel body draws (colours, isFloating, hasHeader, hasOutline) plus an embedded `HeaderConfig`.

---

## Q3 — ConfigFactory design

Singleton matching `ColorManager`/`FontManager`. Owns all config instances, hands out `const` references. On skin reload, call `initialize()` to rebuild, then call `repaint()` on each live component.

```cpp
class ConfigFactory {
public:
    static ConfigFactory& getInstance();
    void initialize();  // call after ColorManager is populated; call again on skin change

    enum class Panel  { Main, Tab, Modulator };
    enum class Header { Tab, Floating };

    const PanelConfig&  getPanel (Panel  id) const;
    const HeaderConfig& getHeader(Header id) const;

private:
    ConfigFactory() = default;
    std::map<Panel,  PanelConfig>  panels;
    std::map<Header, HeaderConfig> headers;
};
```

---

## Step-by-step implementation

### Step 1 — Fix HeaderConfig

Make all fields **private and non-`const`**, add public getters, fix the missing `hasClose` in the initialiser list.

```cpp
class HeaderConfig
{
public:
    HeaderConfig(ColorManager::Type header, ColorManager::Type outlineMain,
                 ColorManager::Type outlineAccent, bool hasClose, bool hasMinimize,
                 bool italic, int textHeight, int textOffset);
    ~HeaderConfig();

    [[nodiscard]] ColorManager::Type getHeader()        const { return header; }
    [[nodiscard]] ColorManager::Type getOutlineMain()   const { return outlineMain; }
    [[nodiscard]] ColorManager::Type getOutlineAccent() const { return outlineAccent; }
    [[nodiscard]] bool getHasClose()    const { return hasClose; }
    [[nodiscard]] bool getHasMinimize() const { return hasMinimize; }
    [[nodiscard]] bool getItalic()      const { return italic; }
    [[nodiscard]] int  getTextHeight()  const { return textHeight; }
    [[nodiscard]] int  getTextOffset()  const { return textOffset; }

private:
    ColorManager::Type header, outlineMain, outlineAccent;
    bool hasClose, hasMinimize, italic;
    int textHeight, textOffset;
};
```

**Why non-`const` fields?** `ConfigFactory` stores configs in `std::map<Panel, PanelConfig>`. `std::map::insert_or_assign` requires the value type to be copy-assignable. Any `const` member deletes the copy-assignment operator and breaks the map. Non-`const` private fields keep the compiler-generated copy-assignment operator while still hiding writes behind the class interface.

**Why [[nodiscard]]?** This tells the compiler to check if the return value is discarded & issues a warning. Getters make no sense to call if you don't store the return value. Should be added to all functions without side effects. 

**Write path — how configs get their data:**

1. **Construction / full skin reload:** `ConfigFactory::initialize()` constructs a fresh `HeaderConfig` via its constructor and calls `insert_or_assign`, which either inserts it (first call) or overwrites the existing map entry (subsequent skin reload). Components holding `const HeaderConfig&` references see the new values on the next `repaint()`.

2. **Partial update (optional, future use):** Add setters and call them from inside `ConfigFactory` before triggering repaint. Not needed yet — add only when a concrete need arises:
   ```cpp
   void setHeader(ColorManager::Type value)      { header = value; }
   void setOutlineMain(ColorManager::Type value) { outlineMain = value; }
   // etc.
   ```
   `ConfigFactory::getHeader()` returns `const HeaderConfig&`, so setters can only be called from inside the factory (which holds the map non-const) or via a separate non-const accessor added to the factory.

**`HeaderConfig.cpp`** — fix the initialiser list to include `hasClose`:
```cpp
HeaderConfig::HeaderConfig(ColorManager::Type header, ColorManager::Type outlineMain,
    ColorManager::Type outlineAccent, bool hasClose, bool hasMinimize,
    bool italic, int textHeight, int textOffset)
    : header(header), outlineMain(outlineMain), outlineAccent(outlineAccent),
      hasClose(hasClose), hasMinimize(hasMinimize), italic(italic),
      textHeight(textHeight), textOffset(textOffset)
{}
```

---

### Step 2 — Fix PanelConfig

Same pattern as Step 1: private non-`const` fields, public getters, fix includes, implement the constructor body.

- Fix include: `"Graphics/Configs/HeaderConfig.h"` (forward slash, correct directory).
- Remove `"Graphics\Managers\ColorMananger.h"` — `ColorManager` comes in transitively via `HeaderConfig.h`.

```cpp
class PanelConfig
{
public:
    PanelConfig(const HeaderConfig& headerConfig, bool isFloating, bool hasHeader,
                bool hasOutline, ColorManager::Type background, ColorManager::Type outlineMain,
                ColorManager::Type outlineAccent, ColorManager::Type selected,
                ColorManager::Type backgroundHover);
    ~PanelConfig();

    [[nodiscard]] const HeaderConfig& getHeaderConfig()   const { return headerConfig; }
    [[nodiscard]] bool isFloating()   const { return floating; }
    [[nodiscard]] bool hasHeader()    const { return header; }
    [[nodiscard]] bool hasOutline()   const { return outline; }
    [[nodiscard]] ColorManager::Type getBackground()      const { return background; }
    [[nodiscard]] ColorManager::Type getOutlineMain()     const { return outlineMain; }
    [[nodiscard]] ColorManager::Type getOutlineAccent()   const { return outlineAccent; }
    [[nodiscard]] ColorManager::Type getSelected()        const { return selected; }
    [[nodiscard]] ColorManager::Type getBackgroundHover() const { return backgroundHover; }

private:
    HeaderConfig headerConfig;
    bool floating, header, outline;
    ColorManager::Type background, outlineMain, outlineAccent, selected, backgroundHover;
};
```

> Member names `floating`, `header`, `outline` are used instead of `isFloating`, `hasHeader`, `hasOutline` to avoid collision with the getter method names — C++ does not allow a method and a member to share the same name.

Write path identical to Step 1: factory constructs via constructor, stores via `insert_or_assign`. `PanelComponent` reads through the `const PanelConfig&` it holds.

**`PanelConfig.cpp`** — implement the constructor body:
```cpp
PanelConfig::PanelConfig(const HeaderConfig& headerConfig, bool isFloating, bool hasHeader,
    bool hasOutline, ColorManager::Type background, ColorManager::Type outlineMain,
    ColorManager::Type outlineAccent, ColorManager::Type selected, ColorManager::Type backgroundHover)
    : headerConfig(headerConfig), floating(isFloating), header(hasHeader),
      outline(hasOutline), background(background), outlineMain(outlineMain),
      outlineAccent(outlineAccent), selected(selected), backgroundHover(backgroundHover)
{}
```

---

### Step 3 — Complete HeaderComponent

The paint logic already exists in `HeaderComponent.cpp` — it just needs the member variables that the paint code references.

**`HeaderComponent.h`**
```cpp
#pragma once

#include <JuceHeader.h>
#include <string>
#include <functional>

#include "Graphics/Configs/HeaderConfig.h"
#include "Graphics/Components/ButtonComponent.h"
#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

//==============================================================================
/*
*/

class HeaderComponent : public juce::Component
{
public:
    HeaderComponent(const HeaderConfig& config, const std::string& title,
                    bool isFloating, bool hasOutline);
    ~HeaderComponent() override;

    std::function<void()> onClose;
    std::function<void()> onMinimize;

    int getHeaderHeight() const;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    const HeaderConfig& config;
    std::string title;
    bool isFloating;
    bool hasOutline;

    std::unique_ptr<ButtonComponent> closeButton;
    std::unique_ptr<ButtonComponent> minimizeButton;

    static constexpr int lowerOffset = 3;

    void mouseUp(const juce::MouseEvent& event) override;
    void drawHeaderBars(juce::Graphics& g, int x, int y, int width, int height);
    void drawHeaderBarsFloating(juce::Graphics& g, int x, int width, int height);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HeaderComponent)
};
```

**`HeaderComponent.cpp`** — constructor and helpers:
```cpp
HeaderComponent::HeaderComponent(const HeaderConfig& config, const std::string& title,
                                 bool isFloating, bool hasOutline)
    : config(config), title(title), isFloating(isFloating), hasOutline(hasOutline)
{
    if (config.getHasClose())
    {
        closeButton = std::make_unique<ButtonComponent>(
            config.getHeader(), config.getOutlineMain(), config.getOutlineAccent(),
            config.getOutlineMain(), config.getOutlineAccent(),
            config.getOutlineMain(), config.getOutlineMain(), "X", 2.0f, 4.0f);
        addAndMakeVisible(closeButton.get());
        closeButton->onClick = [this]() { if (onClose) onClose(); };
    }
    if (config.getHasMinimize())
    {
        minimizeButton = std::make_unique<ButtonComponent>(
            config.getHeader(), config.getOutlineMain(), config.getOutlineAccent(),
            config.getOutlineMain(), config.getOutlineAccent(),
            config.getOutlineMain(), config.getOutlineMain(), "-", 2.0f, 4.0f);
        addAndMakeVisible(minimizeButton.get());
        minimizeButton->onClick = [this]() { if (onMinimize) onMinimize(); };
    }
}

int HeaderComponent::getHeaderHeight() const
{
    return config.getTextOffset() + config.getTextHeight() + lowerOffset;
}
```

**`resized()`:**
```cpp
void HeaderComponent::resized()
{
    int sz = getHeaderHeight();
    if (config.getHasClose())
        closeButton->setBounds(getWidth() - sz, 0, sz, sz);
    if (config.getHasMinimize())
        minimizeButton->setBounds(getWidth() - (config.getHasClose() ? sz * 2 : sz), 0, sz, sz);
}
```

**`paint()` variable mapping** — the existing paint body references these names; replace each:

| Old variable | Replace with |
|---|---|
| `italic` | `config.getItalic()` |
| `headerHeight` | `config.getTextOffset() + config.getTextHeight()` |
| `lowerOffset` | `lowerOffset` (static constexpr member) |
| `headerText` | `title` |
| `textOffset` | `config.getTextOffset()` |
| `textHeight` | `config.getTextHeight()` |
| `hasOutline` | `hasOutline` (stored member) |
| `isFloating` | `isFloating` (stored member) |
| `hasMinimize` | `config.getHasMinimize()` |
| `hasClose` | `config.getHasClose()` |
| `header` (colour) | `config.getHeader()` |
| `outlineAccent` | `config.getOutlineAccent()` |
| `width` | `getWidth()` |

---

### Step 4 — Refactor PanelComponent

**Remove:**
- The big 16-argument constructor
- All header-specific members: `hasClose`, `hasMinimize`, `hasOutline`, `italic`, `textHeight`, `textOffset`, `header`, `outlineAccent`, `headerText`, `isFloating`
- `closeButton`, `minimizeButton` unique_ptrs
- `drawHeader()`, `drawHeaderBars()`, `drawHeaderBarsFloating()` methods
- `mouseUp()` (HeaderComponent handles this now)

**Add:**
```cpp
PanelComponent(const std::string& title, const PanelConfig& config);

// members
const PanelConfig& config;
std::unique_ptr<HeaderComponent> headerComp;
```

**New constructor body:**
```cpp
PanelComponent::PanelComponent(const std::string& title, const PanelConfig& config)
    : config(config)
{
    if (config.hasHeader())
    {
        headerComp = std::make_unique<HeaderComponent>(
            config.getHeaderConfig(), title, config.isFloating(), config.hasOutline());
        addAndMakeVisible(headerComp.get());
        headerComp->onClose    = [this]() { close(); };
        headerComp->onMinimize = [this]() { minimize(); };
    }
}
```

**Updated `paint()`:**
```cpp
void PanelComponent::paint(juce::Graphics& g)
{
    g.setOpacity(1);
    g.setColour(ColorManager::getInstance().get(config.getBackground()));
    g.fillRect(getLocalBounds());

    if (config.hasOutline())
    {
        g.setColour(ColorManager::getInstance().get(config.getOutlineMain()));
        g.drawRect(getLocalBounds(), 1);
    }
}
```

**Updated `resized()`:**
```cpp
void PanelComponent::resized()
{
    if (headerComp)
        headerComp->setBounds(0, 0, getWidth(), headerComp->getHeaderHeight());
    updateChildVisibility();
}
```

**Updated `updateChildVisibility()`:**
```cpp
void PanelComponent::updateChildVisibility()
{
    int contentTop = headerComp ? headerComp->getBottom() : 0;
    for (auto* child : getChildren())
    {
        if (child == headerComp.get()) continue;
        bool shouldBeVisible = !minimized && child->getY() >= contentTop;
        child->setVisible(shouldBeVisible);
        child->setInterceptsMouseClicks(shouldBeVisible, shouldBeVisible);
    }
}
```

**Updated `minimize()`:**
```cpp
void PanelComponent::minimize()
{
    int h = headerComp ? headerComp->getHeaderHeight() : 0;
    if (minimized) {
        setSize(getWidth(), oldHeight);
        minimized = false;
    } else {
        oldHeight = getHeight();
        setSize(getWidth(), h);
        minimized = true;
    }
    updateChildVisibility();
}
```

### OvertoneComponent

`OvertoneComponent` extends `PanelComponent` — update its constructor to the same two-argument form:
```cpp
OvertoneComponent(const std::string& title, const PanelConfig& config,
                  ParameterRegistry& registry);

OvertoneComponent::OvertoneComponent(const std::string& title, const PanelConfig& config,
                                     ParameterRegistry& registry)
    : PanelComponent(title, config), registry(registry)
{ ... }
```

---

### Step 5 — Implement ConfigFactory

**`ConfigFactory.h`**
```cpp
#pragma once

#include <map>

#include "Graphics/Configs/HeaderConfig.h"
#include "Graphics/Configs/PanelConfig.h"

//==============================================================================

class ConfigFactory
{
public:
    static ConfigFactory& getInstance();
    ConfigFactory(const ConfigFactory&) = delete;
    ConfigFactory& operator=(const ConfigFactory&) = delete;

    void initialize();

    enum class Panel  { Main, Tab, Modulator };
    enum class Header { Tab, Floating };

    const PanelConfig&  getPanel (Panel  id) const;
    const HeaderConfig& getHeader(Header id) const;

private:
    ConfigFactory() = default;

    std::map<Panel,  PanelConfig>  panels;
    std::map<Header, HeaderConfig> headers;
};
```

**`ConfigFactory.cpp`** — `initialize()` hardcodes the values currently scattered across `PluginEditor.cpp`:
```cpp
void ConfigFactory::initialize()
{
    // ── Headers ──────────────────────────────────────────────────────────────
    headers.insert_or_assign(Header::Tab,
        HeaderConfig(ColorManager::Text_header, ColorManager::Foreground_2,
                     ColorManager::Color_1, false, false, false, 11, 5));

    headers.insert_or_assign(Header::Floating,
        HeaderConfig(ColorManager::Text_header, ColorManager::Foreground_3,
                     ColorManager::Color_1, false, false, false, 11, 5));

    // ── Panels ───────────────────────────────────────────────────────────────
    panels.insert_or_assign(Panel::Main,
        PanelConfig(headers.at(Header::Tab), false, false, true,
                    ColorManager::Background_1, ColorManager::Foreground_1,
                    ColorManager::Color_1, ColorManager::Selected,
                    ColorManager::Background_2));

    panels.insert_or_assign(Panel::Tab,
        PanelConfig(headers.at(Header::Tab), false, true, true,
                    ColorManager::Background_2, ColorManager::Foreground_2,
                    ColorManager::Color_1, ColorManager::Selected,
                    ColorManager::Background_3));

    panels.insert_or_assign(Panel::Modulator,
        PanelConfig(headers.at(Header::Floating), true, true, true,
                    ColorManager::Background_3, ColorManager::Foreground_3,
                    ColorManager::Color_1, ColorManager::Selected,
                    ColorManager::Background_2));
}

const PanelConfig& ConfigFactory::getPanel(Panel id) const  { return panels.at(id); }
const HeaderConfig& ConfigFactory::getHeader(Header id) const { return headers.at(id); }

ConfigFactory& ConfigFactory::getInstance()
{
    static ConfigFactory instance;
    return instance;
}
```

---

### Step 6 — Update PluginEditor

Add include to `PluginEditor.h`:
```cpp
#include "Graphics/Configs/ConfigFactory.h"
```

In `PluginEditor.cpp`, after `ColorManager::getInstance()` is populated:
```cpp
ConfigFactory::getInstance().initialize();
auto& cf = ConfigFactory::getInstance();

mainPanel      = std::make_unique<PanelComponent>("",           cf.getPanel(ConfigFactory::Panel::Main));
generatePanel  = std::make_unique<PanelComponent>("GENERATE",   cf.getPanel(ConfigFactory::Panel::Tab));
mixPanel       = std::make_unique<PanelComponent>("MIX",        cf.getPanel(ConfigFactory::Panel::Tab));
effectPanel    = std::make_unique<PanelComponent>("EFFECT",     cf.getPanel(ConfigFactory::Panel::Tab));
modulatorPanel = std::make_unique<PanelComponent>("MODULATORS", cf.getPanel(ConfigFactory::Panel::Modulator));
matrixPanel    = std::make_unique<PanelComponent>("ASSIGN",     cf.getPanel(ConfigFactory::Panel::Tab));
settingsPanel  = std::make_unique<PanelComponent>("settings",   cf.getPanel(ConfigFactory::Panel::Tab));

testGenerator  = std::make_unique<OvertoneComponent>("GENERATE", cf.getPanel(ConfigFactory::Panel::Tab),
                                                     p.getParameterRegistry());
```

Tab-switching lambdas and layout in `resized()` are unchanged.

---

## Skin reload hook (future)

When a new skin JSON is loaded (`GraphicsImporter::loadFromString`), call:
```cpp
ConfigFactory::getInstance().initialize();
```
Then walk the component tree and call `repaint()` on everything. Components read from their config reference on every paint, so they pick up new values automatically on the next frame.

---

## Files touched

| File | Change |
|---|---|
| `src/Graphics/Configs/HeaderConfig.h/.cpp` | Private non-const fields, getters, bug fix in initialiser list |
| `src/Graphics/Configs/PanelConfig.h/.cpp` | Fix includes; private non-const fields, getters; implement constructor |
| `src/Graphics/Configs/ConfigFactory.h/.cpp` | Implement singleton + initialize() |
| `src/Graphics/Components/HeaderComponent.h/.cpp` | Add all members, callbacks, buttons; fix paint variable references |
| `src/Graphics/Components/PanelComponent.h/.cpp` | Remove header logic; new 2-arg constructor; add headerComp |
| `src/Generators/OvertoneGenerator/OvertoneComponent.h/.cpp` | Update constructor to match PanelComponent |
| `src/PluginEditor.h/.cpp` | Add ConfigFactory include; replace 7 panel constructions |
