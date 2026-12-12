#include "PluginProcessor.h"
#include "PluginEditor.h"

MultiPolyWaveEditorAudioProcessorEditor::MultiPolyWaveEditorAudioProcessorEditor(
    MultiPolyWaveEditorAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(840, 480);

    addAndMakeVisible(importButton);
    addAndMakeVisible(exportButton);
    addAndMakeVisible(pitchSliceToggle);
    addAndMakeVisible(autoApplyToggle);
    addAndMakeVisible(filterGroupLabel);
    addAndMakeVisible(filterGroupBox);
    addAndMakeVisible(instrumentSelectionLabel);
    addAndMakeVisible(instrumentSelectionBox);
    addAndMakeVisible(frameSizeLabel);
    addAndMakeVisible(frameSizeBox);
    addAndMakeVisible(frameScrubSlider);
    addAndMakeVisible(frameCountSlider);
    addAndMakeVisible(frameScrubLabel);
    addAndMakeVisible(frameCountLabel);
    addAndMakeVisible(statusLabel);

    filterGroupBox.addItem("All Instruments", 1);
    filterGroupBox.addItem("Korg Only", 2);
    filterGroupBox.addItem("Soft Synths", 3);
    filterGroupBox.addItem("Hardware / Euro", 4);
    filterGroupBox.setSelectedId(1, juce::dontSendNotification);
    filterGroupBox.onChange = [this]()
    {
        rebuildInstrumentList(instrumentSelectionBox.getSelectedId());
        syncStatusWithSelection();
    };

    autoApplyToggle.setToggleState(true, juce::dontSendNotification);
    autoApplyToggle.onClick = [this]()
    {
        if (autoApplyToggle.getToggleState())
            applySelectedInstrument(true);
        else
            syncStatusWithSelection();
    };

    rebuildInstrumentList(static_cast<int>(multipoly::InstrumentSelection::KorgMultiPoly));
    instrumentSelectionBox.onChange = [this]()
    {
        if (autoApplyToggle.getToggleState())
            applySelectedInstrument(true);
        else
            syncStatusWithSelection();
    };

    const int sizes[] = { 128, 256, 512, 1024, 2048, 4096 };
    for (int sz : sizes)
        frameSizeBox.addItem(juce::String(sz) + " samples/frame", sz);

    frameSizeBox.setSelectedId(audioProcessor.getWavetableBuffer().getSamplesPerFrame(), juce::dontSendNotification);
    frameSizeBox.onChange = [this]()
    {
        const int selectedSize = frameSizeBox.getSelectedId();
        if (selectedSize > 0)
        {
            audioProcessor.getWavetableBuffer().setSamplesPerFrame(selectedSize, false);
            const auto currentSel = static_cast<multipoly::InstrumentSelection>(instrumentSelectionBox.getSelectedId());
            const auto& spec = multipoly::getInstrumentPresetSpec(currentSel);
            if (currentSel != multipoly::InstrumentSelection::Custom && spec.samplesPerFrame != selectedSize)
                rebuildInstrumentList(static_cast<int>(multipoly::InstrumentSelection::Custom));
            syncStatusWithSelection();
            repaint();
        }
    };

    pitchSliceToggle.setToggleState(audioProcessor.pitchCycleSlicing.load(), juce::dontSendNotification);
    pitchSliceToggle.onClick = [this]()
    {
        audioProcessor.pitchCycleSlicing.store(pitchSliceToggle.getToggleState(), std::memory_order_relaxed);
    };

    frameScrubSlider.setRange(0.0, 1.0, 0.001);
    frameScrubSlider.setValue(audioProcessor.framePosition.load(), juce::dontSendNotification);
    frameScrubSlider.onValueChange = [this]()
    {
        const double val = frameScrubSlider.getValue();
        audioProcessor.framePosition.store(static_cast<float>(val), std::memory_order_relaxed);
        const int active = audioProcessor.getWavetableBuffer().getNumActiveFrames();
        audioProcessor.previewFrameIndex.store(
            static_cast<int>(std::round(val * static_cast<double>(std::max(0, active - 1)))),
            std::memory_order_relaxed);
        repaint();
    };

    frameCountSlider.setRange(1.0, static_cast<double>(multipoly::kMaxFrames), 1.0);
    frameCountSlider.setValue(static_cast<double>(audioProcessor.getWavetableBuffer().getNumActiveFrames()),
                                juce::dontSendNotification);
    frameCountSlider.onValueChange = [this]()
    {
        audioProcessor.getWavetableBuffer().setNumActiveFrames(static_cast<int>(frameCountSlider.getValue()));
        syncStatusWithSelection();
        repaint();
    };

    importButton.onClick = [this]() { handleImport(); };
    exportButton.onClick = [this]() { handleExport(); };
    syncStatusWithSelection();
}

