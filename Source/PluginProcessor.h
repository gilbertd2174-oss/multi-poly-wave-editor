#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "WavetableBuffer.h"
#include <atomic>

class MultiPolyWaveEditorAudioProcessor : public juce::AudioProcessor
{
public:
    MultiPolyWaveEditorAudioProcessor();
    ~MultiPolyWaveEditorAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
   #endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    multipoly::WavetableBuffer& getWavetableBuffer() noexcept { return wavetable; }
    const multipoly::WavetableBuffer& getWavetableBuffer() const noexcept { return wavetable; }

    std::atomic<float> framePosition { 0.0f };
    std::atomic<float> masterGain { 0.25f };
    std::atomic<int> previewFrameIndex { 0 };
    std::atomic<bool> pitchCycleSlicing { true };

private:
    multipoly::WavetableBuffer wavetable;
    double currentSampleRate = 48000.0;
    double phase = 0.0;
    int activeMidiNote = 60;
    float noteVelocityGain = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MultiPolyWaveEditorAudioProcessor)
};
