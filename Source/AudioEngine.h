#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <memory>
#include <vector>

struct Clip
{
    juce::File file;
    std::shared_ptr<const juce::AudioBuffer<float>> audio;
    double sourceRate = 44100.0;
    double start = 0.0; // seconds on the timeline
    double length() const { return audio->getNumSamples() / sourceRate; }
};

struct Track
{
    juce::String name;
    std::vector<Clip> clips;
    float gain = 0.8f, pan = 0.0f;
    bool mute = false, solo = false;
};

class AudioEngine final : public juce::AudioAppComponent
{
public:
    AudioEngine();
    ~AudioEngine() override;
    void prepareToPlay(int, double sampleRate) override { deviceRate = sampleRate; }
    void getNextAudioBlock(const juce::AudioSourceChannelInfo&) override;
    void releaseResources() override {}

    // Adds the mix, starting at 'time' seconds, into a stereo (or mono) buffer.
    void render(juce::AudioBuffer<float>&, int offset, int num, double time, double rate) const;
    double getEndTime() const;

    // Only the message thread edits tracks, and it holds 'lock' while doing so.
    std::vector<Track> tracks;
    juce::CriticalSection lock;
    std::atomic<bool> playing { false };
    std::atomic<double> position { 0.0 };
    std::atomic<float> masterGain { 0.8f };

private:
    double deviceRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEngine)
};