void MultiPolyWaveEditorAudioProcessorEditor::rebuildInstrumentList(int preferredIdToKeep)
{
    const int filterId = filterGroupBox.getSelectedId();
    instrumentSelectionBox.clear(juce::dontSendNotification);

    int firstAddedId = 0;
    bool keptPreferred = false;

    for (const auto& spec : multipoly::kInstrumentPresets)
    {
        bool matches = true;
        if (filterId == 2)
            matches = (juce::String(spec.category) == "Korg" || spec.id == multipoly::InstrumentSelection::Custom);
        else if (filterId == 3)
            matches = (juce::String(spec.category) == "Soft Synth" || spec.id == multipoly::InstrumentSelection::Custom);
        else if (filterId == 4)
            matches = (juce::String(spec.category) == "Hardware / Euro" || spec.id == multipoly::InstrumentSelection::Custom);

        if (matches)
        {
            const int id = static_cast<int>(spec.id);
            instrumentSelectionBox.addItem(spec.name, id);
            if (firstAddedId == 0)
                firstAddedId = id;
            if (id == preferredIdToKeep)
                keptPreferred = true;
        }
    }

    if (keptPreferred)
        instrumentSelectionBox.setSelectedId(preferredIdToKeep, juce::dontSendNotification);
    else if (firstAddedId != 0)
        instrumentSelectionBox.setSelectedId(firstAddedId, juce::dontSendNotification);
}

void MultiPolyWaveEditorAudioProcessorEditor::applySelectedInstrument(bool applyFrameCount)
{
    const int id = instrumentSelectionBox.getSelectedId();
    if (id <= 0)
        return;

    const auto sel = static_cast<multipoly::InstrumentSelection>(id);
    const auto& spec = multipoly::getInstrumentPresetSpec(sel);

    if (sel != multipoly::InstrumentSelection::Custom)
    {
        frameSizeBox.setSelectedId(spec.samplesPerFrame, juce::sendNotification);
        if (applyFrameCount)
        {
            const int cappedFrames = std::clamp(spec.recommendedMaxFrames, 1, multipoly::kMaxFrames);
            frameCountSlider.setValue(static_cast<double>(cappedFrames), juce::sendNotification);
        }
    }

    syncStatusWithSelection();
}

void MultiPolyWaveEditorAudioProcessorEditor::syncStatusWithSelection()
{
    const int id = instrumentSelectionBox.getSelectedId();
    const auto sel = (id > 0) ? static_cast<multipoly::InstrumentSelection>(id)
                              : multipoly::InstrumentSelection::KorgMultiPoly;
    const auto& spec = multipoly::getInstrumentPresetSpec(sel);
    const int spf = audioProcessor.getWavetableBuffer().getSamplesPerFrame();
    const int active = audioProcessor.getWavetableBuffer().getNumActiveFrames();

    statusLabel.setText(juce::String(spec.name) + " | " + juce::String(spf) +
                        " spf x " + juce::String(active) + " frames (" + juce::String(spec.notes) + ")",
                        juce::dontSendNotification);
}

juce::Rectangle<int> MultiPolyWaveEditorAudioProcessorEditor::getWaveBounds() const noexcept
{
    return juce::Rectangle<int>(24, 152, getWidth() - 48, 190);
}

void MultiPolyWaveEditorAudioProcessorEditor::applyDrawAtPoint(juce::Point<float> pt, bool isStart)
{
    const auto bounds = getWaveBounds().toFloat();
    if (!bounds.contains(pt.x, pt.y) && !isDrawingWave)
        return;

    const int spf = audioProcessor.getWavetableBuffer().getSamplesPerFrame();
    const float normX = std::clamp((pt.x - bounds.getX()) / std::max(1.0f, bounds.getWidth()), 0.0f, 1.0f);
    const float normY = std::clamp(1.0f - ((pt.y - bounds.getY()) / std::max(1.0f, bounds.getHeight())), 0.0f, 1.0f);
    const int sampleIdx = std::clamp(static_cast<int>(std::round(normX * static_cast<float>(spf - 1))),
                                     0, spf - 1);
    const float val = normY * 2.0f - 1.0f;
    const int frameIdx = audioProcessor.previewFrameIndex.load(std::memory_order_relaxed);

    if (isStart)
    {
        audioProcessor.getWavetableBuffer().setSampleAtFrame(frameIdx, sampleIdx, val);
    }
    else
    {
        audioProcessor.getWavetableBuffer().drawLineInFrame(frameIdx, lastDrawSample, lastDrawValue, sampleIdx, val);
    }

    lastDrawSample = sampleIdx;
    lastDrawValue = val;
    repaint();
}

void MultiPolyWaveEditorAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    if (getWaveBounds().contains(e.getPosition()))
    {
        isDrawingWave = true;
        applyDrawAtPoint(e.position, true);
    }
}

void MultiPolyWaveEditorAudioProcessorEditor::mouseDrag(const juce::MouseEvent& e)
{
    if (isDrawingWave)
    {
        applyDrawAtPoint(e.position, false);
    }
}

