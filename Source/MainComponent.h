#pragma once
#include <JuceHeader.h>
#include "AudioEngine.h"
#include "PluginCatalog.h"

struct TrackStrip final : public juce::Component
{
    TrackStrip();
    void resized() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override { if (onSelect) onSelect(); }

    juce::Label name;
    juce::TextButton mute { "M" }, solo { "S" };
    juce::Slider volume, pan;
    bool selected = false;
    std::function<void()> onSelect;
};

class MainComponent final : public juce::Component, private juce::Timer
{
public:
    MainComponent();
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    void timerCallback() override;
    void addTrack();
    void rebuildStrips();
    void layoutStrips();
    void selectTrack(int);
    void togglePlay();
    void importAudio();
    bool loadClip(const juce::File&, Clip&);
    void saveProject();
    void openProject();
    void exportWav();
    void scanPlugins();
    void choose(const juce::String& title, const juce::String& pattern, int flags,
                std::function<void(juce::File)>);

    AudioEngine engine;
    PluginCatalog pluginCatalog;
    juce::AudioFormatManager audioFormats;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::TextButton addButton { "+ Track" }, importButton { "Import" }, playButton { "Play" },
        rewindButton { "|<" }, openButton { "Open" }, saveButton { "Save" },
        exportButton { "Export WAV" }, scanButton { "Scan Plugins" };
    juce::Slider master;
    juce::Label status;
    juce::Component stripArea;
    juce::OwnedArray<TrackStrip> strips;

    int selectedTrack = 0, selectedClip = -1, dragTrack = -1;
    double dragStart = 0.0, pixelsPerSecond = 80.0, scrollSeconds = 0.0;
    int scrollY = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
