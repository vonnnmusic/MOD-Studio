#include "MainComponent.h"

namespace
{
    const juce::Colour background (0xff111318), panel (0xff1b1f27), gold (0xffc9a86a), muted (0xff9ba3b2);
    constexpr int topH = 56, rulerH = 28, rowH = 92, stripW = 220, footerH = 28;
}

TrackStrip::TrackStrip()
{
    name.setEditable(false, true);
    addAndMakeVisible(name);
    for (auto* b : { &mute, &solo })
    {
        b->setClickingTogglesState(true);
        b->setColour(juce::TextButton::buttonOnColourId, gold);
        addAndMakeVisible(b);
    }
    volume.setRange(0.0, 1.5, 0.01);
    pan.setRange(-1.0, 1.0, 0.01);
    for (auto* s : { &volume, &pan })
    {
        s->setSliderStyle(juce::Slider::LinearHorizontal);
        s->setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible(s);
    }
    volume.setTooltip("Volume");
    pan.setTooltip("Pan");
}

void TrackStrip::resized()
{
    auto area = getLocalBounds().reduced(8, 6);
    auto top = area.removeFromTop(26);
    solo.setBounds(top.removeFromRight(30));
    mute.setBounds(top.removeFromRight(34).withTrimmedRight(4));
    name.setBounds(top);
    volume.setBounds(area.removeFromTop(26));
    pan.setBounds(area.removeFromTop(26));
}

void TrackStrip::paint(juce::Graphics& g)
{
    g.fillAll(selected ? panel.brighter(0.15f) : panel);
    g.setColour(background);
    g.drawHorizontalLine(getHeight() - 1, 0.0f, (float) getWidth());
}

MainComponent::MainComponent()
{
    audioFormats.registerBasicFormats();
    for (auto* b : { &addButton, &importButton, &rewindButton, &playButton, &openButton,
                     &saveButton, &exportButton, &scanButton })
        addAndMakeVisible(b);

    addButton.onClick = [this] { addTrack(); };
    importButton.onClick = [this] { importAudio(); };
    playButton.onClick = [this] { togglePlay(); };
    rewindButton.onClick = [this] { engine.position = 0.0; scrollSeconds = 0.0; repaint(); };
    openButton.onClick = [this] { openProject(); };
    saveButton.onClick = [this] { saveProject(); };
    exportButton.onClick = [this] { exportWav(); };
    scanButton.onClick = [this] { scanPlugins(); };

    master.setRange(0.0, 1.0, 0.01);
    master.setValue(engine.masterGain.load());
    master.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    master.onValueChange = [this] { engine.masterGain = (float) master.getValue(); };
    addAndMakeVisible(master);

    status.setColour(juce::Label::textColourId, muted);
    status.setText("Space: play/stop   Delete: remove clip   Cmd/Ctrl + wheel: zoom   "
                   "Double-click a track name to rename", juce::dontSendNotification);
    addAndMakeVisible(status);
    addAndMakeVisible(stripArea);

    setWantsKeyboardFocus(true);
    for (int i = 0; i < 4; ++i) addTrack();
    selectTrack(0);
    startTimerHz(30);
}

void MainComponent::addTrack()
{
    {
        const juce::ScopedLock guard(engine.lock);
        Track t;
        t.name = "Track " + juce::String((int) engine.tracks.size() + 1);
        engine.tracks.push_back(std::move(t));
    }
    rebuildStrips();
}

void MainComponent::rebuildStrips()
{
    strips.clear();
    for (int i = 0; i < (int) engine.tracks.size(); ++i)
    {
        auto* s = strips.add(new TrackStrip());
        const auto& t = engine.tracks[(size_t) i];
        s->name.setText(t.name, juce::dontSendNotification);
        s->volume.setValue(t.gain, juce::dontSendNotification);
        s->pan.setValue(t.pan, juce::dontSendNotification);
        s->mute.setToggleState(t.mute, juce::dontSendNotification);
        s->solo.setToggleState(t.solo, juce::dontSendNotification);

        auto update = [this, i, s]
        {
            const juce::ScopedLock guard(engine.lock);
            auto& track = engine.tracks[(size_t) i];
            track.name = s->name.getText();
            track.gain = (float) s->volume.getValue();
            track.pan = (float) s->pan.getValue();
            track.mute = s->mute.getToggleState();
            track.solo = s->solo.getToggleState();
        };
        s->name.onTextChange = update;
        s->volume.onValueChange = update;
        s->pan.onValueChange = update;
        s->mute.onClick = update;
        s->solo.onClick = update;
        s->onSelect = [this, i] { selectTrack(i); };
        stripArea.addAndMakeVisible(s);
    }
    layoutStrips();
    selectTrack(juce::jlimit(0, juce::jmax(0, strips.size() - 1), selectedTrack));
}

