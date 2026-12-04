/*
  ==============================================================================

    Main.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include <iostream>

#include "ScreenshotTestRunner.h"
#include "NullTestRunner.h"
#include "BenchmarkRunner.h"
#include "Generate/Overtone/Kernels/HarmonicKernels.h"

//==============================================================================

namespace
{
    /**
        A unit-test runner that accumulates JUCE's log output into a string instead of writing it
        out.

        JUCE's default logMessage() sends everything to the Logger, which is console-only. Capturing
        it gives the wrapper scripts -- whose whole purpose is letting an agent run these suites --
        structured text they can parse for test name, verdict and failure message.

        The log only ever grows; nothing clears it. One runner per invocation is the assumption.
    */
    class CapturingUnitTestRunner : public juce::UnitTestRunner
    {
    public:
        /** Appends `message` to `log` instead of writing it anywhere. */
        void logMessage(const juce::String& message) override
        {
            log << message << "\n";
        }

        /** Everything logged so far, newline-separated. Public so a caller can print it verbatim. */
        juce::String log;
    };

    /**
        Runs the juce::UnitTest suites, optionally narrowed to a single suite by its --filter name.

        Assertions on failure are switched off deliberately: a failing expectation must be reported
        as a line of output the wrapper script can read, not as a debugger break that stops the run.

        Returns 0 when every test passed, 1 otherwise -- the exit code the wrapper scripts gate on.
    */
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

    /**
        Runs the screenshot suite, or approves one key's baseline with --approve.

        Returns 0 only when every key passed. Note that New counts toward the failure total here
        even though the runner itself treats it as neither pass nor fail: an unapproved baseline must
        not exit 0, or a key nobody ever approved would report success while verifying nothing.
    */
    /** Renders the manual's pictures into the folder `args[1]` names, relative to the working directory. */
    int runManualShots(const juce::StringArray& args)
    {
        if (args.size() < 2)
        {
            std::cout << "Usage: Addictive_Tests manualshots <folder>\n";
            return 1;
        }

        ScreenshotTestRunner runner;
        return runner.renderManualImages(juce::File::getCurrentWorkingDirectory().getChildFile(args[1])) == 0 ? 0 : 1;
    }

    int runScreenshotTests(const juce::StringArray& args)
    {
        ScreenshotTestRunner runner;

        const auto approveIndex = args.indexOf("--approve");
        if (approveIndex >= 0 && approveIndex + 1 < args.size())
        {
            const auto key = args[approveIndex + 1];
            const auto error = runner.approve(key);
            std::cout << (error.isEmpty() ? ("Approved baseline for " + key) : error) << std::endl;
            return error.isEmpty() ? 0 : 1;
        }

        const bool details = args.contains("--details");
        juce::String onlyKey;
        const auto keyIndex = args.indexOf("--key");
        if (keyIndex >= 0 && keyIndex + 1 < args.size())
            onlyKey = args[keyIndex + 1];

        const auto report = runner.runAll(onlyKey, details);

        // A refusal, not an empty result list: the suite failed validation, or the key was
        // ambiguous or unknown. Each carries its own printable reason.
        if (report.error.isNotEmpty())
        {
            std::cout << report.error << std::endl;
            return 1;
        }

        int failures = 0;
        for (const auto& r : report.results)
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
            // A size change reports as a flat 100% differing and gets no overlay, so without this
            // line the run says only that everything changed, and the missing overlay file reads as
            // a broken harness rather than as the one case that cannot produce one.
            if (r.outcome != ScreenshotTestRunner::Outcome::New && r.baselineSize != r.renderedSize)
                line << "\n  size mismatch: baseline " << r.baselineSize.x << "x" << r.baselineSize.y
                     << ", rendered " << r.renderedSize.x << "x" << r.renderedSize.y;
            if (r.newRenderFile.existsAsFile())
                line << "\n  new render: " << r.newRenderFile.getFullPathName();
            if (r.diffOverlayFile.existsAsFile())
                line << "\n  diff overlay: " << r.diffOverlayFile.getFullPathName();
            if (r.outcome != ScreenshotTestRunner::Outcome::Pass)
                // Qualified, so the printed command is copy-pasteable and cannot resolve to the
                // wrong entry -- a bare key name is only unambiguous while nothing else shares it.
                line << "\n  reproduce: Addictive_Tests screenshot --key "
                     << r.componentType << "::" << r.keyName << " --details";

            std::cout << line << std::endl;
        }

        std::cout << (failures == 0
                          ? juce::String("All screenshots passed.")
                          : juce::String(failures) + " failing/new screenshot(s).")
                  << std::endl;

        return failures == 0 ? 0 : 1;
    }

    /**
        Runs an audio test-case file, or approves one case, or writes a default preset fixture.

        Three modes rather than one, because --write-default-preset is a fixture-authoring helper
        that renders nothing and reports no verdict.

        Returns 0 only when every case passed. As with screenshots, New counts toward the failure
        total, so an unapproved baseline cannot exit 0. A case that could not be run at all -- a
        missing preset or settings file -- is reported before its outcome is even consulted.
    */
    int runNullTests(const juce::StringArray& args)
    {
        const auto writePresetIndex = args.indexOf("--write-default-preset");
        if (writePresetIndex >= 0 && writePresetIndex + 1 < args.size())
        {
            const juce::File dest = juce::File::getCurrentWorkingDirectory().getChildFile(args[writePresetIndex + 1]);

            // An optional recipe name, because a modulation fixture cannot be hand-edited afterwards
            // the way every earlier one was -- the assignment list serializes as a binary blob.
            const auto recipeIndex = args.indexOf("--recipe");
            const auto recipe = (recipeIndex >= 0 && recipeIndex + 1 < args.size()) ? args[recipeIndex + 1]
                                                                                    : juce::String();

            const bool ok = NullTestRunner::writeFixturePreset(dest, recipe);
            std::cout << (ok ? ("Wrote preset to " + dest.getFullPathName())
                              : ("Failed to write preset to " + dest.getFullPathName())) << std::endl;
            return ok ? 0 : 1;
        }

        if (args.size() < 2)
        {
            std::cout << "Usage: Addictive_Tests nulltest <test-case.json> [--index <n>] [--details]\n"
                          "       Addictive_Tests nulltest <test-case.json> --approve <n>\n"
                          "       Addictive_Tests nulltest --write-default-preset <path> [--recipe <name>]\n";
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

    /**
        Times a bench case file and prints CPU as a percentage of real time per case.

        Report-only: the exit code is 1 only when the file is missing, no case matches, or a case could
        not be run, never because a case got slower. --compare and --record each take a baseline path;
        a run naming both compares against the old baseline before overwriting it.
    */
    int runBenchmark(const juce::StringArray& args)
    {
        if (args.size() < 2)
        {
            std::cout << "Usage: Addictive_Tests bench <cases.json> [--index <n>] [--repetitions <n>]"
                         " [--compare <baseline.json>] [--record <baseline.json>]\n";
            return 1;
        }

        const auto root = juce::File::getCurrentWorkingDirectory();
        const juce::File caseFile = root.getChildFile(args[1]);
        if (!caseFile.existsAsFile())
        {
            std::cout << "Bench case file not found: " << caseFile.getFullPathName() << std::endl;
            return 1;
        }

        const auto valueAfter = [&args](const juce::String& flag) -> juce::String
        {
            const auto pos = args.indexOf(flag);
            return (pos >= 0 && pos + 1 < args.size()) ? args[pos + 1] : juce::String();
        };

        const auto indexArg = valueAfter("--index");
        const int onlyIndex = indexArg.isNotEmpty() ? indexArg.getIntValue() : -1;

        const auto repetitionsArg = valueAfter("--repetitions");
        const int repetitions = juce::jmax(1, repetitionsArg.isNotEmpty() ? repetitionsArg.getIntValue() : 5);

        const auto compareArg = valueAfter("--compare");
        const auto recordArg = valueAfter("--record");

        std::cout << "Benchmark: " << repetitions << " repetitions, " << juce::SystemStats::getCpuModel()
                  << ", kernel " << HarmonicKernels::select().name << std::endl;
       #if JUCE_DEBUG
        std::cout << "WARNING: Debug build -- these numbers do not describe the shipped plugin." << std::endl;
       #endif

        const auto baseline = compareArg.isNotEmpty() ? BenchmarkRunner::loadBaseline(root.getChildFile(compareArg))
                                                      : std::map<juce::String, BenchmarkRunner::Result>();

        BenchmarkRunner runner;
        const auto results = runner.run(caseFile, onlyIndex, repetitions);

        if (results.empty())
        {
            std::cout << "No matching bench case (index " << onlyIndex << ")." << std::endl;
            return 1;
        }

        int errors = 0;
        for (const auto& r : results)
        {
            juce::String line;

            if (r.error.isNotEmpty())
            {
                line << "ERROR #" << r.index << " \"" << r.name << "\"  " << r.error;
                ++errors;
                std::cout << line << std::endl;
                continue;
            }

            line << "#" << r.index << " \"" << r.name << "\"  voices " << r.voiceLimit
                 << "  CPU " << juce::String(r.cpuPercent, 2) << "%"
                 << "  worst block " << juce::String(r.worstBlockPercent, 2) << "%";

            if (compareArg.isNotEmpty())
            {
                const auto found = baseline.find(r.name);
                if (found == baseline.end() || found->second.cpuPercent <= 0.0)
                {
                    line << "  (no baseline)";
                }
                else
                {
                    const double change = (r.cpuPercent / found->second.cpuPercent - 1.0) * 100.0;
                    line << "  (baseline " << juce::String(found->second.cpuPercent, 2) << "%, "
                         << (change >= 0.0 ? "+" : "") << juce::String(change, 1) << "%)";
                }
            }

            std::cout << line << std::endl;
        }

        if (recordArg.isNotEmpty())
        {
            const auto destination = root.getChildFile(recordArg);
            const bool ok = BenchmarkRunner::writeBaseline(destination, results, repetitions);
            std::cout << (ok ? ("Recorded baseline to " + destination.getFullPathName())
                              : ("Failed to record baseline to " + destination.getFullPathName())) << std::endl;
            if (!ok)
                ++errors;
        }

        return errors == 0 ? 0 : 1;
    }

    /** Writes the subcommand and flag list to stdout. The only documentation of the CLI surface. */
    void printUsage()
    {
        std::cout << "Usage: Addictive_Tests <subcommand> [options]\n"
                      "  unittest [--filter <name>]\n"
                      "  screenshot [--key <[ComponentType::]keyName>] [--details]\n"
                      "  screenshot --approve <[ComponentType::]keyName>\n"
                      "  manualshots <folder>\n"
                      "  nulltest <test-case.json> [--index <n>] [--details]\n"
                      "  nulltest <test-case.json> --approve <n>\n"
                      "  nulltest --write-default-preset <path>\n"
                      "  bench <cases.json> [--index <n>] [--repetitions <n>] [--compare <baseline.json>] [--record <baseline.json>]\n";
    }
}

/**
    Entry point for the test executable: dispatches on the first argument to one of four suites.

    Initialises JUCE's GUI subsystem for the whole run, which the screenshot suite needs in order to
    snapshot components -- no window is ever opened. Returns the chosen suite's exit code, or 1 for
    a missing or unrecognised subcommand.
*/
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

    if (args[0] == "manualshots")
        return runManualShots(args);

    if (args[0] == "bench")
        return runBenchmark(args);

    std::cout << "Unknown subcommand: " << args[0] << "\n\n";
    printUsage();
    return 1;
}
