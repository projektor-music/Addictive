/*
  ==============================================================================

    ManualMarkdown.cpp
    Created: 4 Oct 2026 10:19:30pm
    Author:  Projektor

  ==============================================================================
*/

#include "ManualMarkdown.h"

//==============================================================================

namespace
{
    using Chars = std::vector<juce::juce_wchar>;

    Chars toChars(const juce::String& text)
    {
        Chars chars;
        for (auto p = text.getCharPointer(); ! p.isEmpty();)
            chars.push_back(p.getAndAdvance());
        return chars;
    }

    juce::String toString(const Chars& chars, int from, int to)
    {
        juce::String result;
        for (int i = from; i < to; ++i)
            result += juce::String::charToString(chars[(size_t) i]);
        return result;
    }

    juce::String problemAt(int lineNumber, const juce::String& reason)
    {
        return "line " + juce::String(lineNumber) + ": " + reason;
    }

    bool isAnchorChar(juce::juce_wchar c)
    {
        return juce::CharacterFunctions::isLetterOrDigit(c) || c == '_' || c == '.' || c == '-';
    }

    bool isWordChar(const Chars& chars, int index)
    {
        return index >= 0 && index < (int) chars.size() && juce::CharacterFunctions::isLetterOrDigit(chars[(size_t) index]);
    }

    /** The next unescaped "**" at or after `from`, or -1. */
    int findDoubleStar(const Chars& chars, int from)
    {
        for (int i = from; i + 1 < (int) chars.size(); ++i)
        {
            if (chars[(size_t) i] == '\\')
                ++i;
            else if (chars[(size_t) i] == '*' && chars[(size_t) i + 1] == '*')
                return i;
        }
        return -1;
    }

    /** Whether `index` holds a single `marker` that could close an italic run. */
    bool isSingleMarker(const Chars& chars, int index, juce::juce_wchar marker)
    {
        if (chars[(size_t) index] != marker)
            return false;

        if (marker == '*')
            return (index == 0 || chars[(size_t) index - 1] != '*')
                && (index + 1 >= (int) chars.size() || chars[(size_t) index + 1] != '*');

        // An underscore inside a word, as in an ID like osc_scale_key, is never emphasis.
        return ! isWordChar(chars, index + 1);
    }

    /** The next unescaped single `marker` after `from`, or -1. */
    int findSingleMarker(const Chars& chars, int from, juce::juce_wchar marker)
    {
        for (int i = from; i < (int) chars.size(); ++i)
        {
            if (chars[(size_t) i] == '\\')
                ++i;
            else if (chars[(size_t) i] == '*' && i + 1 < (int) chars.size() && chars[(size_t) i + 1] == '*')
                ++i;
            else if (isSingleMarker(chars, i, marker))
                return i;
        }
        return -1;
    }

    /** The next unescaped `c` at or after `from`, or -1. */
    int findUnescaped(const Chars& chars, int from, juce::juce_wchar c)
    {
        for (int i = from; i < (int) chars.size(); ++i)
        {
            if (chars[(size_t) i] == '\\')
                ++i;
            else if (chars[(size_t) i] == c)
                return i;
        }
        return -1;
    }

    juce::String unescape(const juce::String& text)
    {
        const auto chars = toChars(text);
        juce::String result;
        for (size_t i = 0; i < chars.size(); ++i)
        {
            if (chars[i] == '\\' && i + 1 < chars.size())
                ++i;
            result += juce::String::charToString(chars[i]);
        }
        return result;
    }

    /** Adds `span`, merging it into the previous one when their styles match. */
    void appendSpan(std::vector<ManualSpan>& spans, const ManualSpan& span)
    {
        if (span.text.isEmpty())
            return;

        if (! spans.empty())
        {
            auto& last = spans.back();
            if (last.bold == span.bold && last.italic == span.italic && last.code == span.code
                && last.linkAnchor == span.linkAnchor)
            {
                last.text += span.text;
                return;
            }
        }
        spans.push_back(span);
    }