void MultiPolyWaveEditorAudioProcessorEditor::handleImport()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Select a WAV or Audio File to Slice into Wavetables",
        juce::File::getSpecialLocation(juce::File::userMusicDirectory),
        "*.wav;*.aif;*.aiff;*.flac");

    const int desiredFrames = static_cast<int>(frameCountSlider.getValue());
    const bool usePitch = pitchSliceToggle.getToggleState();
    fileChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, desiredFrames, usePitch](const juce::FileChooser& chooser)
        {
            const auto selected = chooser.getResult();
            if (!selected.existsAsFile())
                return;

            juce::String err;
            if (audioProcessor.getWavetableBuffer().importAudioFile(selected, desiredFrames, usePitch, err))
            {
                syncStatusWithSelection();
            }
            else
            {
                statusLabel.setText("Import error: " + err, juce::dontSendNotification);
            }
            repaint();
        });
}

void MultiPolyWaveEditorAudioProcessorEditor::handleExport()
{
    const int spf = audioProcessor.getWavetableBuffer().getSamplesPerFrame();
    fileChooser = std::make_unique<juce::FileChooser>(
        "Export Wavetable (16-bit Mono WAV)",
        juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
            .getChildFile("Wavetable_" + juce::String(spf) + "spf.wav"),
        "*.wav");

    fileChooser->launchAsync(
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& chooser)
        {
            const auto target = chooser.getResult();
            if (target == juce::File {})
                return;

            juce::String err;
            if (audioProcessor.getWavetableBuffer().exportWavetableWav(target, 48000.0, err))
            {
                statusLabel.setText("Exported WAV: " + target.getFullPathName(),
                                    juce::dontSendNotification);
            }
            else
            {
                statusLabel.setText("Export error: " + err, juce::dontSendNotification);
            }
        });
}

void MultiPolyWaveEditorAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff12151c));

    auto waveBounds = getWaveBounds();
    g.setColour(juce::Colour(0xff1b212c));
    g.fillRect(waveBounds);
    g.setColour(juce::Colour(0xff2c3648));
    g.drawRect(waveBounds, 1);

    const float midY = static_cast<float>(waveBounds.getCentreY());
    g.setColour(juce::Colour(0xff38465e));
    g.drawHorizontalLine(static_cast<int>(midY),
                         static_cast<float>(waveBounds.getX()),
                         static_cast<float>(waveBounds.getRight()));

    const int spf = audioProcessor.getWavetableBuffer().getSamplesPerFrame();
    const int frameIdx = audioProcessor.previewFrameIndex.load(std::memory_order_relaxed);
    const auto& frameData = audioProcessor.getWavetableBuffer().getFrame(frameIdx);

    juce::Path wavePath;
    const float w = static_cast<float>(waveBounds.getWidth());
    const float halfH = static_cast<float>(waveBounds.getHeight()) * 0.45f;

    for (int i = 0; i < spf; ++i)
    {
        const float x = static_cast<float>(waveBounds.getX()) +
                        (static_cast<float>(i) / static_cast<float>(std::max(1, spf - 1))) * w;
        const float y = midY - (frameData[static_cast<size_t>(i)] * halfH);
        if (i == 0)
            wavePath.startNewSubPath(x, y);
        else
            wavePath.lineTo(x, y);
    }

    g.setColour(juce::Colour(0xff38bdf8));
    g.strokePath(wavePath, juce::PathStrokeType(2.0f));
}

void MultiPolyWaveEditorAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(24);
    auto row1 = area.removeFromTop(32);

    importButton.setBounds(row1.removeFromLeft(110));
    row1.removeFromLeft(8);
    exportButton.setBounds(row1.removeFromLeft(115));
    row1.removeFromLeft(8);
    pitchSliceToggle.setBounds(row1.removeFromLeft(140));
    row1.removeFromLeft(8);
    autoApplyToggle.setBounds(row1.removeFromLeft(185));
    row1.removeFromLeft(10);
    statusLabel.setBounds(row1);

    area.removeFromTop(8);
    auto row2 = area.removeFromTop(48);

    auto grpCol = row2.removeFromLeft(155);
    filterGroupLabel.setBounds(grpCol.removeFromTop(18));
    filterGroupBox.setBounds(grpCol);

    row2.removeFromLeft(12);

    auto selCol = row2.removeFromLeft(305);
    instrumentSelectionLabel.setBounds(selCol.removeFromTop(18));
    instrumentSelectionBox.setBounds(selCol);

    row2.removeFromLeft(12);

    auto sizeCol = row2.removeFromLeft(205);
    frameSizeLabel.setBounds(sizeCol.removeFromTop(18));
    frameSizeBox.setBounds(sizeCol);

    area.removeFromTop(214);

    auto controls = area.removeFromTop(64);
    auto scrubArea = controls.removeFromLeft(controls.getWidth() / 2).reduced(4);
    frameScrubLabel.setBounds(scrubArea.removeFromTop(20));
    frameScrubSlider.setBounds(scrubArea);

    auto countArea = controls.reduced(4);
    frameCountLabel.setBounds(countArea.removeFromTop(20));
    frameCountSlider.setBounds(countArea);
}
