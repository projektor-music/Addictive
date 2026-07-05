#include <JuceHeader.h>

#include <iostream>

#include "ScreenshotTestRunner.h"
#include "NullTestRunner.h"

//==============================================================================
namespace
{
    // JUCE's default logMessage() writes to the Logger; capturing it into a buffer instead gives
    // the agent-integration wrapper scripts (docs/plans/2026-07-04_testing-system.md §9) clean,
    // structured text (test name, pass/fail, failure message) instead of console-only output.
    class CapturingUnitTestRunner : public juce::UnitTestRunner
    {
    public:
        void logMessage(const juce::String& message) override
        {
            log << message << "\n";
        }

        juce::String log;
    };

    int runUnitTests(const juce::StringArray& args)
    {
        CapturingUnitTestRunner runner;
        runner.setAssertOnFailure(false);

        const auto filterIndex = args.indexOf("--filter");
        if (filterIndex >= 0 && filterIndex + 1 < args.size())
            runner.runTestsWithName(args[filterIndex + 1]);
        else
            runner.runAllTests();

        std::cout << runner.log << std::endl;

        int totalFailures = 0;
        for (int i = 0; i < runner.getNumResults(); ++i)
            totalFailures += runner.getResult(i)->failures;

        std::cout << (totalFailures == 0
                          ? juce::String("All tests passed.")
                          : juce::String(totalFailures) + " failure(s).")
                  << std::endl;

        return totalFailures == 0 ? 0 : 1;
    }

    int runScreenshotTests(const juce::StringArray& args)
    {
        ScreenshotTestRunner runner;

        const auto approveIndex = args.indexOf("--approve");
        if (approveIndex >= 0 && approveIndex + 1 < args.size())
        {
            const auto key = args[approveIndex + 1];
            const bool ok = runner.approve(key);
            std::cout << (ok ? ("Approved baseline for " + key) : ("No such key: " + key)) << std::endl;
            return ok ? 0 : 1;
        }

        const bool details = args.contains("--details");
        juce::String onlyKey;
        const auto keyIndex = args.indexOf("--key");
        if (keyIndex >= 0 && keyIndex + 1 < args.size())
            onlyKey = args[keyIndex + 1];

        const auto results = runner.runAll(onlyKey, details);

        if (results.empty())
        {
            std::cout << "No matching key: " << onlyKey << std::endl;
            return 1;
        }

        int failures = 0;
        for (const auto& r : results)
        {
            juce::String line;
            switch (r.outcome)
            {
                case ScreenshotTestRunner::Outcome::Pass: line << "PASS  "; break;
                case ScreenshotTestRunner::Outcome::Fail: line << "FAIL  "; ++failures; break;
                case ScreenshotTestRunner::Outcome::New:  line << "NEW   "; ++failures; break;
            }
            line << r.componentType << "::" << r.keyName;
            if (r.outcome != ScreenshotTestRunner::Outcome::New)
                line << "  (" << juce::String(r.percentDifferent, 2) << "% differing)";
            if (r.newRenderFile.existsAsFile())
                line << "\n  new render: " << r.newRenderFile.getFullPathName();
            if (r.diffOverlayFile.existsAsFile())
                line << "\n  diff overlay: " << r.diffOverlayFile.getFullPathName();
            if (r.outcome != ScreenshotTestRunner::Outcome::Pass)
                line << "\n  reproduce: Addictive_Tests screenshot --key " << r.keyName << " --details";

            std::cout << line << std::endl;
        }

        std::cout << (failures == 0
                          ? juce::String("All screenshots passed.")
                          : juce::String(failures) + " failing/new screenshot(s).")
                  << std::endl;

        return failures == 0 ? 0 : 1;
    }

