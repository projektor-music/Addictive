/*
  ==============================================================================

    ManualLibrary.h
    Created: 4 Oct 2026 10:21:06pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>
#include <map>
#include <vector>

#include "Manual/ManualLevel.h"
#include "Manual/ManualMarkdown.h"

//==============================================================================

/** One documented element, or one manual file's overview. */
struct ManualEntry
{
    juce::String anchor;
    juce::String title;

    // The anchor of the file's overview this entry belongs to; equal to `anchor` for an overview.
    juce::String chapterAnchor;
    bool isChapter = false;

    // Indexed by ManualLevel; an empty vector means the band is absent.
    std::array<std::vector<ManualBlock>, manualLevelCount> bands;

    /** Whether any band at or below `level` is present. */
    [[nodiscard]] bool isDocumentedAt(ManualLevel level) const;
};

/** One manual file: its overview and its entries, in file order. */
struct ManualChapter
{
    juce::String fileName;
    int depth = 0;
    ManualEntry overview;
    std::vector<ManualEntry> entries;
};

/**
    Every manual page, ordered by the contents file, and the questions the interface asks of them.

    Constructible for tests; the plugin shares getInstance(). Broadcasts a change after every load.
    Message thread only.
*/
class ManualLibrary  : public juce::ChangeBroadcaster
{
public:
    ManualLibrary() = default;

    /** The plugin-wide library; loads BinaryData on first access. */
    [[nodiscard]] static ManualLibrary& getInstance();

    /** Replaces the content with every Markdown page and PNG image in BinaryData. */
    void loadFromBinaryData();

    /** Replaces the content with every Markdown page and PNG image under `folder`, recursively; returns false and changes nothing when `folder` holds no contents file. */
    bool loadFromFolder(const juce::File& folder);

    /** Replaces the content with `markdownFiles` (file name -> text) and no images; the test seam. */
    void loadFromStrings(const std::map<juce::String, juce::String>& markdownFiles);

    /** `res/manual` in the source tree this build came from, which exists only on the developer's machine. */
    [[nodiscard]] static juce::File getSourceFolder();

    /** Every manual file in contents-file order, depth-first. */
    [[nodiscard]] const std::vector<ManualChapter>& getChapters() const noexcept { return chapters; }

    /** The entry or file overview carrying `anchor`, or nullptr. */
    [[nodiscard]] const ManualEntry* find(const juce::String& anchor) const;

    /** Whether `anchor` names an entry or overview documented at `level`. */
    [[nodiscard]] bool isDocumented(const juce::String& anchor, ManualLevel level) const;

    /** `entry`'s heading (level 1 for an overview, 2 otherwise, carrying its anchor) then every band at or below `level`, in order. */
    [[nodiscard]] static std::vector<ManualBlock> render(const ManualEntry& entry, ManualLevel level);

    /** The whole manual at `level`: render() of every overview and entry documented at it, file by file. */
    [[nodiscard]] std::vector<ManualBlock> renderAll(ManualLevel level) const;

    /** The manual file whose overview carries `scope` and every file nested under it, in contents order; every file when `scope` is empty or names no overview. */
    [[nodiscard]] std::vector<const ManualChapter*> chaptersUnder(const juce::String& scope) const;

    /** render() of every overview and entry in `scoped` documented at `level`, file by file; the pointers must come from this library's current load. */
    [[nodiscard]] static std::vector<ManualBlock> renderChapters(const std::vector<const ManualChapter*>& scoped, ManualLevel level);

    /** Every parse and structure problem from the last load, each prefixed with its file name. */
    [[nodiscard]] const juce::StringArray& getProblems() const noexcept { return problems; }

    /** The image loaded under `fileName`, or an invalid image. */
    [[nodiscard]] juce::Image getImage(const juce::String& fileName) const;

    /** How many files the last load read, for the reload command's report. */
    [[nodiscard]] int getFileCount() const noexcept { return fileCount; }

private:
    /** Builds every ManualChapter, the anchor index and problems from file texts and images, then broadcasts. */
    void build(const std::map<juce::String, juce::String>& markdownFiles, std::map<juce::String, juce::Image> images);

    /** One file's blocks split into its overview and entries, appending structure problems. */
    [[nodiscard]] ManualChapter buildChapter(const juce::String& fileName, int depth, const ManualParseResult& parsed);

    std::vector<ManualChapter> chapters;

    // Anchor -> (file index, entry index or -1 for the overview).
    std::map<juce::String, std::pair<int, int>> index;

    std::map<juce::String, juce::Image> images;
    juce::StringArray problems;
    int fileCount = 0;
    bool loaded = false;
};
