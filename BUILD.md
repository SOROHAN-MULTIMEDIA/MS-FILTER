# Build instructions

The supplied Projucer project is the author's working Windows project, with source files preserved unchanged. The project expects JUCE modules at `../../JUCE/modules` relative to the project folder.

1. Obtain JUCE 9 (author reports 9.0.6) from https://juce.com/ or https://github.com/juce-framework/JUCE and install Visual Studio 2026 with Desktop development with C++ and a Windows SDK.
2. Open `MS Filter.jucer` in Projucer. Adjust module paths if your JUCE checkout is elsewhere. Confirm VST3 is enabled and the plugin version is 0.6.0 before building the public binary. Preserve plugin identifiers and parameter IDs.
3. Save and open the generated Visual Studio solution. Select Release / x64 and rebuild the MS Filter_VST3 target.
4. Locate the complete VST3 bundle in `Builds/VisualStudio2026/x64/Release/VST3` and install as described in README.

Generated build files are not included. Other platforms are not validated. The exact JUCE revision and its corresponding source must be identified and made available with the public binary under the applicable licence; retain dependency notices. Verify a clean build and test the final binary before release.
