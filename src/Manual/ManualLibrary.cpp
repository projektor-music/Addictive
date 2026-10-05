/*
  ==============================================================================

    ManualLibrary.cpp
    Created: 4 Oct 2026 10:21:06pm
    Author:  Projektor

  ==============================================================================
*/

#include "ManualLibrary.h"

#include <set>

//==============================================================================

namespace
{
    const juce::String contentsFileName = "contents.md";

    juce::String plainText(const std::vector<ManualSpan>& spans)
    {
        juce::String text;
        for (const auto& span : spans)
            text += span.text;
        return text;
    }

    /** The level a `### <name>` band heading names, or -1. */
    int bandIndexFor(const juce::String& name)
    {
        for (int level = 0; level < manualLevelCount; ++level)
            if (name == manualLevelName(static_cast<ManualLevel>(level)))
                return level;
        return -1;
    }
}

//==============================================================================

bool ManualEntry::isDocumentedAt(ManualLevel level) const
{
    for (int band = 0; band <= static_cast<int>(level); ++band)
        if (! bands[(size_t) band].empty())
            return true;
    return false;
}

//==============================================================================

ManualLibrary& ManualLibrary::getInstance()
{
    static ManualLibrary instance;
    if (! instance.loaded)
        instance.loadFromBinaryData();
    return instance;
}

void ManualLibrary::loadFromBinaryData()
{
    problems.clear();

    std::map<juce::String, juce::String> markdownFiles;
    std::map<juce::String, juce::Image> loadedImages;

    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const juce::String fileName(BinaryData::originalFilenames[i]);
        int size = 0;
        const auto* data = BinaryData::getNamedResource(BinaryData::namedResourceList[i], size);

        if (data == nullptr)
            continue;

        if (fileName.endsWithIgnoreCase(".md"))
            markdownFiles[fileName] = juce::String::fromUTF8(data, size);
        else if (fileName.endsWithIgnoreCase(".png"))
            loadedImages[fileName] = juce::ImageCache::getFromMemory(data, size);
    }

    build(markdownFiles, std::move(loadedImages));
}

bool ManualLibrary::loadFromFolder(const juce::File& folder)
{
    if (! folder.getChildFile(contentsFileName).existsAsFile())
        return false;

    problems.clear();

    std::map<juce::String, juce::String> markdownFiles;
    std::map<juce::String, juce::Image> loadedImages;

    for (const auto& file : folder.findChildFiles(juce::File::findFiles, true, "*.md;*.png"))
    {
        const auto fileName = file.getFileName();

        // BinaryData flattens paths, so two files of one name would collide in a shipped build.
        if (markdownFiles.count(fileName) > 0 || loadedImages.count(fileName) > 0)
        {
            problems.add(fileName + ": more than one file has this name");
            continue;
        }

        if (file.hasFileExtension("md"))
            markdownFiles[fileName] = file.loadFileAsString();
        else
            loadedImages[fileName] = juce::ImageFileFormat::loadFrom(file);
    }

    build(markdownFiles, std::move(loadedImages));
    return true;
}

void ManualLibrary::loadFromStrings(const std::map<juce::String, juce::String>& markdownFiles)
{
    problems.clear();
    build(markdownFiles, {});
}

juce::File ManualLibrary::getSourceFolder()
{
    return juce::File(ADDICTIVE_MANUAL_SOURCE_DIR);
}

const ManualEntry* ManualLibrary::find(const juce::String& anchor) const
{
    const auto it = index.find(anchor);
    if (it == index.end())
        return nullptr;

    const auto& chapter = chapters[(size_t) it->second.first];
    return it->second.second < 0 ? &chapter.overview : &chapter.entries[(size_t) it->second.second];
}

bool ManualLibrary::isDocumented(const juce::String& anchor, ManualLevel level) const
{
    const auto* entry = find(anchor);
    return entry != nullptr && entry->isDocumentedAt(level);
}

