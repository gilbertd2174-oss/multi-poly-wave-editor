#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <vector>

namespace multipoly
{
static constexpr int kFrameSamples = 2048;
static constexpr int kMaxFrames    = 64;

class WavetableBuffer
{
public:
    WavetableBuffer()
    {
        loadDefaultSawToSine();
    }

    void loadDefaultSawToSine()
    {
        numActiveFrames = kMaxFrames;
        for (int f = 0; f < kMaxFrames; ++f)
        {
            const float mix = static_cast<float>(f) / static_cast<float>(kMaxFrames - 1);
            for (int s = 0; s < kFrameSamples; ++s)
            {
                const float phase = static_cast<float>(s) / static_cast<float>(kFrameSamples);
                const float saw   = 2.0f * phase - 1.0f;
                const float sine  = std::sin(juce::MathConstants<float>::twoPi * phase);
                frames[static_cast<size_t>(f)][static_cast<size_t>(s)] =
                    (1.0f - mix) * saw + mix * sine;
            }
        }
        normalizePeak();
    }

    double estimatePitchPeriodSamples(const std::vector<float>& mono, double sampleRate) const noexcept
    {
        const int n = static_cast<int>(mono.size());
        const double sr = (sampleRate > 1000.0) ? sampleRate : 48000.0;
        const int minLag = std::max(8, static_cast<int>(sr / 1200.0)); // up to ~1200 Hz
        const int maxLag = std::min(n / 2, static_cast<int>(sr / 45.0)); // down to ~45 Hz

        if (n < minLag + 16 || maxLag <= minLag)
            return static_cast<double>(kFrameSamples);

        const int winLen = std::min(n, maxLag * 2);
        double bestCorr = -1.0;
        int bestLag = minLag;

        for (int lag = minLag; lag <= maxLag; ++lag)
        {
            double dot = 0.0;
            double energyA = 0.0;
            double energyB = 0.0;
            const int limit = std::min(winLen, n - lag);

            for (int i = 0; i < limit; ++i)
            {
                const double a = mono[static_cast<size_t>(i)];
                const double b = mono[static_cast<size_t>(i + lag)];
                dot += a * b;
                energyA += a * a;
                energyB += b * b;
            }

            const double denom = std::sqrt(energyA * energyB);
            const double corr = (denom > 1.0e-9) ? (dot / denom) : 0.0;
            if (corr > bestCorr)
            {
                bestCorr = corr;
                bestLag = lag;
            }
        }

        // If no clear periodicity is found, fall back to evenly spaced slicing
        if (bestCorr < 0.35)
            return 0.0;

        return static_cast<double>(bestLag);
    }

    bool importAudioFile(const juce::File& file,
                         int targetFrames,
                         bool usePitchCycleSlicing,
                         juce::String& errorOut)
    {
        juce::AudioFormatManager formatManager;
        formatManager.registerBasicFormats();

        std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
        if (reader == nullptr)
        {
            errorOut = "Unsupported or unreadable audio file.";
            return false;
        }

        const int clampedFrames = std::clamp(targetFrames, 1, kMaxFrames);
        const int totalSourceSamples = static_cast<int>(std::min<juce::int64>(reader->lengthInSamples, 1 << 25));
        if (totalSourceSamples <= 0)
        {
            errorOut = "Audio file is empty.";
            return false;
        }

        juce::AudioBuffer<float> tempBuffer(static_cast<int>(reader->numChannels), totalSourceSamples);
        reader->read(&tempBuffer, 0, totalSourceSamples, 0, true, true);

        // Downmix to mono
        std::vector<float> mono(static_cast<size_t>(totalSourceSamples), 0.0f);
        const int numCh = tempBuffer.getNumChannels();
        for (int c = 0; c < numCh; ++c)
        {
            const float* chData = tempBuffer.getReadPointer(c);
            for (int i = 0; i < totalSourceSamples; ++i)
                mono[static_cast<size_t>(i)] += chData[i] / static_cast<float>(numCh);
        }

        const double periodSamples = usePitchCycleSlicing
            ? estimatePitchPeriodSamples(mono, reader->sampleRate)
            : 0.0;

        for (int f = 0; f < clampedFrames; ++f)
        {
            double sliceStart = 0.0;
            double sliceLen = static_cast<double>(kFrameSamples);

            if (periodSamples > 4.0)
            {
                const double maxStart = std::max(0.0, static_cast<double>(totalSourceSamples) - periodSamples);
                sliceStart = (clampedFrames > 1)
                    ? (static_cast<double>(f) / static_cast<double>(clampedFrames - 1)) * maxStart
                    : 0.0;
                sliceLen = periodSamples;
            }
            else
            {
                const double maxStart = std::max(0.0, static_cast<double>(totalSourceSamples) - kFrameSamples);
                sliceStart = (clampedFrames > 1)
                    ? (static_cast<double>(f) / static_cast<double>(clampedFrames - 1)) * maxStart
                    : 0.0;
                sliceLen = static_cast<double>(kFrameSamples);
            }

            for (int s = 0; s < kFrameSamples; ++s)
            {
                const double u = static_cast<double>(s) / static_cast<double>(kFrameSamples);
                const double srcIdxExact = sliceStart + u * sliceLen;
                const int idx0 = std::clamp(static_cast<int>(std::floor(srcIdxExact)), 0, totalSourceSamples - 1);
                const int idx1 = std::clamp(idx0 + 1, 0, totalSourceSamples - 1);
                const float frac = static_cast<float>(srcIdxExact - std::floor(srcIdxExact));
                const float sample = mono[static_cast<size_t>(idx0)] * (1.0f - frac) +
                                     mono[static_cast<size_t>(idx1)] * frac;
                frames[static_cast<size_t>(f)][static_cast<size_t>(s)] = sample;
            }
        }

        numActiveFrames = clampedFrames;
        normalizePeak();
        return true;
    }

