#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
const juce::Colour kBgDarkest   { 0xff090c10 };
const juce::Colour kPanelBg     { 0xff11161f };
const juce::Colour kPanelBorder { 0xff232c3d };
const juce::Colour kGridSubtle  { 0xff192130 };
const juce::Colour kGridMajor   { 0xff29364d };
const juce::Colour kCyanBright  { 0xff22d3ee };
const juce::Colour kCyanGlow    { 0x5522d3ee };
const juce::Colour kTextPrimary { 0xffe6edf7 };
const juce::Colour kTextMuted   { 0xff8594ad };
} // namespace

SerumStyleLookAndFeel::SerumStyleLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, kBgDarkest);
    setColour(juce::ComboBox::backgroundColourId, kPanelBg);
    setColour(juce::ComboBox::textColourId, kTextPrimary);
    setColour(juce::ComboBox::outlineColourId, kPanelBorder);
    setColour(juce::ComboBox::arrowColourId, kCyanBright);
    setColour(juce::PopupMenu::backgroundColourId, kPanelBg);
    setColour(juce::PopupMenu::textColourId, kTextPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff1b2b3d));
    setColour(juce::PopupMenu::highlightedTextColourId, kCyanBright);
    setColour(juce::TextButton::buttonColourId, kPanelBg);
    setColour(juce::TextButton::textColourOffId, kTextPrimary);
    setColour(juce::Label::textColourId, kTextMuted);
    setColour(juce::Slider::trackColourId, kPanelBorder);
    setColour(juce::Slider::thumbColourId, kCyanBright);
}

void SerumStyleLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                        int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<int>(0, 0, width, height).toFloat().reduced(0.5f);
    g.setColour(kPanelBg);
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(box.isPopupActive() ? kCyanBright : kPanelBorder);
    g.drawRoundedRectangle(bounds, 4.0f, 1.2f);

    const float arrowX = static_cast<float>(width) - 18.0f;
    const float arrowY = static_cast<float>(height) * 0.5f - 2.0f;
    juce::Path arrow;
    arrow.addTriangle(arrowX - 4.0f, arrowY,
                      arrowX + 4.0f, arrowY,
                      arrowX, arrowY + 5.0f);
    g.setColour(kCyanBright);
    g.fillPath(arrow);
}

void SerumStyleLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                               const juce::Colour&,
                                               bool shouldDrawButtonAsHighlighted,
                                               bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    juce::Colour fill = kPanelBg;
    juce::Colour border = kPanelBorder;

    if (shouldDrawButtonAsDown)
    {
        fill = juce::Colour(0xff14313d);
        border = kCyanBright;
    }
    else if (shouldDrawButtonAsHighlighted)
    {
        fill = juce::Colour(0xff17202e);
        border = kCyanBright.withAlpha(0.75f);
    }

    g.setColour(fill);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(border);
    g.drawRoundedRectangle(bounds, 4.0f, 1.1f);
}

void SerumStyleLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                             bool shouldDrawButtonAsHighlighted, bool)
{
    const bool active = button.getToggleState();
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);

    g.setColour(active ? juce::Colour(0xff122a34) : kPanelBg);
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(active ? kCyanBright : (shouldDrawButtonAsHighlighted ? kCyanBright.withAlpha(0.6f) : kPanelBorder));
    g.drawRoundedRectangle(bounds, 4.0f, 1.1f);

    const float ledRadius = 4.0f;
    const float ledX = bounds.getX() + 12.0f;
    const float ledY = bounds.getCentreY();

    if (active)
    {
        g.setColour(kCyanGlow);
        g.fillEllipse(ledX - ledRadius * 1.8f, ledY - ledRadius * 1.8f, ledRadius * 3.6f, ledRadius * 3.6f);
    }
    g.setColour(active ? kCyanBright : juce::Colour(0xff475569));
    g.fillEllipse(ledX - ledRadius, ledY - ledRadius, ledRadius * 2.0f, ledRadius * 2.0f);

    g.setColour(active ? kTextPrimary : kTextMuted);
    g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.drawText(button.getButtonText(),
               juce::Rectangle<float>(ledX + 12.0f, bounds.getY(), bounds.getWidth() - 26.0f, bounds.getHeight()),
               juce::Justification::centredLeft, true);
}

void SerumStyleLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float, float,
                                              const juce::Slider::SliderStyle, juce::Slider&)
{
    const float trackH = 6.0f;
    const float trackY = static_cast<float>(y) + (static_cast<float>(height) - trackH) * 0.5f;
    const float clampedPos = std::clamp(sliderPos, static_cast<float>(x), static_cast<float>(x + width));

    g.setColour(kBgDarkest);
    g.fillRoundedRectangle(static_cast<float>(x), trackY, static_cast<float>(width), trackH, 3.0f);

    const float fillW = std::max(0.0f, clampedPos - static_cast<float>(x));
    if (fillW > 0.0f)
    {
        g.setColour(kCyanBright);
        g.fillRoundedRectangle(static_cast<float>(x), trackY, fillW, trackH, 3.0f);
    }

    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(static_cast<float>(x), trackY, static_cast<float>(width), trackH, 3.0f, 1.0f);

    const float thumbW = 14.0f;
    const float thumbH = 18.0f;
    const float thumbX = clampedPos - thumbW * 0.5f;
    const float thumbY = static_cast<float>(y) + (static_cast<float>(height) - thumbH) * 0.5f;

    g.setColour(kCyanGlow);
    g.fillRoundedRectangle(thumbX - 2.0f, thumbY - 2.0f, thumbW + 4.0f, thumbH + 4.0f, 4.0f);

    g.setColour(juce::Colour(0xff1a2433));
    g.fillRoundedRectangle(thumbX, thumbY, thumbW, thumbH, 3.0f);
    g.setColour(kCyanBright);
    g.drawRoundedRectangle(thumbX, thumbY, thumbW, thumbH, 3.0f, 1.3f);
}

MultiPolyWaveEditorAudioProcessorEditor::MultiPolyWaveEditorAudioProcessorEditor(
    MultiPolyWaveEditorAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&serumLookAndFeel);
    setSize(940, 520);

    addAndMakeVisible(importButton);
    addAndMakeVisible(exportButton);
    addAndMakeVisible(batchExportButton);
    addAndMakeVisible(pitchSliceToggle);
    addAndMakeVisible(crossfadeToggle);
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

    for (auto* lbl : { &filterGroupLabel, &instrumentSelectionLabel, &frameSizeLabel, &frameScrubLabel, &frameCountLabel })
    {
        lbl->setFont(juce::Font(10.5f, juce::Font::bold));
        lbl->setColour(juce::Label::textColourId, kTextMuted);
    }

    statusLabel.setFont(juce::Font(11.0f, juce::Font::bold));
    statusLabel.setColour(juce::Label::textColourId, kCyanBright);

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

    crossfadeToggle.setToggleState(false, juce::dontSendNotification);
    crossfadeToggle.onClick = [this]()
    {
        if (!queuedSourceFiles.isEmpty())
            applyFileQueue(queuedSourceFiles);
    };

    frameScrubSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    frameScrubSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 64, 20);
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

    frameCountSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    frameCountSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 20);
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
    batchExportButton.onClick = [this]() { handleBatchExport(); };
    syncStatusWithSelection();
}

MultiPolyWaveEditorAudioProcessorEditor::~MultiPolyWaveEditorAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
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

    statusLabel.setText(juce::String(spec.name).toUpperCase() + "  //  " +
                        juce::String(spf) + " SPF  x  " + juce::String(active) + " FRAMES",
                        juce::dontSendNotification);
}

juce::Rectangle<int> MultiPolyWaveEditorAudioProcessorEditor::getWaveBounds() const noexcept
{
    return juce::Rectangle<int>(24, 174, getWidth() - 48, 206);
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

bool MultiPolyWaveEditorAudioProcessorEditor::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& path : files)
    {
        const juce::File f(path);
        if (f.hasFileExtension(".wav;.aif;.aiff;.flac"))
            return true;
    }
    return false;
}

void MultiPolyWaveEditorAudioProcessorEditor::filesDropped(const juce::StringArray& files, int, int)
{
    juce::Array<juce::File> audioFiles;
    for (const auto& path : files)
    {
        const juce::File f(path);
        if (f.existsAsFile() && f.hasFileExtension(".wav;.aif;.aiff;.flac"))
            audioFiles.add(f);
    }
    audioFiles.sort();
    if (!audioFiles.isEmpty())
        applyFileQueue(audioFiles);
}

