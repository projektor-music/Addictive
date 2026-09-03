/*
  ==============================================================================

    MenuListNestingTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Components/Interactive/MenuFolderComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================
/**
    Geometry coverage for the nested menu: where a submenu lands, when it flips, and what closes it.

    Written because nothing else can see any of this. Screenshot baselines are idle-state, and an
    open menu needs a real component hierarchy -- so a pixel diff could not reach a submenu even if
    one were captured. These assert bounds directly instead, which also says *why* something moved
    rather than only that it did.

    Rows are reached through getChildComponent() and driven through their public onClick, which is
    the same surface a real click goes through. Nothing here reaches into private state.

    Not covered: painting, hover states, and keyboard navigation, none of which exist for this
    component yet.
*/
class MenuListNestingTests  : public juce::UnitTest
{
public:
    MenuListNestingTests() : juce::UnitTest("MenuListComponent nesting", "Graphics") {}

    void runTest() override
    {
        const auto key = ConfigKeys::PresetBrowserMenuDropdown;
        const auto& dropdownConfig = ConfigFactory::getInstance().getMenuDropdownConfig(key);
        const int rowHeight = ConfigFactory::getInstance().getMenuItemConfig(dropdownConfig.getItemKey()).getRowHeight();

        // The list reserves its outline on every edge and lays rows inside it, so heights and row
        // positions both carry it. Derived rather than hardcoded, so restyling the outline does not
        // silently invalidate these expectations.
        const int inset = (int) dropdownConfig.getOutlineWidth();

        beginTest("a parentless anchor cannot open a menu");
        {
            // The documented refusal, and the reason an open menu cannot be screenshotted without
            // wrapping the anchor in a parent first.
            juce::Component lonelyAnchor;
            lonelyAnchor.setSize(180, 28);

            MenuListComponent list(dropdownConfig);
            list.setNodes(makeFlatMenu({ "A", "B" }), [](const juce::String&, bool) {});

            expect(! list.showFor(lonelyAnchor, { 0, 28, 180, 40 }));
            expect(! list.isShowing());
        }

        beginTest("preferred height counts every row, folders included");
        {
            MenuListComponent list(dropdownConfig);
            list.setNodes({ leaf("One"), folder("Two", { leaf("Nested") }), leaf("Three") },
                          [](const juce::String&, bool) {});

            expectEquals(list.getPreferredHeight(), rowHeight * 3 + inset * 2);
        }

        beginTest("a folder row opens a submenu beside the list, aligned to that row");
        {
            Fixture f(dropdownConfig, 800, 600);
            f.open({ leaf("One"), folder("Folder", { leaf("Nested") }) });

            auto* submenu = f.clickRowAndFindSubmenu(1);
            expect(submenu != nullptr);

            // Beside, not below: left edge meets the parent's right edge.
            expectEquals(submenu->getX(), f.list.getRight());
            // Top-aligned with its own row, which is the second one -- past the top outline first.
            expectEquals(submenu->getY(), f.list.getY() + inset + rowHeight);
            expectEquals(submenu->getWidth(), f.list.getWidth());
        }

        beginTest("clicking the same folder again closes its submenu");
        {
            Fixture f(dropdownConfig, 800, 600);
            f.open({ folder("Folder", { leaf("Nested") }) });

            expect(f.clickRowAndFindSubmenu(0) != nullptr);
            expect(f.clickRowAndFindSubmenu(0) == nullptr);
        }

        beginTest("a submenu with no room on the right flips to the left of its parent");
        {
            // Anchored hard against the right edge, so the submenu cannot fit beside it.
            Fixture f(dropdownConfig, 800, 600, 800 - 180);
            f.open({ folder("Folder", { leaf("Nested") }) });

            auto* submenu = f.clickRowAndFindSubmenu(0);
            expect(submenu != nullptr);
            expect(submenu->getX() < f.list.getX());
            expectEquals(submenu->getRight(), f.list.getX());
        }

        beginTest("a submenu is always clamped inside the window, even when neither side fits");
        {
            // A window narrower than two lists: the flip cannot help, so the clamp is what keeps the
            // submenu on screen at all. Overlapping its parent is the accepted outcome.
            Fixture f(dropdownConfig, 200, 600);
            f.open({ folder("Folder", { leaf("Nested") }) });

            auto* submenu = f.clickRowAndFindSubmenu(0);
            expect(submenu != nullptr);
            expect(submenu->getX() >= 0);
            expect(submenu->getRight() <= f.top.getWidth());
        }

        beginTest("a leaf reports its keep-open flag, and a plain leaf does not");
        {
            // Nothing in the plugin sets this yet -- the preset menu closes on select -- so this test
            // is the only thing exercising the flag until a repeat-action menu needs it.
            Fixture f(dropdownConfig, 800, 600);

            MenuNode repeatable { "Re-roll", "reroll", {} };
            repeatable.keepOpenOnSelect = true;

            std::vector<std::pair<juce::String, bool>> reported;
            f.list.setNodes({ leaf("Once"), repeatable },
                            [&reported](const juce::String& id, bool keepOpen)
                            { reported.emplace_back(id, keepOpen); });

            clickLeaf(f.list, 0);
            clickLeaf(f.list, 1);

            expectEquals((int) reported.size(), 2);
            expectEquals(reported[0].first, juce::String("Once"));
            expect(! reported[0].second);
            expectEquals(reported[1].first, juce::String("reroll"));
            expect(reported[1].second);
        }

        beginTest("the flag reaches the row itself, not only the callback");
        {
            Fixture f(dropdownConfig, 800, 600);

            MenuNode repeatable { "Re-roll", "reroll", {} };
            repeatable.keepOpenOnSelect = true;
            f.list.setNodes({ leaf("Once"), repeatable }, [](const juce::String&, bool) {});

            auto* plain = dynamic_cast<MenuItemComponent*>(f.list.rowAt(0));
            auto* sticky = dynamic_cast<MenuItemComponent*>(f.list.rowAt(1));

            expect(plain != nullptr && ! plain->shouldKeepOpenOnSelect());
            expect(sticky != nullptr && sticky->shouldKeepOpenOnSelect());
        }

        beginTest("a leaf handler may rebuild the menu it was invoked from");
        {
            // The plugin's only crash bug, reduced. Switching the waveform display's view rebuilds
            // the menu the view was chosen from, which destroys the submenu, its rows, and the
            // callback objects of the row whose click is still on the stack.
            //
            // The destruction is asserted through LeafHandlerWatch rather than by expecting a
            // crash. A use-after-free is not a reliable test oracle -- this same case ran green
            // against the broken code, because the freed row happened to be handed straight back
            // out to the rebuilt list. Watching which callback instance is executing turns the
            // defect into a boolean.
            //
            // Driven through mouseUp() rather than through onClick directly, so the base class's
            // own post-handler bookkeeping runs too -- that trailing repaint() on a freed row is
            // what the developer saw crash.
            LeafHandlerWatch watch;
            Fixture f(dropdownConfig, 800, 600);

            f.open({ folder("Folder", { leaf("Nested") }) },
                   watch.handler([&f]() { f.list.setNodes({ leaf("Rebuilt") },
                                                          [](const juce::String&, bool) {}); }));

            auto* submenu = f.clickRowAndFindSubmenu(0);
            expect(submenu != nullptr);
            clickLeafWithMouse(*submenu, 0);

            expectEquals(watch.runs, 1);
            expect(! watch.destroyedMidCall);
            expect(f.findSubmenu() == nullptr);

            // The rebuilt nodes are the live ones, so the rebuild ran to completion rather than
            // leaving the list half-replaced.
            expect(dynamic_cast<MenuItemComponent*>(f.list.rowAt(0)) != nullptr);
            expect(f.list.rowAt(1) == nullptr);
        }

        beginTest("a leaf handler may hide the menu it was invoked from");
        {
            // The path every existing caller takes. It is here so the survival fix cannot regress
            // the ordinary case while making the rebuild case work.
            LeafHandlerWatch watch;
            Fixture f(dropdownConfig, 800, 600);

            f.open({ folder("Folder", { leaf("Nested") }) },
                   watch.handler([&f]() { f.list.hide(); }));

            auto* submenu = f.clickRowAndFindSubmenu(0);
            expect(submenu != nullptr);
            clickLeafWithMouse(*submenu, 0);

            expectEquals(watch.runs, 1);
            expect(! watch.destroyedMidCall);
            expect(! f.list.isShowing());
            expect(f.findSubmenu() == nullptr);
        }

        beginTest("hovering a folder row opens its submenu");
        {
            Fixture f(dropdownConfig, 800, 600);
            f.open({ leaf("One"), folder("Folder", { leaf("Nested") }) });

            expect(f.findSubmenu() == nullptr);
            hoverRow(f.list, 1);
            expect(f.findSubmenu() != nullptr);
        }

        beginTest("re-hovering an already-open folder does not close it");
        {
            // Hover cannot toggle: re-entering the row would flicker its submenu shut while the
            // pointer is still on the way to it.
            Fixture f(dropdownConfig, 800, 600);
            f.open({ folder("Folder", { leaf("Nested") }) });

            hoverRow(f.list, 0);
            auto* first = f.findSubmenu();
            hoverRow(f.list, 0);

            expect(f.findSubmenu() == first);
            expect(first != nullptr);
        }

        beginTest("hovering a plain row leaves an open submenu alone");
        {
            // The developer's ruling: only hovering a different folder changes what is open, so the
            // menu does not flicker as the cursor crosses rows on its way to the submenu.
            Fixture f(dropdownConfig, 800, 600);
            f.open({ leaf("One"), folder("Folder", { leaf("Nested") }) });

            hoverRow(f.list, 1);
            expect(f.findSubmenu() != nullptr);

            hoverRow(f.list, 0);
            expect(f.findSubmenu() != nullptr);
        }

        beginTest("only the innermost submenu is marked deepest, and a root never is");
        {
            Fixture f(dropdownConfig, 800, 600);
            f.open({ folder("Folder", { leaf("Nested") }) });

            // Nothing nested yet: an unnested root stays unmarked, so the cue means "you went deeper"
            // rather than colouring every menu that opens.
            expect(! rowIsDeepest(f.list, 0));

            auto* submenu = f.clickRowAndFindSubmenu(0);
            expect(submenu != nullptr);
            expect(! rowIsDeepest(f.list, 0));
            expect(rowIsDeepest(*submenu, 0));
        }

        beginTest("closing a submenu hands the marker back up the chain");
        {
            Fixture f(dropdownConfig, 800, 600);
            f.open({ folder("Outer", { folder("Inner", { leaf("Leaf") }) }) });

            auto* middle = f.clickRowAndFindSubmenu(0);
            expect(middle != nullptr);
            expect(rowIsDeepest(*middle, 0));

            // Open one deeper: the middle list stops being innermost.
            if (auto* row = dynamic_cast<MenuFolderComponent*>(middle->rowAt(0)))
                if (row->onClick)
                    row->onClick();

            expect(! rowIsDeepest(*middle, 0));
        }

        beginTest("hiding the list cascades to its submenu");
        {
            Fixture f(dropdownConfig, 800, 600);
            f.open({ folder("Folder", { leaf("Nested") }) });

            expect(f.clickRowAndFindSubmenu(0) != nullptr);
            f.list.hide();

            expect(! f.list.isShowing());
            expect(f.findSubmenu() == nullptr);
        }
    }

private:
    static MenuNode leaf(const juce::String& label) { return { label, label, {} }; }
    static MenuNode folder(const juce::String& label, std::vector<MenuNode> children)
    {
        return { label, {}, std::move(children) };
    }