    void setSampleAtFrame(int frameIndex, int sampleIndex, float value) noexcept
    {
        const int f = std::clamp(frameIndex, 0, kMaxFrames - 1);
        const int s = std::clamp(sampleIndex, 0, kFrameSamples - 1);
        frames[static_cast<size_t>(f)][static_cast<size_t>(s)] = std::clamp(value, -1.0f, 1.0f);
    }

    void drawLineInFrame(int frameIndex, int s0, float v0, int s1, float v1) noexcept
    {
        const int f = std::clamp(frameIndex, 0, kMaxFrames - 1);
        s0 = std::clamp(s0, 0, kFrameSamples - 1);
        s1 = std::clamp(s1, 0, kFrameSamples - 1);
        v0 = std::clamp(v0, -1.0f, 1.0f);
        v1 = std::clamp(v1, -1.0f, 1.0f);

        const int steps = std::max(1, std::abs(s1 - s0));
        for (int i = 0; i <= steps; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(steps);
            const int s = s0 + static_cast<int>(std::round(t * static_cast<float>(s1 - s0)));
            const float val = v0 + t * (v1 - v0);
            frames[static_cast<size_t>(f)][static_cast<size_t>(s)] = val;
        }
    }

    bool exportMultiPolyWav(const juce::File& targetFile, double sampleRate, juce::String& errorOut) const
    {
        const int active = std::clamp(numActiveFrames, 1, kMaxFrames);
        const int totalSamples = active * kFrameSamples;

        juce::AudioBuffer<float> outBuffer(1, totalSamples);
        float* dst = outBuffer.getWritePointer(0);

        for (int f = 0; f < active; ++f)
        {
            const auto& frame = frames[static_cast<size_t>(f)];
            std::copy(frame.begin(), frame.end(), dst + (f * kFrameSamples));
        }

        if (targetFile.existsAsFile())
            targetFile.deleteFile();

        std::unique_ptr<juce::FileOutputStream> stream(targetFile.createOutputStream());
        if (stream == nullptr || !stream->openedOk())
        {
            errorOut = "Could not create output .WAV file.";
            return false;
        }

        juce::WavAudioFormat wavFormat;
        std::unique_ptr<juce::AudioFormatWriter> writer(
            wavFormat.createWriterFor(stream.release(),
                                      sampleRate > 0.0 ? sampleRate : 48000.0,
                                      1,
                                      16,
                                      {},
                                      0));

        if (writer == nullptr)
        {
            errorOut = "Failed to initialize 16-bit mono WAV writer.";
            return false;
        }

        if (!writer->writeFromAudioSampleBuffer(outBuffer, 0, totalSamples))
        {
            errorOut = "Failed while writing WAV sample data.";
            return false;
        }

        return true;
    }

    float readSample(float framePosition0to1, float phase0to1) const noexcept
    {
        const int active = std::clamp(numActiveFrames, 1, kMaxFrames);
        const float clampedPos = std::clamp(framePosition0to1, 0.0f, 1.0f);
        const float exactFrame = clampedPos * static_cast<float>(std::max(0, active - 1));

        const int f0 = std::clamp(static_cast<int>(std::floor(exactFrame)), 0, active - 1);
        const int f1 = std::clamp(f0 + 1, 0, active - 1);
        const float fFrac = exactFrame - static_cast<float>(f0);

        const float wrappedPhase = phase0to1 - std::floor(phase0to1);
        const float exactSample = wrappedPhase * static_cast<float>(kFrameSamples);
        const int s0 = static_cast<int>(std::floor(exactSample)) % kFrameSamples;
        const int s1 = (s0 + 1) % kFrameSamples;
        const float sFrac = exactSample - std::floor(exactSample);

        const float a0 = frames[static_cast<size_t>(f0)][static_cast<size_t>(s0)];
        const float a1 = frames[static_cast<size_t>(f0)][static_cast<size_t>(s1)];
        const float v0 = a0 + sFrac * (a1 - a0);

        const float b0 = frames[static_cast<size_t>(f1)][static_cast<size_t>(s0)];
        const float b1 = frames[static_cast<size_t>(f1)][static_cast<size_t>(s1)];
        const float v1 = b0 + sFrac * (b1 - b0);

        return v0 + fFrac * (v1 - v0);
    }

    void normalizePeak() noexcept
    {
        float peak = 0.0f;
        const int active = std::clamp(numActiveFrames, 1, kMaxFrames);
        for (int f = 0; f < active; ++f)
        {
            for (float v : frames[static_cast<size_t>(f)])
                peak = std::max(peak, std::abs(v));
        }

        if (peak > 1.0e-6f)
        {
            const float gain = 0.98f / peak;
            for (int f = 0; f < active; ++f)
            {
                for (float& v : frames[static_cast<size_t>(f)])
                    v *= gain;
            }
        }
    }

    int getNumActiveFrames() const noexcept { return numActiveFrames; }
    void setNumActiveFrames(int count) noexcept { numActiveFrames = std::clamp(count, 1, kMaxFrames); }

    const std::array<float, kFrameSamples>& getFrame(int index) const noexcept
    {
        const int safeIndex = std::clamp(index, 0, kMaxFrames - 1);
        return frames[static_cast<size_t>(safeIndex)];
    }

private:
    std::array<std::array<float, kFrameSamples>, kMaxFrames> frames {};
    int numActiveFrames = kMaxFrames;
};
} // namespace multipoly
