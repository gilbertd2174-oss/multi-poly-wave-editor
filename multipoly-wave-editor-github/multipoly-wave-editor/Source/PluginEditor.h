#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class MultiPolyWaveEditorAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit MultiPolyWaveEditorAudioProcessorEditor(MultiPolyWaveEditorAudioProcessor&);
    ~MultiPolyWaveEditorAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;

private:
    MultiPolyWaveEditorAudioProcessor& audioProcessor;

    juce::TextButton importButton { "Import WAV" };
    juce::TextButton exportButton { "Export Multi/Poly WAV" };
    juce::ToggleButton pitchSliceToggle { "Pitch-Cycle Slice" };
    juce::Slider frameScrubSlider;
    juce::Slider frameCountSlider;
    juce::Label frameScrubLabel { {}, "Morph Position" };
    juce::Label frameCountLabel { {}, "Frames (1-64)" };
    juce::Label statusLabel { {}, "Click/drag wave to draw | 2048 samples/frame | 16-bit Mono WAV" };
    std::unique_ptr<juce::FileChooser> fileChooser;

    bool isDrawingWave = false;
    int lastDrawSample = 0;
    float lastDrawValue = 0.0f;

    juce::Rectangle<int> getWaveBounds() const noexcept;
    void applyDrawAtPoint(juce::Point<float> pt, bool isStart);
    void handleImport();
    void handleExport();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MultiPolyWaveEditorAudioProcessorEditor)
};
