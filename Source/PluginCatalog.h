#pragma once
#include <JuceHeader.h>

// Enumerates supported plug-in formats and scans user-selected folders.
// AU is available on macOS; VST3 is available on macOS and Windows.
class PluginCatalog
{
public:
    PluginCatalog();

    juce::StringArray getSupportedFormats() const;
    void scanFolder(const juce::File& folder);
    const juce::KnownPluginList& getKnownPlugins() const noexcept { return knownPlugins; }
    juce::String getLastScanMessage() const { return lastScanMessage; }

private:
    juce::AudioPluginFormatManager formats;
    juce::KnownPluginList knownPlugins;
    juce::String lastScanMessage;
};