    /** The cells of a pipe-table row, split on unescaped pipes with the outer pipes dropped. */
    juce::StringArray splitTableRow(const juce::String& line)
    {
        const auto chars = toChars(line.trim());
        juce::StringArray cells;
        int start = 0;
        bool endsWithPipe = false;

        for (int i = 0; i < (int) chars.size(); ++i)
        {
            if (chars[(size_t) i] == '\\')
            {
                ++i;
                continue;
            }
            if (chars[(size_t) i] == '|')
            {
                cells.add(toString(chars, start, i).trim());
                start = i + 1;
                endsWithPipe = i == (int) chars.size() - 1;
            }
        }
        if (! endsWithPipe)
            cells.add(toString(chars, start, (int) chars.size()).trim());

        // The line starts with a pipe, so the first split is always the empty text before it.
        if (! cells.isEmpty())
            cells.remove(0);
        return cells;
    }

    bool isSeparatorRow(const juce::StringArray& cells)
    {
        if (cells.isEmpty())
            return false;

        for (const auto& cell : cells)
            if (cell.isEmpty() || ! cell.containsOnly("-: ") || ! cell.containsChar('-'))
                return false;
        return true;
    }

    /** The text after a column-0 bullet or number marker, or nothing when `line` has none. */
    std::optional<std::pair<ManualBlock::Kind, juce::String>> listMarker(const juce::String& line)
    {
        if (line.startsWith("- ") || line.startsWith("* "))
            return std::pair { ManualBlock::Kind::BulletList, line.substring(2).trim() };

        int digits = 0;
        while (digits < line.length() && juce::CharacterFunctions::isDigit(line[digits]))
            ++digits;
        if (digits > 0 && line.substring(digits).startsWith(". "))
            return std::pair { ManualBlock::Kind::NumberedList, line.substring(digits + 2).trim() };

        return std::nullopt;
    }

    /** The image's alt text and file when `line` is exactly `![alt](file)`. */
    std::optional<std::pair<juce::String, juce::String>> imageLine(const juce::String& line)
    {
        if (! line.startsWith("![") || ! line.endsWith(")"))
            return std::nullopt;

        const auto middle = line.indexOf("](");
        if (middle < 0 || line.substring(2, middle).containsChar(']'))
            return std::nullopt;

        const auto file = line.substring(middle + 2, line.length() - 1);
        if (file.isEmpty() || file.containsAnyOf("()"))
            return std::nullopt;

        return std::pair { line.substring(2, middle), file };
    }

    /** The line-by-line state machine behind parse(). */
    class Parser
    {
    public:
        ManualParseResult run(const juce::String& text)
        {
            juce::StringArray lines;
            lines.addLines(text);

            for (int i = 0; i < lines.size(); ++i)
                handleLine(lines[i].trimCharactersAtEnd("\r"), i + 1);

            if (inFence)
            {
                result.problems.add(problemAt(fenceLine, "the code fence is never closed"));
                closeFence();
            }
            closeOpen();
            return std::move(result);
        }

    private:
        enum class Open { None, Paragraph, List, Table };

        /** A list item's text so far, kept raw until the list closes so continuation lines can join it. */
        struct PendingItem
        {
            juce::String text;
            int lineNumber = 0;
        };

