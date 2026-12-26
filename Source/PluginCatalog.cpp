#include "PluginCatalog.h"

PluginCatalog::PluginCatalog()
{
    formats.addDefaultFormats();
}

juce::StringArray PluginCatalog::getSupportedFormats() const
{
    juce::StringArray result;
    for (int i = 0; i < formats.getNumFormats(); ++i)
        result.add(formats.getFormat(i)->getName());
    return result;
}

void PluginCatalog::scanFolder(const juce::File& folder)
{
    if (!folder.isDirectory())
    {
        lastScanMessage = "Choose a valid plug-in folder.";
        return;
    }

    juce::FileSearchPath searchPath;
    searchPath.add(folder);
    const int before = knownPlugins.getNumTypes();

    for (int i = 0; i < formats.getNumFormats(); ++i)
    {
        juce::PluginDirectoryScanner scanner(knownPlugins, *formats.getFormat(i), searchPath, true, juce::File());
        juce::String name;
        while (scanner.scanNextFile(true, name)) {}
    }

    lastScanMessage = "Scan complete. New plug-ins found: " + juce::String(knownPlugins.getNumTypes() - before);
}
