/*
  ==============================================================================

    ManualMarkdown.h
    Created: 4 Oct 2026 10:19:30pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>
#include <vector>

//==============================================================================

/** One run of inline text with a single style. */
struct ManualSpan
{
    juce::String text;
    bool bold = false;
    bool italic = false;
    bool code = false;

    // Non-empty when this run is a link; the anchor it points at, without the '#'.
    juce::String linkAnchor;

    bool operator==(const ManualSpan&) const = default;
};

/** One block of a parsed manual file. Which fields mean anything depends on `kind`. */
struct ManualBlock
{
    enum class Kind { Heading, Paragraph, BulletList, NumberedList, CodeBlock, Table, Image };

    Kind kind = Kind::Paragraph;

    // Heading only: 1, 2 or 3, and the {#anchor} without braces or '#', empty when absent.
    int headingLevel = 0;
    juce::String anchor;

    // Heading and Paragraph.
    std::vector<ManualSpan> spans;

    // BulletList and NumberedList: one span run per item.
    std::vector<std::vector<ManualSpan>> items;

    // CodeBlock: the fenced lines verbatim, joined with '\n'.
    juce::String code;

    // Table: rows[0] is the header row; each row is its cells, each cell a span run.
    std::vector<std::vector<std::vector<ManualSpan>>> rows;

    // Image: the file name as written, and its alt text.
    juce::String imageFile;
    juce::String imageAlt;
};

/** What parse() produces: the blocks, and every out-of-subset construct it met, as "line N: reason". */
struct ManualParseResult
{
    std::vector<ManualBlock> blocks;
    juce::StringArray problems;
};

/**
    The manual's Markdown subset, and the only code that decides what a manual file means.

    Pure functions; callable from any thread.
*/
namespace ManualMarkdown
{
    /** Parses one whole file; never throws, and out-of-subset text is kept as paragraph text with a problem recorded. */
    [[nodiscard]] ManualParseResult parse(const juce::String& text);

    /** Parses one line's inline markup into spans, appending a problem for an external link. */
    [[nodiscard]] std::vector<ManualSpan> parseInline(const juce::String& text, int lineNumber,
                                                      juce::StringArray& problems);
}
