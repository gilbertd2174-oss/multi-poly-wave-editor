#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <vector>

namespace multipoly
{
static constexpr int kMinFrameSamples = 128;
static constexpr int kMaxFrameSamples = 4096;
static constexpr int kDefaultFrameSamples = 2048;
static constexpr int kMaxFrames = 64;

enum class InstrumentSelection
{
    KorgMultiPoly = 1,
    KorgModwave = 2,
    KorgModwave256 = 3,
    AbletonWavetable = 4,
    SerumVitalPigments = 5,
    BlofeldRetro128 = 6,
    Eurorack256 = 7,
    Custom = 8
};

struct InstrumentPresetSpec
{
    InstrumentSelection id;
    const char* name;
    const char* category; // "Korg", "Soft Synth", "Hardware / Euro", "Custom"
    int samplesPerFrame;
    int recommendedMaxFrames;
    const char* notes;
};

static constexpr std::array<InstrumentPresetSpec, 8> kInstrumentPresets {{
    { InstrumentSelection::KorgMultiPoly,    "Korg Multi/Poly (2048)",           "Korg",             2048, 64, "2048 samples/frame, up to 64 frames" },
    { InstrumentSelection::KorgModwave,      "Korg Modwave (2048)",             "Korg",             2048, 64, "2048 samples/frame, up to 64 frames" },
    { InstrumentSelection::KorgModwave256,   "Korg Modwave 16-bit (256)",       "Korg",              256, 64, "256 samples/frame for 16-bit Modwave banks" },
    { InstrumentSelection::AbletonWavetable, "Ableton Wavetable (1024)",        "Soft Synth",       1024, 64, "1024 samples/frame native resolution" },
    { InstrumentSelection::SerumVitalPigments,"Serum / Vital / Pigments (2048)","Soft Synth",       2048, 64, "2048 samples/frame standard table size" },
    { InstrumentSelection::BlofeldRetro128, "Waldorf Blofeld / Retro (128)",   "Hardware / Euro",   128, 64, "128 samples/frame compact table size" },
    { InstrumentSelection::Eurorack256,     "WaveEdit / Eurorack 256 (256)",   "Hardware / Euro",   256, 64, "256 samples/frame modular wavetable bank" },
    { InstrumentSelection::Custom,           "Custom Frame Size",               "Custom",           2048, 64, "Manual frame length (128-4096 samples)" }
}};

inline const InstrumentPresetSpec& getInstrumentPresetSpec(InstrumentSelection sel) noexcept
{
    for (const auto& spec : kInstrumentPresets)
    {
        if (spec.id == sel)
            return spec;
    }
    return kInstrumentPresets.front();
}

class WavetableBuffer
{
public:
    WavetableBuffer()
    {
        loadDefaultSawToSine();
    }

    void setSamplesPerFrame(int newSamplesPerFrame, bool rebuildDefaultIfEmpty = false)
    {
        const int clamped = std::clamp(newSamplesPerFrame, kMinFrameSamples, kMaxFrameSamples);
        if (clamped == samplesPerFrame)
            return;

        std::array<std::array<float, kMaxFrameSamples>, kMaxFrames> resized {};
        for (int f = 0; f < kMaxFrames; ++f)
        {
            for (int s = 0; s < clamped; ++s)
            {
                const double srcPos = (clamped > 1)
                    ? (static_cast<double>(s) / static_cast<double>(clamped - 1)) *
                      static_cast<double>(std::max(1, samplesPerFrame - 1))
                    : 0.0;
                const int idx0 = std::clamp(static_cast<int>(std::floor(srcPos)), 0, samplesPerFrame - 1);
                const int idx1 = std::clamp(idx0 + 1, 0, samplesPerFrame - 1);
                const float frac = static_cast<float>(srcPos - std::floor(srcPos));
                const float v0 = frames[static_cast<size_t>(f)][static_cast<size_t>(idx0)];
                const float v1 = frames[static_cast<size_t>(f)][static_cast<size_t>(idx1)];
                resized[static_cast<size_t>(f)][static_cast<size_t>(s)] = v0 + frac * (v1 - v0);
            }
        }

        samplesPerFrame = clamped;
        frames = resized;
        if (rebuildDefaultIfEmpty)
            loadDefaultSawToSine();
    }

