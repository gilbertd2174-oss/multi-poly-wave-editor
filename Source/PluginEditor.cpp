#include "PluginProcessor.h"
#include "PluginEditor.h"

MultiPolyWaveEditorAudioProcessorEditor::MultiPolyWaveEditorAudioProcessorEditor(
    MultiPolyWaveEditorAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(740, 430);

    addAndMakeVisible(importButton);
    addAndMakeVisible(exportButton);
    addAndMakeVisible(pitchSliceToggle);
    addAndMakeVisible(frameScrubSlider);
    addAndMakeVisible(frameCountSlider);
    addAndMakeVisible(frameScrubLabel);
    addAndMakeVisible(frameCountLabel);
    addAndMakeVisible(statusLabel);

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
        repaint();
    };

    importButton.onClick = [this]() { handleImport(); };
    exportButton.onClick = [this]() { handleExport(); };
}

juce::Rectangle<int> MultiPolyWaveEditorAudioProcessorEditor::getWaveBounds() const noexcept
{
    return juce::Rectangle<int>(24, 92, getWidth() - 48, 210);
}

void MultiPolyWaveEditorAudioProcessorEditor::applyDrawAtPoint(juce::Point<float> pt, bool isStart)
{
    const auto bounds = getWaveBounds().toFloat();
    if (!bounds.contains(pt.x, pt.y) && !isDrawingWave)
        return;

    const float normX = std::clamp((pt.x - bounds.getX()) / std::max(1.0f, bounds.getWidth()), 0.0f, 1.0f);
    const float normY = std::clamp(1.0f - ((pt.y - bounds.getY()) / std::max(1.0f, bounds.getHeight())), 0.0f, 1.0f);
    const int sampleIdx = std::clamp(static_cast<int>(std::round(normX * static_cast<float>(multipoly::kFrameSamples - 1))),
                                     0, multipoly::kFrameSamples - 1);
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
                statusLabel.setText("Imported: " + selected.getFileName() +
                                    " (" + juce::String(desiredFrames) + " frames x 2048 samples)",
                                    juce::dontSendNotification);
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
    fileChooser = std::make_unique<juce::FileChooser>(
        "Export Korg Multi/Poly Wavetable (16-bit Mono WAV)",
        juce::File::getSpecialLocation(juce::File::userDesktopDirectory).getChildFile("MultiPoly_Wavetable.wav"),
        "*.wav");

    fileChooser->launchAsync(
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& chooser)
        {
            const auto target = chooser.getResult();
            if (target == juce::File {})
                return;

            juce::String err;
            if (audioProcessor.getWavetableBuffer().exportMultiPolyWav(target, 48000.0, err))
            {
                statusLabel.setText("Exported Multi/Poly WAV: " + target.getFullPathName(),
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

    // Center zero line
    const float midY = static_cast<float>(waveBounds.getCentreY());
    g.setColour(juce::Colour(0xff38465e));
    g.drawHorizontalLine(static_cast<int>(midY),
                         static_cast<float>(waveBounds.getX()),
                         static_cast<float>(waveBounds.getRight()));

    const int frameIdx = audioProcessor.previewFrameIndex.load(std::memory_order_relaxed);
    const auto& frameData = audioProcessor.getWavetableBuffer().getFrame(frameIdx);

    juce::Path wavePath;
    const float w = static_cast<float>(waveBounds.getWidth());
    const float halfH = static_cast<float>(waveBounds.getHeight()) * 0.45f;

    for (int i = 0; i < multipoly::kFrameSamples; ++i)
    {
        const float x = static_cast<float>(waveBounds.getX()) +
                        (static_cast<float>(i) / static_cast<float>(multipoly::kFrameSamples - 1)) * w;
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
    auto topBar = area.removeFromTop(36);

    importButton.setBounds(topBar.removeFromLeft(120));
    topBar.removeFromLeft(10);
    exportButton.setBounds(topBar.removeFromLeft(175));
    topBar.removeFromLeft(10);
    pitchSliceToggle.setBounds(topBar.removeFromLeft(145));
    topBar.removeFromLeft(12);
    statusLabel.setBounds(topBar);

    area.removeFromTop(232);

    auto controls = area.removeFromTop(64);
    auto scrubArea = controls.removeFromLeft(controls.getWidth() / 2).reduced(4);
    frameScrubLabel.setBounds(scrubArea.removeFromTop(20));
    frameScrubSlider.setBounds(scrubArea);

    auto countArea = controls.reduced(4);
    frameCountLabel.setBounds(countArea.removeFromTop(20));
    frameCountSlider.setBounds(countArea);
}