    /** Clicks leaf row `index` through its public onClick, the same surface a real click uses. */
    static void clickLeaf(MenuListComponent& list, int index)
    {
        if (auto* row = dynamic_cast<MenuItemComponent*>(list.rowAt(index)))
            if (row->onClick)
                row->onClick();
    }

    /**
        Presses and releases leaf row `index` with synthetic mouse events.

        Goes further than clickLeaf(): the base class's own mouseUp bookkeeping runs too, which is
        where a handler that destroys its row does its damage. The row may not exist by the time
        this returns, so nothing here touches it afterwards.
    */
    static void clickLeafWithMouse(const MenuListComponent& list, int index)
    {
        auto* row = dynamic_cast<MenuItemComponent*>(list.rowAt(index));
        if (row == nullptr) return;

        const auto centre = row->getLocalBounds().getCentre().toFloat();
        const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(),
                                     centre, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     row, row, juce::Time::getCurrentTime(),
                                     centre, juce::Time::getCurrentTime(), 1, false);

        row->mouseDown(event);
        row->mouseUp(event);
    }

    /** Fires a row's hover-enter callback, the same surface the base class fires on mouseEnter. */
    static void hoverRow(const MenuListComponent& list, int index)
    {
        if (auto* row = dynamic_cast<BaseInteractiveComponent*>(list.rowAt(index)))
            if (row->onHoverEnter)
                row->onHoverEnter();
    }

    /** Whether row `index` is currently drawing with the innermost-submenu fill. */
    static bool rowIsDeepest(const MenuListComponent& list, int index)
    {
        if (auto* item = dynamic_cast<MenuItemComponent*>(list.rowAt(index)))
            return item->isDeepest();
        if (auto* folder = dynamic_cast<MenuFolderComponent*>(list.rowAt(index)))
            return folder->isDeepest();
        return false;
    }

    /**
        Reports whether the leaf callback instance that was *executing* got destroyed mid-call.

        That is the defect stated exactly. Rebuilding a menu legitimately destroys the stored copies
        of its leaf callback -- every list in the chain holds one -- so counting destructions proves
        nothing. Only the copy currently running its own body must survive to return, and comparing
        `this` against the recorded executing instance is what separates the two.

        Held by the test, so it must outlive the Fixture whose lists hold copies of the handler:
        declare it first, and reverse destruction order does the rest.
    */
    struct LeafHandlerWatch
    {
        /** A leaf callback that runs `body` and watches its own copy for destruction. */
        std::function<void(const juce::String&, bool)> handler(std::function<void()> body)
        {
            return Handler { std::move(body), this };
        }

        int runs = 0;
        bool destroyedMidCall = false;

    private:
        /**
            One copy of the watched callback. Every list in the chain holds its own, which is the
            whole point -- each knows its own address, so the one inside operator() is identifiable.
        */
        struct Handler
        {
            /** Records itself as the executing copy for the duration of `body`. */
            void operator()(const juce::String&, bool)
            {
                // Recorded before the body, cleared after it: anything destroyed in between that
                // matches is the instance whose own frame is still live.
                watch->executing = this;
                ++watch->runs;
                body();
                watch->executing = nullptr;
            }

            /** Reports a destruction that lands while this same copy is mid-call. */
            ~Handler() { if (watch->executing == this) watch->destroyedMidCall = true; }

            /** Holds `w` by pointer, so the watch must outlive every copy of this. */
            Handler(std::function<void()> b, LeafHandlerWatch* w) : body(std::move(b)), watch(w) {}

            /** Copyable because std::function requires it, and because the copies are the subject. */
            Handler(const Handler&) = default;

            std::function<void()> body;
            LeafHandlerWatch* watch;
        };

        // The copy of Handler currently inside operator(), or null between calls. A raw pointer used
        // only for identity -- it is never dereferenced.
        const void* executing = nullptr;
    };

    /** A real hierarchy: a top-level component, an anchor inside it, and a list floating over it. */
    struct Fixture
    {
        Fixture(const MenuDropdownConfig& config, int topWidth, int topHeight, int anchorX = 0)
            : list(config)
        {
            top.setSize(topWidth, topHeight);
            top.addAndMakeVisible(anchor);
            anchor.setBounds(anchorX, 0, 180, 28);
        }

        void open(const std::vector<MenuNode>& nodes)
        {
            open(nodes, [](const juce::String&, bool) {});
        }

        /** The same, with a leaf handler of the caller's own -- for tests that watch what it does. */
        void open(const std::vector<MenuNode>& nodes, std::function<void(const juce::String&, bool)> onLeaf)
        {
            list.setNodes(nodes, std::move(onLeaf));
            list.showFor(anchor, { 0, 28, 180, list.getPreferredHeight() });
        }

        /** The submenu currently floating over `top`, if any -- it is a sibling of `list` there. */
        [[nodiscard]] MenuListComponent* findSubmenu() const
        {
            for (int i = 0; i < top.getNumChildComponents(); ++i)
                if (auto* candidate = dynamic_cast<MenuListComponent*>(top.getChildComponent(i)))
                    if (candidate != &list)
                        return candidate;
            return nullptr;
        }

        /** Clicks row `index` through its public onClick, then reports the resulting submenu. */
        MenuListComponent* clickRowAndFindSubmenu(int index)
        {
            if (auto* row = dynamic_cast<MenuFolderComponent*>(list.rowAt(index)))
                if (row->onClick)
                    row->onClick();

            return findSubmenu();
        }

        juce::Component top;
        juce::Component anchor;
        MenuListComponent list;
    };
};

static MenuListNestingTests menuListNestingTests;
