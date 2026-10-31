/*
  ==============================================================================

    MenuNode.h
    Created: 8 Aug 2026 4:53:34pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <optional>

//==============================================================================
/**
    One entry in a menu: either a leaf the user can choose, or a folder that opens a submenu.

    A plain value type describing menu *content*. Style stays in the config system, so nothing here
    carries colours, sizes or keys -- this is the same content-vs-style split the rest of the
    component family follows.

    The two roles are distinguished by `children` alone: an entry with children is a folder, one
    without is a leaf. There is deliberately no explicit "kind" flag, because two sources of truth
    for the same fact can disagree and nothing would detect it.

    Nesting is arbitrary-depth. Nothing enforces that ids are unique, or that a folder's id is
    empty -- a consumer that needs either guarantee has to impose it, since only the consumer knows
    what its ids mean.
*/
struct MenuNode
{
    /** Text shown on the row. Never used to identify the entry -- that is what `id` is for. */
    juce::String label;

    /**
        Stable identifier reported by the menu when this entry is chosen.

        Meaningful for leaves only, and its meaning belongs entirely to whoever built the tree: a
        file path, an enum name, a mode. Deliberately not a positional index, so it survives folders
        opening and closing, and the tree being rebuilt in a different order.
    */
    juce::String id;

    /** Entries nested under this one. Empty means this is a leaf. */
    std::vector<MenuNode> children;

    /**
        Whether choosing this leaf leaves the menu open, so it can be chosen again immediately.

        For entries that are *actions* rather than selections -- re-rolling a randomization, or
        picking key then scale then mode in one visit -- where closing after every click would make
        repetition tedious. Ignored on a folder, which never selects in the first place.

        It lives here rather than on the row because a row is built from a node: the tree is the only
        per-entry content the menu has.
    */
    bool keepOpenOnSelect = false;

    /** Whether this leaf draws a checkbox in front of its label, and its state; std::nullopt draws none. */
    std::optional<bool> checked;

    /** Whether this entry can be chosen; a disabled one draws dimmed and ignores the pointer and the keyboard. */
    bool enabled = true;

    /** Whether this entry opens a submenu rather than being selectable. */
    [[nodiscard]] bool isFolder() const { return ! children.empty(); }
};

/**
    Finds the leaf carrying `id` anywhere in `nodes`, or nullptr when nothing matches.

    Searches depth-first and returns the first match, so a tree with duplicate ids resolves to
    whichever comes first -- the type does not enforce uniqueness, and this is where that shows.
    Folders are searched through but never returned: an id belongs to a leaf.
*/
[[nodiscard]] inline const MenuNode* findLeafById(const std::vector<MenuNode>& nodes, const juce::String& id)
{
    for (const auto& node : nodes)
    {
        if (node.isFolder())
        {
            if (const auto* found = findLeafById(node.children, id))
                return found;
        }
        else if (node.id == id)
        {
            return &node;
        }
    }
    return nullptr;
}

/**
    Builds a flat, single-level menu from plain labels, using each label as its own id.

    The common case: most menus have no nesting at all, so this keeps them a one-liner rather than
    making every caller spell out node structs. Labels are assumed unique enough to identify their
    own rows -- a menu whose entries can repeat needs real ids and should build its nodes directly.
*/
[[nodiscard]] inline std::vector<MenuNode> makeFlatMenu(const std::vector<juce::String>& labels)
{
    std::vector<MenuNode> nodes;
    nodes.reserve(labels.size());

    for (const auto& label : labels)
        nodes.push_back({ label, label, {} });

    return nodes;
}