std::vector<ManualBlock> ManualLibrary::render(const ManualEntry& entry, ManualLevel level)
{
    std::vector<ManualBlock> blocks;

    ManualBlock heading;
    heading.kind = ManualBlock::Kind::Heading;
    heading.headingLevel = entry.isChapter ? 1 : 2;
    heading.anchor = entry.anchor;
    ManualSpan title;
    title.text = entry.title;
    heading.spans.push_back(title);
    blocks.push_back(std::move(heading));

    for (int band = 0; band <= static_cast<int>(level); ++band)
        for (const auto& block : entry.bands[(size_t) band])
            blocks.push_back(block);

    return blocks;
}

std::vector<ManualBlock> ManualLibrary::renderAll(ManualLevel level) const
{
    return renderChapters(chaptersUnder({}), level);
}

std::vector<const ManualChapter*> ManualLibrary::chaptersUnder(const juce::String& scope) const
{
    std::vector<const ManualChapter*> scoped;

    const auto first = std::find_if(chapters.begin(), chapters.end(),
                                     [&scope](const ManualChapter& chapter) { return chapter.overview.anchor == scope; });

    if (scope.isEmpty() || first == chapters.end())
    {
        for (const auto& chapter : chapters)
            scoped.push_back(&chapter);
        return scoped;
    }

    // The contents file's nesting is the only scope list: a file is under the scope while it sits deeper.
    scoped.push_back(&*first);
    for (auto it = std::next(first); it != chapters.end() && it->depth > first->depth; ++it)
        scoped.push_back(&*it);
    return scoped;
}

std::vector<ManualBlock> ManualLibrary::renderChapters(const std::vector<const ManualChapter*>& scoped, ManualLevel level)
{
    std::vector<ManualBlock> blocks;

    const auto append = [&blocks, level](const ManualEntry& entry)
    {
        if (! entry.isDocumentedAt(level))
            return;
        auto rendered = render(entry, level);
        blocks.insert(blocks.end(), std::make_move_iterator(rendered.begin()), std::make_move_iterator(rendered.end()));
    };

    for (const auto* chapter : scoped)
    {
        append(chapter->overview);
        for (const auto& entry : chapter->entries)
            append(entry);
    }
    return blocks;
}

juce::Image ManualLibrary::getImage(const juce::String& fileName) const
{
    const auto it = images.find(fileName);
    return it == images.end() ? juce::Image() : it->second;
}

void ManualLibrary::build(const std::map<juce::String, juce::String>& markdownFiles,
                          std::map<juce::String, juce::Image> imagesToKeep)
{
    chapters.clear();
    index.clear();
    images = std::move(imagesToKeep);
    fileCount = static_cast<int>(markdownFiles.size() + images.size());

    std::set<juce::String> listed;
    const auto contents = markdownFiles.find(contentsFileName);

    if (contents == markdownFiles.end())
    {
        problems.add(contentsFileName + ": missing");
    }
    else
    {
        juce::StringArray lines;
        lines.addLines(contents->second);

        for (int i = 0; i < lines.size(); ++i)
        {
            const auto line = lines[i].trimCharactersAtEnd("\r");
            if (line.trim().isEmpty())
                continue;

            const auto where = contentsFileName + ": line " + juce::String(i + 1) + ": ";

            // A line of 2n spaces, "- " and a file name lists that file at depth n.
            int spaces = 0;
            while (spaces < line.length() && line[spaces] == ' ')
                ++spaces;

            const auto rest = line.substring(spaces);
            const auto fileName = rest.substring(2).trim();

            if (spaces % 2 != 0 || ! rest.startsWith("- ") || ! fileName.endsWith(".md") || fileName.containsChar(' '))
            {
                problems.add(where + "expected \"- <file>.md\" indented by two spaces per level");
                continue;
            }

            const auto file = markdownFiles.find(fileName);
            if (file == markdownFiles.end() || fileName == contentsFileName)
            {
                problems.add(where + "names no file " + fileName);
                continue;
            }

            if (! listed.insert(fileName).second)
            {
                problems.add(where + fileName + " is listed twice");
                continue;
            }

            const auto parsed = ManualMarkdown::parse(file->second);
            for (const auto& problem : parsed.problems)
                problems.add(fileName + ": " + problem);

            chapters.push_back(buildChapter(fileName, spaces / 2, parsed));
        }
    }

    for (const auto& [fileName, text] : markdownFiles)
        if (fileName != contentsFileName && listed.count(fileName) == 0)
            problems.add(fileName + ": missing from " + contentsFileName);

    for (int c = 0; c < static_cast<int>(chapters.size()); ++c)
    {
        const auto& chapter = chapters[(size_t) c];

        const auto addToIndex = [this, &chapter](const juce::String& anchor, int entryIndex, int chapterIndex)
        {
            if (anchor.isEmpty())
                return;

            // A repeated anchor keeps its first home; the later one is not indexed.
            if (! index.emplace(anchor, std::pair { chapterIndex, entryIndex }).second)
                problems.add(chapter.fileName + ": the anchor " + anchor + " is already used");
        };

        addToIndex(chapter.overview.anchor, -1, c);
        for (int e = 0; e < static_cast<int>(chapter.entries.size()); ++e)
            addToIndex(chapter.entries[(size_t) e].anchor, e, c);
    }

    loaded = true;
    sendChangeMessage();
}

