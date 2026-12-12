#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class SerumStyleLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SerumStyleLookAndFeel();

    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox&) override;

    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawToggleButton(juce::Graphics&, juce::ToggleButton&,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          const juce::Slider::SliderStyle, juce::Slider&) override;
};

class MultiPolyWaveEditorAudioProcessorEditor : public juce::AudioProcessorEditor,
                                                public juce::FileDragAndDropTarget
{
public:
    explicit MultiPolyWaveEditorAudioProcessorEditor(MultiPolyWaveEditorAudioProcessor&);
    ~MultiPolyWaveEditorAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    MultiPolyWaveEditorAudioProcessor& audioProcessor;
    SerumStyleLookAndFeel serumLookAndFeel;

    juce::TextButton importButton { "IMPORT WAV(S)" };
    juce::TextButton exportButton { "EXPORT WAV" };
    juce::TextButton batchExportButton { "BATCH EXPORT" };
    juce::ToggleButton pitchSliceToggle { "PITCH SLICE" };
    juce::ToggleButton crossfadeToggle { "SMOOTH FRAMES" };
    juce::ToggleButton autoApplyToggle { "AUTO-APPLY" };

    juce::Label filterGroupLabel { {}, "TARGET GROUP" };
    juce::ComboBox filterGroupBox;
    juce::Label instrumentSelectionLabel { {}, "WAVETABLE / SYNTH TARGET" };
    juce::ComboBox instrumentSelectionBox;
    juce::Label frameSizeLabel { {}, "FRAME RESOLUTION" };
    juce::ComboBox frameSizeBox;

    juce::Slider frameScrubSlider;
    juce::Slider frameCountSlider;
    juce::Label frameScrubLabel { {}, "WT POS (MORPH)" };
    juce::Label frameCountLabel { {}, "FRAME COUNT (1-64)" };
    juce::Label statusLabel { {}, "READY | KORG MULTI/POLY (2048)" };
    std::unique_ptr<juce::FileChooser> fileChooser;

    juce::Array<juce::File> queuedSourceFiles;
    bool isDrawingWave = false;
    int lastDrawSample = 0;
    float lastDrawValue = 0.0f;

    juce::Rectangle<int> getWaveBounds() const noexcept;
    void rebuildInstrumentList(int preferredIdToKeep);
    void applySelectedInstrument(bool applyFrameCount);
    void syncStatusWithSelection();
    void applyDrawAtPoint(juce::Point<float> pt, bool isStart);
    void applyFileQueue(const juce::Array<juce::File>& files);
    void handleImport();
    void handleExport();
    void handleBatchExport();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MultiPolyWaveEditorAudioProcessorEditor)
};
