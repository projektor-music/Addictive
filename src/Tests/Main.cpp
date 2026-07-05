#include <JuceHeader.h>

#include <iostream>

#include "ScreenshotTestRunner.h"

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

    void printUsage()
    {
        std::cout << "Usage: Addictive_Tests <subcommand> [options]\n"
                      "  unittest [--filter <name>]\n"
                      "  screenshot [--key <name>] [--details]\n"
                      "  screenshot --approve <name>\n";
    }
}

// Subcommand dispatch grows here as each system is built:
// nulltest (docs/plans/2026-07-04_testing-system.md §5) lands in a later step.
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

    std::cout << "Unknown subcommand: " << args[0] << "\n\n";
    printUsage();
    return 1;
}
