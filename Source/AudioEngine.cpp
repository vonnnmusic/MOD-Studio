#include "AudioEngine.h"

AudioEngine::AudioEngine() { setAudioChannels(0, 2); }
AudioEngine::~AudioEngine() { shutdownAudio(); }

void AudioEngine::render(juce::AudioBuffer<float>& out, int offset, int num, double time, double rate) const
{
    bool anySolo = false;
    for (auto& t : tracks) anySolo = anySolo || t.solo;
    const float master = masterGain.load();

    for (auto& t : tracks)
    {
        if (t.mute || (anySolo && ! t.solo)) continue;

        for (auto& c : t.clips)
            for (int ch = 0; ch < out.getNumChannels(); ++ch)
            {
                const float side = ch == 0 ? juce::jmin(1.0f, 1.0f - t.pan) : juce::jmin(1.0f, 1.0f + t.pan);
                const int sourceChannel = juce::jmin(ch, c.audio->getNumChannels() - 1);
                const float* in = c.audio->getReadPointer(sourceChannel);
                float* dest = out.getWritePointer(ch, offset);
                const int length = c.audio->getNumSamples();
                const double first = (time - c.start) * c.sourceRate;
                const double step = c.sourceRate / rate;

                for (int i = 0; i < num; ++i)
                {
                    const double p = first + i * step;
                    if (p < 0.0 || p >= length - 1) continue;
                    const int index = (int) p;
                    const float frac = (float) (p - index);
                    dest[i] += (in[index] + frac * (in[index + 1] - in[index])) * t.gain * side * master;
                }
            }
    }
}

double AudioEngine::getEndTime() const
{
    double end = 0.0;
    for (auto& t : tracks)
        for (auto& c : t.clips) end = juce::jmax(end, c.start + c.length());
    return end;
}

void AudioEngine::getNextAudioBlock(const juce::AudioSourceChannelInfo& info)
{
    info.clearActiveBufferRegion();
    if (! playing.load()) return;

    const juce::ScopedTryLock guard(lock);
    if (! guard.isLocked()) return;

    double time = position.load();
    render(*info.buffer, info.startSample, info.numSamples, time, deviceRate);
    // Keeps a seek made during this block instead of overwriting it.
    position.compare_exchange_strong(time, time + info.numSamples / deviceRate);
}