void MainComponent::layoutStrips()
{
    for (int i = 0; i < strips.size(); ++i)
        strips[i]->setBounds(0, i * rowH - scrollY, stripW, rowH);
}

void MainComponent::selectTrack(int index)
{
    selectedTrack = index;
    selectedClip = -1;
    for (int i = 0; i < strips.size(); ++i)
    {
        strips[i]->selected = i == index;
        strips[i]->repaint();
    }
    repaint();
}

void MainComponent::resized()
{
    auto area = getLocalBounds();
    auto top = area.removeFromTop(topH).reduced(10, 12);
    for (auto* b : { &addButton, &importButton, &rewindButton, &playButton, &openButton,
                     &saveButton, &exportButton, &scanButton })
        b->setBounds(top.removeFromLeft(b == &rewindButton ? 44 : 104).withTrimmedRight(6));
    master.setBounds(top.removeFromRight(180));
    status.setBounds(area.removeFromBottom(footerH));
    area.removeFromTop(rulerH);
    stripArea.setBounds(area.removeFromLeft(stripW));
    layoutStrips();
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(background);
    const juce::Rectangle<int> timeline(stripW, topH, getWidth() - stripW, getHeight() - topH - footerH);
    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(timeline);

    for (int s = (int) scrollSeconds; s < scrollSeconds + timeline.getWidth() / pixelsPerSecond; ++s)
    {
        const int x = stripW + juce::roundToInt((s - scrollSeconds) * pixelsPerSecond);
        g.setColour(panel.brighter(0.1f));
        g.drawVerticalLine(x, (float) topH, (float) timeline.getBottom());
        g.setColour(muted);
        if (pixelsPerSecond > 30 || s % 5 == 0)
            g.drawText(juce::String(s) + "s", x + 4, topH, 40, rulerH, juce::Justification::left);
    }

    g.reduceClipRegion(timeline.withTrimmedTop(rulerH));
    for (int i = 0; i < (int) engine.tracks.size(); ++i)
    {
        const int y = topH + rulerH + i * rowH - scrollY;
        g.setColour(panel.brighter(0.1f));
        g.drawHorizontalLine(y + rowH - 1, (float) stripW, (float) getWidth());

        const auto& clips = engine.tracks[(size_t) i].clips;
        for (int c = 0; c < (int) clips.size(); ++c)
        {
            const auto& clip = clips[(size_t) c];
            const int x = stripW + juce::roundToInt((clip.start - scrollSeconds) * pixelsPerSecond);
            const int w = juce::jmax(2, juce::roundToInt(clip.length() * pixelsPerSecond));
            const juce::Rectangle<int> box(x, y + 4, w, rowH - 8);
            const bool chosen = i == selectedTrack && c == selectedClip;
            g.setColour(gold.withAlpha(chosen ? 0.55f : 0.3f));
            g.fillRect(box);

            // Waveform, drawn only for the visible pixels.
            g.setColour(gold);
            const int total = clip.audio->getNumSamples();
            for (int px = juce::jmax(x, stripW); px < juce::jmin(x + w, getWidth()); ++px)
            {
                const int from = juce::jlimit(0, total - 1, (int) ((px - x) / pixelsPerSecond * clip.sourceRate));
                const int count = juce::jlimit(1, total - from, (int) (clip.sourceRate / pixelsPerSecond));
                const float peak = clip.audio->getMagnitude(0, from, count) * (box.getHeight() / 2);
                g.drawVerticalLine(px, box.getCentreY() - peak, box.getCentreY() + peak + 1.0f);
            }
            g.setColour(juce::Colours::white);
            g.drawText(clip.file.getFileName(), box.reduced(5, 2), juce::Justification::topLeft);
        }
    }
    g.setColour(juce::Colours::white);
    const float head = stripW + (float) ((engine.position.load() - scrollSeconds) * pixelsPerSecond);
    g.fillRect(head, (float) topH, 2.0f, (float) timeline.getHeight());
}

