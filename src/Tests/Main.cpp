#include <JuceHeader.h>

#include <iostream>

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

    void printUsage()
    {
        std::cout << "Usage: Addictive_Tests <subcommand> [options]\n"
                      "  unittest [--filter <name>]\n";
    }
}

// Subcommand dispatch grows here as each system is built:
// nulltest (docs/plans/2026-07-04_testing-system.md §5) and screenshot (§6) land in later steps.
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

    std::cout << "Unknown subcommand: " << args[0] << "\n\n";
    printUsage();
    return 1;
}