        void handleLine(const juce::String& line, int lineNumber)
        {
            if (inFence)
            {
                if (line.trimStart().startsWith("```"))
                    closeFence();
                else
                    fenceLines.add(line);
                return;
            }

            const auto trimmed = line.trim();

            // A blank line closes any open paragraph, list or table.
            if (trimmed.isEmpty())
            {
                closeOpen();
                return;
            }

            // A fence runs to the next ``` line; its info string is ignored.
            if (line.startsWith("```"))
            {
                closeOpen();
                inFence = true;
                fenceLine = lineNumber;
                fenceLines.clear();
                return;
            }

            int hashes = 0;
            while (hashes < line.length() && line[hashes] == '#')
                ++hashes;

            if (hashes > 0 && line[hashes] == ' ')
            {
                if (hashes <= 3)
                {
                    addHeading(hashes, line.substring(hashes + 1).trim(), lineNumber);
                    return;
                }

                // Four or more # is out of the subset and stays as paragraph text.
                result.problems.add(problemAt(lineNumber, "headings deeper than ### are not supported"));
                joinParagraph(trimmed, lineNumber);
                return;
            }

            // Blockquotes, HTML and horizontal rules are out of the subset and stay as paragraph text.
            if (line.startsWith(">") || line.startsWith("<") || trimmed == "---" || trimmed == "***" || trimmed == "===")
            {
                result.problems.add(problemAt(lineNumber, "\"" + trimmed + "\" is outside the manual's Markdown subset"));
                joinParagraph(trimmed, lineNumber);
                return;
            }

            // A line that is exactly ![alt](file) is an image.
            if (const auto image = imageLine(trimmed))
            {
                closeOpen();
                ManualBlock block;
                block.kind = ManualBlock::Kind::Image;
                block.imageAlt = image->first;
                block.imageFile = image->second;
                result.blocks.push_back(std::move(block));
                return;
            }

            if (line.startsWith("|"))
            {
                addTableRow(line, lineNumber);
                return;
            }

            // A column-0 marker is an item; a list of the other kind closes this one.
            if (const auto marker = listMarker(line))
            {
                if (open != Open::List || listKind != marker->first)
                {
                    closeOpen();
                    open = Open::List;
                    listKind = marker->first;
                }
                items.push_back({ marker->second, lineNumber });
                return;
            }

            // A line indented by two or more spaces continues the last item; an indented marker is flattened.
            if (open == Open::List && line.startsWith("  "))
            {
                if (const auto nested = listMarker(trimmed))
                {
                    result.problems.add(problemAt(lineNumber, "nested lists are not supported"));
                    items.push_back({ nested->second, lineNumber });
                }
                else
                {
                    items.back().text << " " << trimmed;
                }
                return;
            }

            joinParagraph(trimmed, lineNumber);
        }

        void addHeading(int level, juce::String text, int lineNumber)
        {
            closeOpen();

            ManualBlock block;
            block.kind = ManualBlock::Kind::Heading;
            block.headingLevel = level;

            // A trailing {#anchor} names the heading and is not part of its text.
            const auto brace = text.lastIndexOf("{#");
            if (brace >= 0 && text.endsWith("}"))
            {
                const auto anchor = text.substring(brace + 2, text.length() - 1);
                bool valid = anchor.isNotEmpty();
                for (auto c : toChars(anchor))
                    valid = valid && isAnchorChar(c);

                if (valid)
                {
                    block.anchor = anchor;
                    text = text.substring(0, brace).trim();
                }
                else
                {
                    result.problems.add(problemAt(lineNumber, "\"" + anchor + "\" is not a valid anchor"));
                }
            }

            block.spans = ManualMarkdown::parseInline(text, lineNumber, result.problems);
            result.blocks.push_back(std::move(block));
        }

        void addTableRow(const juce::String& line, int lineNumber)
        {
            if (open != Open::Table)
            {
                closeOpen();
                open = Open::Table;
                table = {};
                table.kind = ManualBlock::Kind::Table;
                tableLineCount = 0;
            }

            const auto cells = splitTableRow(line);
            ++tableLineCount;

            // The second row must be the |---| separator, and is dropped.
            if (tableLineCount == 2)
            {
                if (isSeparatorRow(cells))
                    return;
                result.problems.add(problemAt(lineNumber, "a table's second row must be its |---| separator"));
            }

            std::vector<std::vector<ManualSpan>> row;
            for (const auto& cell : cells)
                row.push_back(ManualMarkdown::parseInline(cell, lineNumber, result.problems));
            table.rows.push_back(std::move(row));
        }

        // Anything else joins the open paragraph with a single space.
        void joinParagraph(const juce::String& text, int lineNumber)
        {
            if (open != Open::Paragraph)
            {
                closeOpen();
                open = Open::Paragraph;
                paragraphText = text;
                paragraphLine = lineNumber;
                return;
            }
            paragraphText << " " << text;
        }

        void closeFence()
        {
            ManualBlock block;
            block.kind = ManualBlock::Kind::CodeBlock;
            block.code = fenceLines.joinIntoString("\n");
            result.blocks.push_back(std::move(block));
            inFence = false;
        }

        void closeOpen()
        {
            switch (open)
            {
                case Open::Paragraph:
                {
                    ManualBlock block;
                    block.kind = ManualBlock::Kind::Paragraph;
                    block.spans = ManualMarkdown::parseInline(paragraphText, paragraphLine, result.problems);
                    result.blocks.push_back(std::move(block));
                    break;
                }
                case Open::List:
                {
                    ManualBlock block;
                    block.kind = listKind;
                    for (const auto& item : items)
                        block.items.push_back(ManualMarkdown::parseInline(item.text, item.lineNumber, result.problems));
                    result.blocks.push_back(std::move(block));
                    items.clear();
                    break;
                }
                case Open::Table:
                    result.blocks.push_back(std::move(table));
                    table = {};
                    break;
                case Open::None:
                    break;
            }
            open = Open::None;
        }