    int runNullTests(const juce::StringArray& args)
    {
        const auto writePresetIndex = args.indexOf("--write-default-preset");
        if (writePresetIndex >= 0 && writePresetIndex + 1 < args.size())
        {
            const juce::File dest = juce::File::getCurrentWorkingDirectory().getChildFile(args[writePresetIndex + 1]);
            const bool ok = NullTestRunner::writeDefaultPreset(dest);
            std::cout << (ok ? ("Wrote default preset to " + dest.getFullPathName())
                              : ("Failed to write default preset to " + dest.getFullPathName())) << std::endl;
            return ok ? 0 : 1;
        }

        if (args.size() < 2)
        {
            std::cout << "Usage: Addictive_Tests nulltest <test-case.json> [--index <n>] [--details]\n"
                          "       Addictive_Tests nulltest <test-case.json> --approve <n>\n"
                          "       Addictive_Tests nulltest --write-default-preset <path>\n";
            return 1;
        }

        const juce::File testCaseFile = juce::File::getCurrentWorkingDirectory().getChildFile(args[1]);
        if (!testCaseFile.existsAsFile())
        {
            std::cout << "Test-case file not found: " << testCaseFile.getFullPathName() << std::endl;
            return 1;
        }

        NullTestRunner runner;

        const auto approveIndex = args.indexOf("--approve");
        if (approveIndex >= 0 && approveIndex + 1 < args.size())
        {
            const int idx = args[approveIndex + 1].getIntValue();
            const bool ok = runner.approve(testCaseFile, idx);
            std::cout << (ok ? ("Approved baseline for #" + juce::String(idx))
                              : ("Failed to approve #" + juce::String(idx))) << std::endl;
            return ok ? 0 : 1;
        }

        const bool details = args.contains("--details");
        int onlyIndex = -1;
        const auto indexArgPos = args.indexOf("--index");
        if (indexArgPos >= 0 && indexArgPos + 1 < args.size())
            onlyIndex = args[indexArgPos + 1].getIntValue();

        const auto results = runner.run(testCaseFile, onlyIndex, details);

        if (results.empty())
        {
            std::cout << "No matching test case (index " << onlyIndex << ")." << std::endl;
            return 1;
        }

        int failures = 0;
        for (const auto& r : results)
        {
            juce::String line;

            if (r.error.isNotEmpty())
            {
                line << "FAIL  #" << r.index << " \"" << r.name << "\"  " << r.error;
                ++failures;
                std::cout << line << std::endl;
                continue;
            }

            switch (r.outcome)
            {
                case NullTestRunner::Outcome::Pass: line << "PASS  "; break;
                case NullTestRunner::Outcome::Fail: line << "FAIL  "; ++failures; break;
                case NullTestRunner::Outcome::New:  line << "NEW   "; ++failures; break;
            }
            line << "#" << r.index << " \"" << r.name << "\"";
            if (r.outcome != NullTestRunner::Outcome::New)
                line << "  (RMS diff " << juce::String(r.rms, 6) << ")";

            if (r.newRenderFile.existsAsFile())
                line << "\n  new render: " << r.newRenderFile.getFullPathName();

            for (const auto& w : r.worstWindows)
                line << "\n  window #" << w.windowIndex << ": peak diff " << juce::String(w.peakDifference, 6);

            if (r.outcome != NullTestRunner::Outcome::Pass)
                line << "\n  reproduce: Addictive_Tests nulltest " << testCaseFile.getFileName()
                     << " --index " << r.index << " --details";

            std::cout << line << std::endl;
        }

        std::cout << (failures == 0
                          ? juce::String("All null tests passed.")
                          : juce::String(failures) + " failing/new test(s).")
                  << std::endl;

        return failures == 0 ? 0 : 1;
    }

    void printUsage()
    {
        std::cout << "Usage: Addictive_Tests <subcommand> [options]\n"
                      "  unittest [--filter <name>]\n"
                      "  screenshot [--key <name>] [--details]\n"
                      "  screenshot --approve <name>\n"
                      "  nulltest <test-case.json> [--index <n>] [--details]\n"
                      "  nulltest <test-case.json> --approve <n>\n"
                      "  nulltest --write-default-preset <path>\n";
    }
}

int main(int argc, char* argv[])
{
    const juce::ScopedJuceInitialiser_GUI juceInit;

    juce::StringArray args;
    for (int i = 1; i < argc; ++i)
        args.add(argv[i]);

    if (args.isEmpty())
    {
        printUsage();
        return 1;
    }

    if (args[0] == "unittest")
        return runUnitTests(args);

    if (args[0] == "screenshot")
        return runScreenshotTests(args);

    if (args[0] == "nulltest")
        return runNullTests(args);

    std::cout << "Unknown subcommand: " << args[0] << "\n\n";
    printUsage();
    return 1;
}