ManualChapter ManualLibrary::buildChapter(const juce::String& fileName, int depth, const ManualParseResult& parsed)
{
    ManualChapter chapter;
    chapter.fileName = fileName;
    chapter.depth = depth;

    const auto problem = [this, &fileName](const juce::String& text) { problems.add(fileName + ": " + text); };

    const auto& blocks = parsed.blocks;
    const auto opensWithChapterHeading = ! blocks.empty() && blocks.front().kind == ManualBlock::Kind::Heading
                                         && blocks.front().headingLevel == 1;

    if (! opensWithChapterHeading || blocks.front().anchor.isEmpty())
        problem("must open with a # heading carrying an {#anchor}");

    chapter.overview.isChapter = true;
    if (opensWithChapterHeading)
    {
        chapter.overview.anchor = blocks.front().anchor;
        chapter.overview.title = plainText(blocks.front().spans);
    }
    chapter.overview.chapterAnchor = chapter.overview.anchor;

    ManualEntry* current = &chapter.overview;
    int band = -1;
    int lastBand = -1;
    bool reportedStray = false;

    for (size_t i = opensWithChapterHeading ? 1 : 0; i < blocks.size(); ++i)
    {
        const auto& block = blocks[i];

        if (block.kind == ManualBlock::Kind::Heading && block.headingLevel == 1)
        {
            problem("holds a second # heading; a file is one chapter");
            band = -1;
            continue;
        }

        if (block.kind == ManualBlock::Kind::Heading && block.headingLevel == 2)
        {
            if (block.anchor.isEmpty())
                problem("the ## heading \"" + plainText(block.spans) + "\" has no {#anchor}");

            ManualEntry entry;
            entry.anchor = block.anchor;
            entry.title = plainText(block.spans);
            entry.chapterAnchor = chapter.overview.anchor;
            chapter.entries.push_back(std::move(entry));

            current = &chapter.entries.back();
            band = -1;
            lastBand = -1;
            reportedStray = false;
            continue;
        }

        if (block.kind == ManualBlock::Kind::Heading && block.headingLevel == 3)
        {
            const auto name = plainText(block.spans);
            band = bandIndexFor(name);

            // Bands come at most once each, Beginner then Advanced then Expert.
            if (band < 0)
                problem("\"### " + name + "\" is not Beginner, Advanced or Expert");
            else if (band <= lastBand)
                problem("\"### " + name + "\" in " + current->anchor + " is repeated or out of order");

            if (band <= lastBand)
                band = -1;
            else
                lastBand = band;

            // An invalid band's text was reported with its heading, so it is dropped quietly.
            reportedStray = band < 0;
            continue;
        }

        // Text outside any band belongs to no level, so it is dropped.
        if (band < 0)
        {
            if (! reportedStray)
                problem("text in " + current->anchor + " sits outside a ### band and is dropped");
            reportedStray = true;
            continue;
        }

        current->bands[(size_t) band].push_back(block);
    }

    return chapter;
}
