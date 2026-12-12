#include "PluginProcessor.h"
#include "PluginEditor.h"

MultiPolyWaveEditorAudioProcessor::MultiPolyWaveEditorAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true))
#endif
{
}

void MultiPolyWaveEditorAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 48000.0;
    phase = 0.0;
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool MultiPolyWaveEditorAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    return mainOut == juce::AudioChannelSet::mono() || mainOut == juce::AudioChannelSet::stereo();
}
#endif

void MultiPolyWaveEditorAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                                        juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn() && msg.getVelocity() > 0)
        {
            activeMidiNote = msg.getNoteNumber();
            noteVelocityGain = msg.getFloatVelocity();
        }
        else if (msg.isNoteOff() || (msg.isNoteOn() && msg.getVelocity() == 0))
        {
            if (msg.getNoteNumber() == activeMidiNote)
                noteVelocityGain = 0.0f;
        }
    }

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    const float pos = framePosition.load(std::memory_order_relaxed);
    const float gain = masterGain.load(std::memory_order_relaxed) * noteVelocityGain;
    const double freq = 440.0 * std::pow(2.0, (static_cast<double>(activeMidiNote) - 69.0) / 12.0);
    const double phaseDelta = freq / currentSampleRate;

    for (int i = 0; i < numSamples; ++i)
    {
        const float outSample = (gain > 0.0001f)
            ? wavetable.readSample(pos, static_cast<float>(phase)) * gain
            : 0.0f;

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.addSample(ch, i, outSample);

        phase += phaseDelta;
        if (phase >= 1.0)
            phase -= std::floor(phase);
    }
}

juce::AudioProcessorEditor* MultiPolyWaveEditorAudioProcessor::createEditor()
{
    return new MultiPolyWaveEditorAudioProcessorEditor(*this);
}

void MultiPolyWaveEditorAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, true);
    stream.writeFloat(framePosition.load());
    stream.writeFloat(masterGain.load());
    stream.writeInt(wavetable.getNumActiveFrames());
    stream.writeBool(pitchCycleSlicing.load());
    stream.writeInt(wavetable.getSamplesPerFrame());
}

void MultiPolyWaveEditorAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes < static_cast<int>(sizeof(float) * 2 + sizeof(int)))
        return;

    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
    framePosition.store(stream.readFloat());
    masterGain.store(stream.readFloat());
    wavetable.setNumActiveFrames(stream.readInt());
    if (stream.getNumBytesRemaining() >= 1)
        pitchCycleSlicing.store(stream.readBool());
    if (stream.getNumBytesRemaining() >= static_cast<juce::int64>(sizeof(int)))
        wavetable.setSamplesPerFrame(stream.readInt(), false);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MultiPolyWaveEditorAudioProcessor();
}