        ManualParseResult result;
        Open open = Open::None;

        juce::String paragraphText;
        int paragraphLine = 0;

        ManualBlock::Kind listKind = ManualBlock::Kind::BulletList;
        std::vector<PendingItem> items;

        ManualBlock table;
        int tableLineCount = 0;

        bool inFence = false;
        int fenceLine = 0;
        juce::StringArray fenceLines;
    };
}

//==============================================================================

ManualParseResult ManualMarkdown::parse(const juce::String& text)
{
    return Parser().run(text);
}

std::vector<ManualSpan> ManualMarkdown::parseInline(const juce::String& text, int lineNumber,
                                                    juce::StringArray& problems)
{
    const auto chars = toChars(text);
    const auto count = (int) chars.size();

    std::vector<ManualSpan> spans;
    juce::String buffer;
    bool bold = false;
    bool italic = false;
    juce::juce_wchar italicMarker = 0;

    const auto flush = [&]
    {
        ManualSpan span;
        span.text = buffer;
        span.bold = bold;
        span.italic = italic;
        appendSpan(spans, span);
        buffer.clear();
    };

    for (int i = 0; i < count;)
    {
        const auto c = chars[(size_t) i];

        // A backslash makes the next character literal.
        if (c == '\\' && i + 1 < count)
        {
            buffer += juce::String::charToString(chars[(size_t) i + 1]);
            i += 2;
            continue;
        }

        // A backtick pair is code, with no markup inside.
        if (c == '`')
        {
            int close = -1;
            for (int j = i + 1; j < count && close < 0; ++j)
                if (chars[(size_t) j] == '`')
                    close = j;

            if (close > i + 1)
            {
                flush();
                ManualSpan span;
                span.text = toString(chars, i + 1, close);
                span.code = true;
                appendSpan(spans, span);
                i = close + 1;
                continue;
            }
        }

        // ** toggles bold, but an opening one with no partner is literal.
        if (c == '*' && i + 1 < count && chars[(size_t) i + 1] == '*')
        {
            if (bold || findDoubleStar(chars, i + 2) >= 0)
            {
                flush();
                bold = ! bold;
            }
            else
            {
                buffer += "**";
            }
            i += 2;
            continue;
        }

        // A single * or _ toggles italic, closed only by the marker that opened it.
        if (c == '*' || c == '_')
        {
            const bool closes = italic && c == italicMarker && isSingleMarker(chars, i, c);
            const bool opens = ! italic && (c == '*' || ! isWordChar(chars, i - 1))
                               && findSingleMarker(chars, i + 1, c) >= 0;
            if (closes || opens)
            {
                flush();
                italic = opens;
                italicMarker = opens ? c : 0;
            }
            else
            {
                buffer += juce::String::charToString(c);
            }
            ++i;
            continue;
        }

        // [text](#anchor) is a link; any other target is a problem and renders as its text.
        if (c == '[')
        {
            const auto close = findUnescaped(chars, i + 1, ']');
            const auto end = close >= 0 && close + 1 < count && chars[(size_t) close + 1] == '('
                                 ? findUnescaped(chars, close + 2, ')')
                                 : -1;
            if (end >= 0)
            {
                const auto label = unescape(toString(chars, i + 1, close));
                const auto target = toString(chars, close + 2, end).trim();

                if (target.startsWith("#") && target.length() > 1)
                {
                    flush();
                    ManualSpan span;
                    span.text = label;
                    span.bold = bold;
                    span.italic = italic;
                    span.linkAnchor = target.substring(1);
                    appendSpan(spans, span);
                }
                else
                {
                    problems.add(problemAt(lineNumber, "\"" + target + "\" is not an #anchor link"));
                    buffer += label;
                }
                i = end + 1;
                continue;
            }
        }

        buffer += juce::String::charToString(c);
        ++i;
    }

    flush();
    return spans;
}