void MainComponent::mouseDown(const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    dragTrack = -1;
    if (e.x < stripW || e.y < topH) return;
    const double time = scrollSeconds + (e.x - stripW) / pixelsPerSecond;
    if (e.y < topH + rulerH) { engine.position = time; repaint(); return; }

    const int row = (e.y - topH - rulerH + scrollY) / rowH;
    if (row >= (int) engine.tracks.size()) return;
    selectTrack(row);
    const auto& clips = engine.tracks[(size_t) row].clips;
    for (int c = (int) clips.size(); --c >= 0;)
        if (time >= clips[(size_t) c].start && time < clips[(size_t) c].start + clips[(size_t) c].length())
        {
            selectedClip = c;
            dragTrack = row;
            dragStart = clips[(size_t) c].start;
            break;
        }
}

void MainComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (dragTrack < 0 || selectedClip < 0) return;
    const juce::ScopedLock guard(engine.lock);
    engine.tracks[(size_t) dragTrack].clips[(size_t) selectedClip].start =
        juce::jmax(0.0, dragStart + e.getDistanceFromDragStartX() / pixelsPerSecond);
    repaint();
}

void MainComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (e.mods.isCommandDown())
        pixelsPerSecond = juce::jlimit(10.0, 400.0, pixelsPerSecond * (1.0 + wheel.deltaY));
    else
    {
        scrollSeconds = juce::jmax(0.0, scrollSeconds - wheel.deltaX * 400.0 / pixelsPerSecond);
        const int maxY = juce::jmax(0, strips.size() * rowH - stripArea.getHeight());
        scrollY = juce::jlimit(0, maxY, scrollY - juce::roundToInt(wheel.deltaY * 200.0f));
        layoutStrips();
    }
    repaint();
}

bool MainComponent::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey) { togglePlay(); return true; }
    if ((key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey) && selectedClip >= 0)
    {
        const juce::ScopedLock guard(engine.lock);
        auto& clips = engine.tracks[(size_t) selectedTrack].clips;
        clips.erase(clips.begin() + selectedClip);
        selectedClip = dragTrack = -1;
        repaint();
        return true;
    }
    return false;
}

void MainComponent::togglePlay() { engine.playing = ! engine.playing.load(); }

void MainComponent::timerCallback()
{
    const bool playing = engine.playing.load();
    playButton.setButtonText(playing ? "Stop" : "Play");
    if (! playing) return;
    const double width = (getWidth() - stripW) / pixelsPerSecond;
    const double now = engine.position.load();
    if (now > scrollSeconds + width || now < scrollSeconds) scrollSeconds = now;
    repaint();
}

void MainComponent::choose(const juce::String& title, const juce::String& pattern, int flags,
                           std::function<void(juce::File)> then)
{
    chooser = std::make_unique<juce::FileChooser>(title, juce::File(), pattern);
    chooser->launchAsync(flags, [then](const juce::FileChooser& fc)
    {
        if (fc.getResult() != juce::File()) then(fc.getResult());
    });
}

bool MainComponent::loadClip(const juce::File& file, Clip& clip)
{
    std::unique_ptr<juce::AudioFormatReader> reader(audioFormats.createReaderFor(file));
    // Whole file is held in memory, so cap it at 50 million samples per channel.
    if (reader == nullptr || reader->lengthInSamples < 2 || reader->lengthInSamples > 50000000)
        return false;
    const int length = (int) reader->lengthInSamples;
    auto audio = std::make_shared<juce::AudioBuffer<float>>(juce::jmin(2, (int) reader->numChannels), length);
    reader->read(audio.get(), 0, length, 0, true, true);
    clip.file = file;
    clip.audio = audio;
    clip.sourceRate = reader->sampleRate;
    return true;
}

void MainComponent::importAudio()
{
    choose("Import audio", audioFormats.getWildcardForAllFormats(),
           juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
           [this](juce::File file)
    {
        Clip clip;
        if (engine.tracks.empty() || ! loadClip(file, clip))
        {
            status.setText("Could not import " + file.getFileName(), juce::dontSendNotification);
            return;
        }
        clip.start = engine.position.load();
        const juce::ScopedLock guard(engine.lock);
        engine.tracks[(size_t) selectedTrack].clips.push_back(clip);
        repaint();
    });
}