void MultiPolyWaveEditorAudioProcessorEditor::applyFileQueue(const juce::Array<juce::File>& files)
{
    queuedSourceFiles = files;
    const int desiredFrames = static_cast<int>(frameCountSlider.getValue());
    const bool usePitch = pitchSliceToggle.getToggleState();
    const bool smooth = crossfadeToggle.getToggleState();

    juce::String summary;
    int loaded = 0;

    if (files.size() == 1)
    {
        juce::String err;
        if (audioProcessor.getWavetableBuffer().importAudioFile(files[0], desiredFrames, usePitch, err))
        {
            statusLabel.setText("LOADED: " + files[0].getFileName() + " (" +
                                juce::String(audioProcessor.getWavetableBuffer().getNumActiveFrames()) + " FRAMES)",
                                juce::dontSendNotification);
        }
        else
        {
            statusLabel.setText("IMPORT ERROR: " + err, juce::dontSendNotification);
        }
    }
    else
    {
        audioProcessor.getWavetableBuffer().importMultipleAudioFiles(
            files, desiredFrames, usePitch, smooth, loaded, summary);
        statusLabel.setText(summary.toUpperCase(), juce::dontSendNotification);
    }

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
        "Select One or More Audio Files to Slice into Wavetables",
        juce::File::getSpecialLocation(juce::File::userMusicDirectory),
        "*.wav;*.aif;*.aiff;*.flac");

    fileChooser->launchAsync(
        juce::FileBrowserComponent::openMode |
            juce::FileBrowserComponent::canSelectFiles |
            juce::FileBrowserComponent::canSelectMultipleItems,
        [this](const juce::FileChooser& chooser)
        {
            auto results = chooser.getResults();
            if (results.isEmpty())
                return;
            results.sort();
            applyFileQueue(results);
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
                statusLabel.setText("EXPORTED: " + target.getFileName(),
                                    juce::dontSendNotification);
            }
            else
            {
                statusLabel.setText("EXPORT ERROR: " + err, juce::dontSendNotification);
            }
        });
}

void MultiPolyWaveEditorAudioProcessorEditor::handleBatchExport()
{
    if (queuedSourceFiles.isEmpty())
    {
        statusLabel.setText("LOAD OR DROP MULTIPLE WAVE FILES FIRST TO BATCH EXPORT",
                            juce::dontSendNotification);
        return;
    }

    fileChooser = std::make_unique<juce::FileChooser>(
        "Choose Output Folder for Batch Wavetable Export",
        juce::File::getSpecialLocation(juce::File::userDesktopDirectory));

    const int desiredFrames = static_cast<int>(frameCountSlider.getValue());
    const bool usePitch = pitchSliceToggle.getToggleState();

    fileChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [this, desiredFrames, usePitch](const juce::FileChooser& chooser)
        {
            const auto folder = chooser.getResult();
            if (folder == juce::File {})
                return;

            juce::String summary;
            audioProcessor.getWavetableBuffer().batchExportFilesAsWavetables(
                queuedSourceFiles, folder, desiredFrames, usePitch, 48000.0, summary);
            statusLabel.setText(summary.toUpperCase(), juce::dontSendNotification);
        });
}

void MultiPolyWaveEditorAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(kBgDarkest);

    // Top header strip
    auto headerRect = juce::Rectangle<int>(16, 12, getWidth() - 32, 34);
    g.setColour(kPanelBg);
    g.fillRoundedRectangle(headerRect.toFloat(), 5.0f);
    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(headerRect.toFloat(), 5.0f, 1.0f);

    g.setColour(kCyanBright);
    g.setFont(juce::Font(13.0f, juce::Font::bold));
    g.drawText("SERUM-STYLE WAVETABLE ENGINE", headerRect.reduced(12, 0).removeFromLeft(230),
               juce::Justification::centredLeft);

    // Selector & parameter deck
    auto deckRect = juce::Rectangle<int>(16, 96, getWidth() - 32, 66);
    g.setColour(kPanelBg);
    g.fillRoundedRectangle(deckRect.toFloat(), 5.0f);
    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(deckRect.toFloat(), 5.0f, 1.0f);

    // Oscilloscope / frame canvas
    auto waveBounds = getWaveBounds();
    g.setColour(juce::Colour(0xff0c1017));
    g.fillRoundedRectangle(waveBounds.toFloat(), 5.0f);

    // Vertical & horizontal grid lines inside waveform canvas
    const int cols = 8;
    const int rows = 4;
    for (int c = 1; c < cols; ++c)
    {
        const float gx = static_cast<float>(waveBounds.getX()) +
                         (static_cast<float>(c) / static_cast<float>(cols)) * static_cast<float>(waveBounds.getWidth());
        g.setColour((c == cols / 2) ? kGridMajor : kGridSubtle);
        g.drawVerticalLine(static_cast<int>(gx), static_cast<float>(waveBounds.getY()),
                           static_cast<float>(waveBounds.getBottom()));
    }

    for (int r = 1; r < rows; ++r)
    {
        const float gy = static_cast<float>(waveBounds.getY()) +
                         (static_cast<float>(r) / static_cast<float>(rows)) * static_cast<float>(waveBounds.getHeight());
        g.setColour((r == rows / 2) ? kGridMajor : kGridSubtle);
        g.drawHorizontalLine(static_cast<int>(gy), static_cast<float>(waveBounds.getX()),
                             static_cast<float>(waveBounds.getRight()));
    }

    // Zero crossing / center axis
    const float midY = static_cast<float>(waveBounds.getCentreY());
    g.setColour(kCyanBright.withAlpha(0.32f));
    g.drawHorizontalLine(static_cast<int>(midY),
                         static_cast<float>(waveBounds.getX()),
                         static_cast<float>(waveBounds.getRight()));

    const int spf = audioProcessor.getWavetableBuffer().getSamplesPerFrame();
    const int frameIdx = audioProcessor.previewFrameIndex.load(std::memory_order_relaxed);
    const int activeFrames = audioProcessor.getWavetableBuffer().getNumActiveFrames();
    const auto& frameData = audioProcessor.getWavetableBuffer().getFrame(frameIdx);

    juce::Path wavePath;
    const float w = static_cast<float>(waveBounds.getWidth());
    const float halfH = static_cast<float>(waveBounds.getHeight()) * 0.44f;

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

    // Subtle cyan glow under/around active waveform stroke
    g.setColour(kCyanGlow);
    g.strokePath(wavePath, juce::PathStrokeType(5.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(kCyanBright);
    g.strokePath(wavePath, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(waveBounds.toFloat(), 5.0f, 1.2f);

    // Frame readout badge in top-right of waveform display
    juce::Rectangle<int> badge(waveBounds.getRight() - 138, waveBounds.getY() + 8, 128, 22);
    g.setColour(juce::Colour(0xff131b26));
    g.fillRoundedRectangle(badge.toFloat(), 3.0f);
    g.setColour(kCyanBright.withAlpha(0.55f));
    g.drawRoundedRectangle(badge.toFloat(), 3.0f, 1.0f);
    g.setColour(kCyanBright);
    g.setFont(juce::Font(10.5f, juce::Font::bold));
    g.drawText("FRAME " + juce::String(frameIdx + 1) + " / " + juce::String(activeFrames),
               badge, juce::Justification::centred);

    // Bottom sliders deck
    auto bottomDeck = juce::Rectangle<int>(16, 396, getWidth() - 32, 106);
    g.setColour(kPanelBg);
    g.fillRoundedRectangle(bottomDeck.toFloat(), 5.0f);
    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(bottomDeck.toFloat(), 5.0f, 1.0f);
}

void MultiPolyWaveEditorAudioProcessorEditor::resized()
{
    auto row1 = juce::Rectangle<int>(24, 54, getWidth() - 48, 32);
    importButton.setBounds(row1.removeFromLeft(118));
    row1.removeFromLeft(6);
    exportButton.setBounds(row1.removeFromLeft(106));
    row1.removeFromLeft(6);
    batchExportButton.setBounds(row1.removeFromLeft(132));
    row1.removeFromLeft(10);
    pitchSliceToggle.setBounds(row1.removeFromLeft(126));
    row1.removeFromLeft(6);
    crossfadeToggle.setBounds(row1.removeFromLeft(138));
    row1.removeFromLeft(6);
    autoApplyToggle.setBounds(row1.removeFromLeft(124));

    statusLabel.setBounds(260, 15, getWidth() - 288, 28);

    auto row2 = juce::Rectangle<int>(26, 104, getWidth() - 52, 50);
    auto grpCol = row2.removeFromLeft(165);
    filterGroupLabel.setBounds(grpCol.removeFromTop(18));
    filterGroupBox.setBounds(grpCol);

    row2.removeFromLeft(12);

    auto selCol = row2.removeFromLeft(315);
    instrumentSelectionLabel.setBounds(selCol.removeFromTop(18));
    instrumentSelectionBox.setBounds(selCol);

    row2.removeFromLeft(12);

    auto sizeCol = row2.removeFromLeft(210);
    frameSizeLabel.setBounds(sizeCol.removeFromTop(18));
    frameSizeBox.setBounds(sizeCol);

    auto controls = juce::Rectangle<int>(28, 404, getWidth() - 56, 90);
    auto scrubArea = controls.removeFromLeft(controls.getWidth() / 2).reduced(6, 2);
    frameScrubLabel.setBounds(scrubArea.removeFromTop(20));
    frameScrubSlider.setBounds(scrubArea);

    auto countArea = controls.reduced(6, 2);
    frameCountLabel.setBounds(countArea.removeFromTop(20));
    frameCountSlider.setBounds(countArea);
}
