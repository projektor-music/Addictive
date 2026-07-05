#include <JuceHeader.h>

// Subcommand dispatch (unittest / nulltest / screenshot) lands here in a later step
// (docs/plans/2026-07-04_testing-system.md §4, §8). For now this only proves the
// Addictive_Tests target builds and links against Addictive correctly.
int main(int argc, char* argv[])
{
    juce::ignoreUnused(argc, argv);
    return 0;
}