    int getSamplesPerFrame() const noexcept { return samplesPerFrame; }

    void loadDefaultSawToSine()
    {
        numActiveFrames = kMaxFrames;
        for (int f = 0; f < kMaxFrames; ++f)
        {
            const float mix = static_cast<float>(f) / static_cast<float>(kMaxFrames - 1);
            for (int s = 0; s < samplesPerFrame; ++s)
            {
                const float phase = static_cast<float>(s) / static_cast<float>(samplesPerFrame);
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
        const int minLag = std::max(8, static_cast<int>(sr / 1200.0));
        const int maxLag = std::min(n / 2, static_cast<int>(sr / 45.0));

        if (n < minLag + 16 || maxLag <= minLag)
            return static_cast<double>(samplesPerFrame);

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

        if (bestCorr < 0.35)
            return 0.0;

        return static_cast<double>(bestLag);
    }

    bool extractSingleCycleFromMono(const std::vector<float>& mono,
                                    double sampleRate,
                                    bool usePitchCycleSlicing,
                                    double normalizedPosition0to1,
                                    std::array<float, kMaxFrameSamples>& outFrame) const noexcept
    {
        const int totalSourceSamples = static_cast<int>(mono.size());
        if (totalSourceSamples <= 0)
            return false;

        const double periodSamples = usePitchCycleSlicing
            ? estimatePitchPeriodSamples(mono, sampleRate)
            : 0.0;

        double sliceStart = 0.0;
        double sliceLen = static_cast<double>(samplesPerFrame);

        if (periodSamples > 4.0)
        {
            const double maxStart = std::max(0.0, static_cast<double>(totalSourceSamples) - periodSamples);
            sliceStart = std::clamp(normalizedPosition0to1, 0.0, 1.0) * maxStart;
            sliceLen = periodSamples;
        }
        else
        {
            const double maxStart = std::max(0.0, static_cast<double>(totalSourceSamples) - samplesPerFrame);
            sliceStart = std::clamp(normalizedPosition0to1, 0.0, 1.0) * maxStart;
            sliceLen = static_cast<double>(samplesPerFrame);
        }

        for (int s = 0; s < samplesPerFrame; ++s)
        {
            const double u = static_cast<double>(s) / static_cast<double>(samplesPerFrame);
            const double srcIdxExact = sliceStart + u * sliceLen;
            const int idx0 = std::clamp(static_cast<int>(std::floor(srcIdxExact)), 0, totalSourceSamples - 1);
            const int idx1 = std::clamp(idx0 + 1, 0, totalSourceSamples - 1);
            const float frac = static_cast<float>(srcIdxExact - std::floor(srcIdxExact));
            const float sample = mono[static_cast<size_t>(idx0)] * (1.0f - frac) +
                                 mono[static_cast<size_t>(idx1)] * frac;
            outFrame[static_cast<size_t>(s)] = sample;
        }

        return true;
    }

    bool readFileToMono(const juce::File& file,
                        std::vector<float>& monoOut,
                        double& sampleRateOut,
                        juce::String& errorOut) const
    {
        juce::AudioFormatManager formatManager;
        formatManager.registerBasicFormats();

        std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
        if (reader == nullptr)
        {
            errorOut = "Unsupported or unreadable audio file: " + file.getFileName();
            return false;
        }

        const int totalSourceSamples = static_cast<int>(std::min<juce::int64>(reader->lengthInSamples, 1 << 25));
        if (totalSourceSamples <= 0)
        {
            errorOut = "Audio file is empty: " + file.getFileName();
            return false;
        }

        juce::AudioBuffer<float> tempBuffer(static_cast<int>(reader->numChannels), totalSourceSamples);
        reader->read(&tempBuffer, 0, totalSourceSamples, 0, true, true);

        monoOut.assign(static_cast<size_t>(totalSourceSamples), 0.0f);
        const int numCh = tempBuffer.getNumChannels();
        for (int c = 0; c < numCh; ++c)
        {
            const float* chData = tempBuffer.getReadPointer(c);
            for (int i = 0; i < totalSourceSamples; ++i)
                monoOut[static_cast<size_t>(i)] += chData[i] / static_cast<float>(numCh);
        }

        sampleRateOut = reader->sampleRate > 0.0 ? reader->sampleRate : 48000.0;
        return true;
    }

    bool importAudioFile(const juce::File& file,
                         int targetFrames,
                         bool usePitchCycleSlicing,
                         juce::String& errorOut)
    {
        std::vector<float> mono;
        double sr = 48000.0;
        if (!readFileToMono(file, mono, sr, errorOut))
            return false;

        const int clampedFrames = std::clamp(targetFrames, 1, kMaxFrames);
        for (int f = 0; f < clampedFrames; ++f)
        {
            const double pos = (clampedFrames > 1)
                ? (static_cast<double>(f) / static_cast<double>(clampedFrames - 1))
                : 0.0;
            extractSingleCycleFromMono(mono, sr, usePitchCycleSlicing, pos, frames[static_cast<size_t>(f)]);
        }

        numActiveFrames = clampedFrames;
        normalizePeak();
        return true;
    }

    int importMultipleAudioFiles(const juce::Array<juce::File>& files,
                                 int targetFrames,
                                 bool usePitchCycleSlicing,
                                 bool crossfadeFrames,
                                 int& loadedCountOut,
                                 juce::String& summaryOut)
    {
        loadedCountOut = 0;
        const int clampedFrames = std::clamp(targetFrames, 1, kMaxFrames);

        std::vector<std::vector<float>> validMonos;
        std::vector<double> validRates;
        int failedCount = 0;

        for (const auto& f : files)
        {
            if (!f.existsAsFile())
            {
                ++failedCount;
                continue;
            }
            std::vector<float> mono;
            double sr = 48000.0;
            juce::String err;
            if (readFileToMono(f, mono, sr, err))
            {
                validMonos.push_back(std::move(mono));
                validRates.push_back(sr);
            }
            else
            {
                ++failedCount;
            }
        }

        if (validMonos.empty())
        {
            summaryOut = "No valid audio files could be loaded (" + juce::String(failedCount) + " skipped).";
            return 0;
        }

        const int numSources = static_cast<int>(validMonos.size());
        loadedCountOut = numSources;

        // Build base frames: if files >= clampedFrames, sample evenly across files;
        // if fewer files than clampedFrames, distribute frames across files so every file contributes.
        for (int f = 0; f < clampedFrames; ++f)
        {
            const double fileProgress = (clampedFrames > 1)
                ? (static_cast<double>(f) / static_cast<double>(clampedFrames - 1)) *
                  static_cast<double>(numSources - 1)
                : 0.0;

            const int srcIdx = std::clamp(static_cast<int>(std::round(fileProgress)), 0, numSources - 1);
            double withinFilePos = 0.0;
            if (numSources == 1)
            {
                withinFilePos = (clampedFrames > 1)
                    ? (static_cast<double>(f) / static_cast<double>(clampedFrames - 1))
                    : 0.0;
            }
            else
            {
                const double spanStart = std::floor(fileProgress);
                withinFilePos = std::clamp(fileProgress - spanStart, 0.0, 1.0);
            }

            extractSingleCycleFromMono(validMonos[static_cast<size_t>(srcIdx)],
                                       validRates[static_cast<size_t>(srcIdx)],
                                       usePitchCycleSlicing,
                                       withinFilePos,
                                       frames[static_cast<size_t>(f)]);
        }

        if (crossfadeFrames && clampedFrames > 1)
        {
            const auto original = frames;
            for (int f = 0; f < clampedFrames; ++f)
            {
                const int nextF = std::min(clampedFrames - 1, f + 1);
                if (nextF == f)
                    continue;

                const float blend = 0.15f;
                for (int s = 0; s < samplesPerFrame; ++s)
                {
                    const float a = original[static_cast<size_t>(f)][static_cast<size_t>(s)];
                    const float b = original[static_cast<size_t>(nextF)][static_cast<size_t>(s)];
                    frames[static_cast<size_t>(f)][static_cast<size_t>(s)] = (1.0f - blend) * a + blend * b;
                }
            }
        }

        numActiveFrames = clampedFrames;
        normalizePeak();

        summaryOut = "Loaded " + juce::String(numSources) + " wave file(s) into " +
                     juce::String(clampedFrames) + " frames" +
                     (failedCount > 0 ? (" (" + juce::String(failedCount) + " skipped)") : "");
        return numSources;
    }

    int batchExportFilesAsWavetables(const juce::Array<juce::File>& inputFiles,
                                     const juce::File& outputFolder,
                                     int targetFrames,
                                     bool usePitchCycleSlicing,
                                     double sampleRate,
                                     juce::String& summaryOut) const
    {
        if (!outputFolder.exists())
            outputFolder.createDirectory();

        if (!outputFolder.isDirectory())
        {
            summaryOut = "Batch export failed: target path is not a directory.";
            return 0;
        }

        WavetableBuffer tempTable;
        tempTable.setSamplesPerFrame(samplesPerFrame, false);

        int exported = 0;
        int failed = 0;

        for (const auto& srcFile : inputFiles)
        {
            if (!srcFile.existsAsFile())
            {
                ++failed;
                continue;
            }

            juce::String err;
            if (!tempTable.importAudioFile(srcFile, targetFrames, usePitchCycleSlicing, err))
            {
                ++failed;
                continue;
            }

            const juce::String outName = srcFile.getFileNameWithoutExtension() +
                                         "_" + juce::String(samplesPerFrame) + "spf.wav";
            const juce::File outFile = outputFolder.getChildFile(outName);
            if (tempTable.exportWavetableWav(outFile, sampleRate, err))
                ++exported;
            else
                ++failed;
        }

        summaryOut = "Batch exported " + juce::String(exported) + " wavetable WAV(s) to " +
                     outputFolder.getFullPathName() +
                     (failed > 0 ? (" (" + juce::String(failed) + " failed)") : "");
        return exported;
    }

    void setSampleAtFrame(int frameIndex, int sampleIndex, float value) noexcept
    {
        const int f = std::clamp(frameIndex, 0, kMaxFrames - 1);
        const int s = std::clamp(sampleIndex, 0, samplesPerFrame - 1);
        frames[static_cast<size_t>(f)][static_cast<size_t>(s)] = std::clamp(value, -1.0f, 1.0f);
    }

    void drawLineInFrame(int frameIndex, int s0, float v0, int s1, float v1) noexcept
    {
        const int f = std::clamp(frameIndex, 0, kMaxFrames - 1);
        s0 = std::clamp(s0, 0, samplesPerFrame - 1);
        s1 = std::clamp(s1, 0, samplesPerFrame - 1);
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

    bool exportWavetableWav(const juce::File& targetFile, double sampleRate, juce::String& errorOut) const
    {
        const int active = std::clamp(numActiveFrames, 1, kMaxFrames);
        const int totalSamples = active * samplesPerFrame;

        juce::AudioBuffer<float> outBuffer(1, totalSamples);
        float* dst = outBuffer.getWritePointer(0);

        for (int f = 0; f < active; ++f)
        {
            const auto& frame = frames[static_cast<size_t>(f)];
            std::copy(frame.begin(), frame.begin() + samplesPerFrame, dst + (f * samplesPerFrame));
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
        const float exactSample = wrappedPhase * static_cast<float>(samplesPerFrame);
        const int s0 = static_cast<int>(std::floor(exactSample)) % samplesPerFrame;
        const int s1 = (s0 + 1) % samplesPerFrame;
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
            for (int s = 0; s < samplesPerFrame; ++s)
                peak = std::max(peak, std::abs(frames[static_cast<size_t>(f)][static_cast<size_t>(s)]));
        }

        if (peak > 1.0e-6f)
        {
            const float gain = 0.98f / peak;
            for (int f = 0; f < active; ++f)
            {
                for (int s = 0; s < samplesPerFrame; ++s)
                    frames[static_cast<size_t>(f)][static_cast<size_t>(s)] *= gain;
            }
        }
    }

    int getNumActiveFrames() const noexcept { return numActiveFrames; }
    void setNumActiveFrames(int count) noexcept { numActiveFrames = std::clamp(count, 1, kMaxFrames); }

    const std::array<float, kMaxFrameSamples>& getFrame(int index) const noexcept
    {
        const int safeIndex = std::clamp(index, 0, kMaxFrames - 1);
        return frames[static_cast<size_t>(safeIndex)];
    }

private:
    std::array<std::array<float, kMaxFrameSamples>, kMaxFrames> frames {};
    int samplesPerFrame = kDefaultFrameSamples;
    int numActiveFrames = kMaxFrames;
};
} // namespace multipoly