void MainComponent::saveProject()
{
    choose("Save project", "*.modstudio",
           juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
               | juce::FileBrowserComponent::warnAboutOverwriting,
           [this](juce::File file)
    {
        juce::XmlElement root("MODSTUDIO");
        root.setAttribute("master", (double) engine.masterGain.load());
        for (auto& t : engine.tracks)
        {
            auto* track = root.createNewChildElement("TRACK");
            track->setAttribute("name", t.name);
            track->setAttribute("gain", (double) t.gain);
            track->setAttribute("pan", (double) t.pan);
            track->setAttribute("mute", t.mute);
            track->setAttribute("solo", t.solo);
            for (auto& c : t.clips)
            {
                auto* clip = track->createNewChildElement("CLIP");
                clip->setAttribute("file", c.file.getFullPathName());
                clip->setAttribute("start", c.start);
            }
        }
        const bool ok = root.writeTo(file.withFileExtension("modstudio"));
        status.setText(ok ? "Project saved." : "Save failed.", juce::dontSendNotification);
    });
}

void MainComponent::openProject()
{
    choose("Open project", "*.modstudio",
           juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
           [this](juce::File file)
    {
        auto root = juce::parseXML(file);
        if (root == nullptr || ! root->hasTagName("MODSTUDIO"))
        {
            status.setText("Not a MOD Studio project.", juce::dontSendNotification);
            return;
        }
        std::vector<Track> loaded;
        int missing = 0;
        for (auto* track : root->getChildWithTagNameIterator("TRACK"))
        {
            Track t;
            t.name = track->getStringAttribute("name");
            t.gain = (float) track->getDoubleAttribute("gain", 0.8);
            t.pan = (float) track->getDoubleAttribute("pan");
            t.mute = track->getBoolAttribute("mute");
            t.solo = track->getBoolAttribute("solo");
            for (auto* item : track->getChildWithTagNameIterator("CLIP"))
            {
                Clip c;
                if (! loadClip(juce::File(item->getStringAttribute("file")), c)) { ++missing; continue; }
                c.start = item->getDoubleAttribute("start");
                t.clips.push_back(c);
            }
            loaded.push_back(std::move(t));
        }
        engine.playing = false;
        engine.position = 0.0;
        {
            const juce::ScopedLock guard(engine.lock);
            engine.tracks = std::move(loaded);
        }
        master.setValue(root->getDoubleAttribute("master", 0.8));
        selectedTrack = 0;
        dragTrack = -1;
        scrollY = 0;
        scrollSeconds = 0.0;
        rebuildStrips();
        status.setText(missing == 0 ? juce::String("Project opened.")
                                    : juce::String(missing) + " audio file(s) missing. Saving now would drop them.",
                       juce::dontSendNotification);
    });
}

void MainComponent::exportWav()
{
    choose("Export mix", "*.wav",
           juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
               | juce::FileBrowserComponent::warnAboutOverwriting,
           [this](juce::File chosen)
    {
        const double rate = 44100.0;
        const auto total = (juce::int64) (engine.getEndTime() * rate);
        if (total == 0) { status.setText("Nothing to export.", juce::dontSendNotification); return; }

        const auto file = chosen.withFileExtension("wav");
        juce::TemporaryFile temp(file);
        juce::WavAudioFormat wav;
        auto stream = temp.getFile().createOutputStream();
        std::unique_ptr<juce::AudioFormatWriter> writer;
        if (stream != nullptr)
            writer.reset(wav.createWriterFor(stream.get(), rate, 2, 24, {}, 0));
        if (writer == nullptr) { status.setText("Export failed.", juce::dontSendNotification); return; }
        stream.release(); // the writer now owns it

        juce::AudioBuffer<float> block(2, 4096);
        bool ok = true;
        for (juce::int64 done = 0; ok && done < total; done += 4096)
        {
            const int num = (int) juce::jmin((juce::int64) 4096, total - done);
            block.clear();
            engine.render(block, 0, num, done / rate, rate);
            ok = writer->writeFromAudioSampleBuffer(block, 0, num);
        }
        writer.reset();
        ok = ok && temp.overwriteTargetFileWithTemporary();
        status.setText(ok ? "Exported " + file.getFileName() : juce::String("Export failed."),
                       juce::dontSendNotification);
    });
}

void MainComponent::scanPlugins()
{
    choose("Choose a plug-in folder", "*",
           juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
           [this](juce::File folder)
    {
        pluginCatalog.scanFolder(folder);
        status.setText(pluginCatalog.getLastScanMessage(), juce::dontSendNotification);
    });
}
