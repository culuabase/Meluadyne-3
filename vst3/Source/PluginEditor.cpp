#include "PluginEditor.h"

namespace {
constexpr float kMenuBarH = 26.0f;
constexpr float kToolbarH = 42.0f;
constexpr float kTrackRailW = 152.0f;
constexpr float kColTuneW = 22.0f;
constexpr float kColKeyW = 78.0f;
constexpr float kColClefW = 30.0f;
constexpr float kRulerW = kColTuneW + kColKeyW + kColClefW; // 130px 3-column ruler
constexpr float kTimeRulerH = 32.0f;
constexpr float kScrollBarSize = 11.0f;
constexpr float kMinMidiLimit = 28.0f;
constexpr float kMaxMidiLimit = 96.0f;
constexpr float kPi = 3.14159265358979323846f;

const char* kNoteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
const char* kScaleShort[7] = { "Chrom", "Major", "Minor", "Pent M", "Pent m", "Harm m", "Dorian" };
const bool kIsBlackKey[12] = { false, true, false, true, false, false, true, false, true, false, true, false };

constexpr int kNumStripTools = 7; // Primary 7 tools matching web TopBar.tsx
const ToneBlobAudioProcessorEditor::ToolMode kStripOrder[kNumStripTools] = {
    ToneBlobAudioProcessorEditor::ToolMode::Main,
    ToneBlobAudioProcessorEditor::ToolMode::Pitch,
    ToneBlobAudioProcessorEditor::ToolMode::Formant,
    ToneBlobAudioProcessorEditor::ToolMode::Amplitude,
    ToneBlobAudioProcessorEditor::ToolMode::Timing,
    ToneBlobAudioProcessorEditor::ToolMode::Split,
    ToneBlobAudioProcessorEditor::ToolMode::Draw
};

constexpr int kNumPaletteTools = 14;
const ToneBlobAudioProcessorEditor::ToolMode kAllTools[kNumPaletteTools] = {
    ToneBlobAudioProcessorEditor::ToolMode::Main,       // 0
    ToneBlobAudioProcessorEditor::ToolMode::Pitch,      // 1
    ToneBlobAudioProcessorEditor::ToolMode::Formant,    // 2
    ToneBlobAudioProcessorEditor::ToolMode::Amplitude,  // 3
    ToneBlobAudioProcessorEditor::ToolMode::Timing,     // 4
    ToneBlobAudioProcessorEditor::ToolMode::Split,      // 5
    ToneBlobAudioProcessorEditor::ToolMode::Pan,        // 6
    ToneBlobAudioProcessorEditor::ToolMode::Modulation, // 7
    ToneBlobAudioProcessorEditor::ToolMode::Draw,       // 8
    ToneBlobAudioProcessorEditor::ToolMode::Fade,       // 9
    ToneBlobAudioProcessorEditor::ToolMode::Attack,     // 10
    ToneBlobAudioProcessorEditor::ToolMode::Zoom,       // 11
    ToneBlobAudioProcessorEditor::ToolMode::Drift,      // 12
    ToneBlobAudioProcessorEditor::ToolMode::Sibilant    // 13
};

const char* kToolLabels[kNumPaletteTools] = {
    "Main Tool (1)", "Pitch Tool (2)", "Formant Tool (3)", "Amplitude Tool (4)",
    "Time Tool (5)", "Note Separation (6)", "Scroll / Hand (H)", "Pitch Modulation (M)",
    "Brush Draw (7)", "Fade Tool (F)", "Attack Speed (A)", "Zoom Tool (Z)",
    "Pitch Drift (D)", "Sibilant Balance (S)"
};

const bool kToolHasSub[kNumPaletteTools] = {
    true, true, false, true, true, true, false, false, false, false, false, false, false, false
};

constexpr int kPaletteRows = 3;
constexpr int kPaletteCols = 6;
constexpr int kPaletteCell = 40;
const int kPaletteGrid[kPaletteRows][kPaletteCols] = {
    { 0,  1,  2,  3,  4,  5 },
    { 6,  7,  8,  9, 10, -1 },
    { 11, 12, -1, 13, -1, -1 }
};

} // namespace

// ============================================================================
// MelodyneLookAndFeel — flat crisp styling matching the web app
// ============================================================================

void MelodyneLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                               const juce::Colour& /*bg*/,
                                               bool isHovered, bool isDown) {
    const auto r = button.getLocalBounds().toFloat().reduced(0.5f);
    const bool isMenu = button.getComponentID() == "menu";
    const bool isGhost = button.getComponentID() == "flatbtn";

    if (isMenu) {
        if (isHovered || isDown) {
            g.setColour(darkMode ? juce::Colour(0xff2a2e38) : juce::Colour(0xffd4d6db));
            g.fillRoundedRectangle(r, 2.0f);
        }
        return;
    }

    if (isGhost) {
        const juce::Colour base = darkMode
            ? (isDown ? juce::Colour(0xff2e3340) : isHovered ? juce::Colour(0xff2a2e38) : juce::Colour(0xff20232a))
            : (isDown ? juce::Colour(0xffd2d4da) : isHovered ? juce::Colour(0xffe8eaee) : juce::Colour(0xffdcdee2));
        g.setColour(base);
        g.fillRoundedRectangle(r, 2.0f);
        g.setColour(darkMode ? juce::Colour(0xff2f3440) : juce::Colour(0xffa7aab2));
        g.drawRoundedRectangle(r, 2.0f, 1.0f);
        return;
    }

    juce::Colour fill = darkMode ? juce::Colour(0xff20232a) : juce::Colour(0xffe8eaee);
    if (isDown) fill = darkMode ? juce::Colour(0xff303542) : juce::Colour(0xffd2d5dc);
    else if (isHovered) fill = darkMode ? juce::Colour(0xff2a2e38) : juce::Colour(0xffffffff);
    g.setColour(fill);
    g.fillRoundedRectangle(r, 2.0f);
    g.setColour(darkMode ? juce::Colour(0xff2f3440) : juce::Colour(0xff9fa3ab));
    g.drawRoundedRectangle(r, 2.0f, 1.0f);
}

void MelodyneLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                         bool /*isHovered*/, bool /*isDown*/) {
    const bool isMenu = button.getComponentID() == "menu";
    g.setFont(juce::Font(isMenu ? 11.5f : 11.0f, isMenu ? juce::Font::plain : juce::Font::bold));
    const juce::Colour tc = darkMode ? juce::Colour(0xffcfd4de) : juce::Colour(0xff1c1f24);
    g.setColour(button.isEnabled() ? tc : tc.withAlpha(0.4f));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(2, 0),
                     juce::Justification::centred, 1);
}

void MelodyneLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool /*isDown*/,
                                       int /*bx*/, int /*by*/, int /*bw*/, int /*bh*/,
                                       juce::ComboBox& /*box*/) {
    const auto r = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    g.setColour(darkMode ? juce::Colour(0xff14161a) : juce::Colour(0xffdcdde1));
    g.fillRoundedRectangle(r, 2.0f);
    g.setColour(darkMode ? juce::Colour(0xff2f3440) : juce::Colour(0xff9fa3ab));
    g.drawRoundedRectangle(r, 2.0f, 1.0f);

    // Subtle crisp downward chevron
    const float cx = static_cast<float>(width) - 10.5f;
    const float cy = static_cast<float>(height) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath(cx - 3.0f, cy - 1.5f);
    arrow.lineTo(cx, cy + 2.0f);
    arrow.lineTo(cx + 3.0f, cy - 1.5f);
    g.setColour(darkMode ? juce::Colour(0xff9aa1b0) : juce::Colour(0xff434853));
    g.strokePath(arrow, juce::PathStrokeType(1.3f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
}

void MelodyneLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label) {
    label.setBounds(6, 0, box.getWidth() - 20, box.getHeight());
    label.setFont(juce::Font(11.5f, juce::Font::plain));
    label.setColour(juce::Label::textColourId, darkMode ? juce::Colour(0xffe6e8ec) : juce::Colour(0xff1c1f24));
}

void MelodyneLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height) {
    g.fillAll(darkMode ? juce::Colour(0xff1c1f25) : juce::Colour(0xfff4f5f7));
    g.setColour(darkMode ? juce::Colour(0xff343946) : juce::Colour(0xff9da1aa));
    g.drawRect(0, 0, width, height, 1);
}

void MelodyneLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                            bool isSeparator, bool isActive, bool isHighlighted,
                                            bool isTicked, bool /*hasSub*/,
                                            const juce::String& text, const juce::String& shortcut,
                                            const juce::Drawable* /*icon*/, const juce::Colour* /*col*/) {
    if (isSeparator) {
        g.setColour(darkMode ? juce::Colour(0xff2a2e38) : juce::Colour(0xffd8dbe1));
        g.fillRect(area.reduced(8, 0).withHeight(1).withY(area.getCentreY()));
        return;
    }
    if (isHighlighted && isActive) {
        g.setColour(juce::Colour(0xffe67e32));
        g.fillRect(area.reduced(2, 1));
    }
    const juce::Colour tc = (isHighlighted && isActive)
        ? juce::Colours::white
        : (darkMode ? juce::Colour(0xffe6e8ec) : juce::Colour(0xff1a1d22));
    g.setColour(isActive ? tc : tc.withAlpha(0.45f));
    g.setFont(juce::Font(11.5f, juce::Font::plain));
    auto textArea = area.reduced(10, 0);
    if (isTicked) {
        g.drawText(juce::String::fromUTF8("\xe2\x9c\x93"), textArea.removeFromLeft(16), juce::Justification::centredLeft);
    }
    if (shortcut.isNotEmpty()) {
        g.setFont(juce::Font(10.0f, juce::Font::plain));
        g.drawText(shortcut, textArea.removeFromRight(62), juce::Justification::centredRight);
        g.setFont(juce::Font(11.5f, juce::Font::plain));
    }
    g.drawText(text, textArea, juce::Justification::centredLeft);
}

void MelodyneLookAndFeel::drawScrollbar(juce::Graphics& g, juce::ScrollBar& /*sb*/,
                                        int x, int y, int width, int height,
                                        bool isVertical, int thumbStart, int thumbSize,
                                        bool isOver, bool isDown) {
    g.setColour(darkMode ? juce::Colour(0xff15171c) : juce::Colour(0xffcfd2d7));
    g.fillRect(x, y, width, height);

    const auto thumb = isVertical
        ? juce::Rectangle<float>(static_cast<float>(x) + 2.0f, static_cast<float>(thumbStart) + 1.0f,
                                 static_cast<float>(width) - 4.0f, static_cast<float>(std::max(16, thumbSize)) - 2.0f)
        : juce::Rectangle<float>(static_cast<float>(thumbStart) + 1.0f, static_cast<float>(y) + 2.0f,
                                 static_cast<float>(std::max(16, thumbSize)) - 2.0f, static_cast<float>(height) - 4.0f);
    const juce::Colour c = (isDown || isOver)
        ? (darkMode ? juce::Colour(0xff525969) : juce::Colour(0xff7f8592))
        : (darkMode ? juce::Colour(0xff333846) : juce::Colour(0xff9ea3ae));
    g.setColour(c);
    g.fillRoundedRectangle(thumb, 3.0f);
}

// ============================================================================
// ToneBlobAudioProcessorEditor
// ============================================================================

ToneBlobAudioProcessorEditor::ToneBlobAudioProcessorEditor(ToneBlobAudioProcessor& p)
    : AudioProcessorEditor(&p),
      AudioProcessorEditorARAExtension(&p),
      audioProcessor(p) {
    setLookAndFeel(&lnf);
    setWantsKeyboardFocus(true);
    setResizable(true, true);
    setResizeLimits(720, 260, 2560, 1440);

    darkMode = p.editorDarkMode.load(std::memory_order_relaxed);
    isBypassed = p.editorBypassed.load(std::memory_order_relaxed);
    snapToScale = p.editorSnapToScale.load(std::memory_order_relaxed);
    lnf.darkMode = darkMode;

    const char* menuNames[5] = { "Settings", "Edit", "Algorithm", "Options", "Help" };
    for (int i = 0; i < 5; ++i) {
        menuBtns[i].setComponentID("menu");
        menuBtns[i].setButtonText(menuNames[i]);
        menuBtns[i].onClick = [this, i] { openMenuPopup(i); };
        addAndMakeVisible(menuBtns[i]);
    }

    auto initBtn = [this](juce::TextButton& b) {
        b.setComponentID("flatbtn");
        addAndMakeVisible(b);
    };
    initBtn(undoBtn);
    initBtn(redoBtn);
    initBtn(zoomOutBtn);
    initBtn(zoomInBtn);
    initBtn(fitBtn);

    undoBtn.onClick = [this] { undo(); };
    redoBtn.onClick = [this] { redo(); };
    zoomOutBtn.onClick = [this] { viewSpanSec = std::clamp(viewSpanSec * 1.38, 1.2, 120.0); updateScrollBars(); repaint(); };
    zoomInBtn.onClick  = [this] { viewSpanSec = std::clamp(viewSpanSec / 1.38, 1.2, 120.0); updateScrollBars(); repaint(); };
    fitBtn.onClick     = [this] { fitViewToClip(); repaint(); };

    keyBox.addItemList({"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}, 1);
    scaleBox.addItemList({"Chromatic","Major","Minor","Pent Maj","Pent Min","Harm Min","Dorian"}, 1);
    addAndMakeVisible(keyBox);
    addAndMakeVisible(scaleBox);

    keyAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, "key", keyBox);
    scaleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, "scale", scaleBox);

    hScrollBar.setAutoHide(false);
    vScrollBar.setAutoHide(false);
    hScrollBar.addListener(this);
    vScrollBar.addListener(this);
    addAndMakeVisible(hScrollBar);
    addAndMakeVisible(vScrollBar);

    applyTheme();
    rebuildToolCursors();
    setMouseCursor(getActiveToolCursor());
    setSize(1120, 480);
    startTimerHz(24);
}

ToneBlobAudioProcessorEditor::~ToneBlobAudioProcessorEditor() {
    stopTimer();
    hScrollBar.removeListener(this);
    vScrollBar.removeListener(this);
    setLookAndFeel(nullptr);
}

void ToneBlobAudioProcessorEditor::applyTheme() {
    lnf.darkMode = darkMode;
    keyBox.setColour(juce::ComboBox::textColourId, darkMode ? juce::Colour(0xffe6e8ec) : juce::Colour(0xff1c1f24));
    scaleBox.setColour(juce::ComboBox::textColourId, darkMode ? juce::Colour(0xffe6e8ec) : juce::Colour(0xff1c1f24));
    rebuildToolCursors();
    repaint();
}

void ToneBlobAudioProcessorEditor::rebuildToolCursors() {
    const int size = 26;
    const juce::Rectangle<float> iconRect(1.0f, 1.0f, 24.0f, 24.0f);
    for (int i = 0; i < 14; ++i) {
        const auto tool = static_cast<ToolMode>(i);
        if (tool == ToolMode::Main) {
            toolCursors[i] = juce::MouseCursor::NormalCursor;
            continue;
        }
        juce::Image img(juce::Image::ARGB, size, size, true);
        {
            juce::Graphics ig(img);
            // Crisp single-pass vector halo underneath dark charcoal stroke (matches toolCursors.ts 1-to-1)
            drawToolIcon(ig, tool, iconRect, juce::Colours::white.withAlpha(0.96f), 1.9f);
            drawToolIcon(ig, tool, iconRect, juce::Colour(0xff14161b), 0.0f);
        }
        const int hx = (tool == ToolMode::Draw) ? 4 : (tool == ToolMode::Zoom) ? 11 : 13;
        const int hy = (tool == ToolMode::Draw) ? 22 : (tool == ToolMode::Zoom) ? 11 : 13;
        toolCursors[i] = juce::MouseCursor(img, hx, hy);
    }
    toolCursorsReady = true;
}

juce::MouseCursor ToneBlobAudioProcessorEditor::getActiveToolCursor() const {
    if (!toolCursorsReady) return juce::MouseCursor::NormalCursor;
    const int idx = std::clamp(static_cast<int>(activeTool), 0, 13);
    if (static_cast<ToolMode>(idx) == ToolMode::Main) return juce::MouseCursor::NormalCursor;
    return toolCursors[idx];
}

void ToneBlobAudioProcessorEditor::timerCallback() {
    bool needsRepaint = false;
    auto* src = getPrimaryARASource();
    if (src != nullptr) {
        if (src != lastPrimarySource) {
            lastPrimarySource = src;
            autoFitted = false;
            pendingAnalyze = !src->isAnalyzed;
            analyzeRetryCountdown = 0;
            selectedNoteIndices.clear();
            primarySelectedIndex = -1;
            hoveredNoteIndex = -1;
            voviousNoteIndex = -1;
            hoveredVoviousHandle = VoviousHandle::None;
            needsRepaint = true;
        }
        hostBpm = std::clamp(src->lastHostBpm.load(std::memory_order_relaxed), 40.0, 240.0);
        if (pendingAnalyze && !src->isAnalyzed && !src->isAnalyzing) {
            if (analyzeRetryCountdown > 0) {
                --analyzeRetryCountdown;
            } else {
                src->analyzeFromHost();
                if (src->isAnalyzed) {
                    pendingAnalyze = false;
                    if (!src->detectedNotes.empty()) {
                        fitViewToClip();
                        autoFitted = true;
                    }
                    needsRepaint = true;
                } else {
                    // Host may not have granted sample access yet; retry cleanly in ~0.75s
                    analyzeRetryCountdown = 18;
                }
            }
        } else if (!autoFitted && src->isAnalyzed && !src->detectedNotes.empty()) {
            fitViewToClip();
            autoFitted = true;
            needsRepaint = true;
        }
        const int64_t ph = src->lastPlayheadSample.load(std::memory_order_relaxed);
        const int64_t pph = src->previewPlayheadSample.load(std::memory_order_relaxed);
        const int bpmInt = static_cast<int>(std::round(hostBpm));
        const bool aud = src->auditionActiveFlag.load(std::memory_order_relaxed);
        const size_t nCnt = src->detectedNotes.size();
        if (ph != lastTimerPh || pph != lastTimerPrevPh || bpmInt != lastTimerBpm
            || nCnt != lastTimerNoteCount || aud != lastTimerAudition) {
            lastTimerPh = ph;
            lastTimerPrevPh = pph;
            lastTimerBpm = bpmInt;
            lastTimerNoteCount = nCnt;
            lastTimerAudition = aud;
            needsRepaint = true;
        }
    }
    if (needsRepaint) repaint();
}

ToneBlobARAAudioSource* ToneBlobAudioProcessorEditor::getPrimaryARASource() const noexcept {
    if (!isARAEditorView()) return nullptr;
    if (auto* view = getARAEditorView()) {
        // Prefer the active Cubase selection so switching vocal events works immediately
        const auto& sel = view->getViewSelection();
        for (auto* reg : sel.getPlaybackRegions()) {
            if (reg != nullptr) {
                if (auto* mod = reg->getAudioModification()) {
                    if (auto* src = dynamic_cast<ToneBlobARAAudioSource*>(mod->getAudioSource())) return src;
                }
            }
        }
        for (auto* reg : sel.getEffectivePlaybackRegions()) {
            if (reg != nullptr) {
                if (auto* mod = reg->getAudioModification()) {
                    if (auto* src = dynamic_cast<ToneBlobARAAudioSource*>(mod->getAudioSource())) return src;
                }
            }
        }
        if (auto* dc = view->getDocumentController()) {
            if (auto* doc = dc->getDocument()) {
                const auto& sources = doc->getAudioSources();
                if (!sources.empty()) return dynamic_cast<ToneBlobARAAudioSource*>(sources[0]);
            }
        }
    }
    return nullptr;
}

void ToneBlobAudioProcessorEditor::syncNotesToAudio() {
    if (auto* src = getPrimaryARASource()) {
        src->publishNotesSnapshot();
    }
}

juce::Rectangle<float> ToneBlobAudioProcessorEditor::getEditorPlotBounds() const noexcept {
    const float railW = (showTrackRail && !isCompactWidth) ? kTrackRailW : 0.0f;
    return juce::Rectangle<float>(
        railW + kRulerW,
        kMenuBarH + kToolbarH + kTimeRulerH,
        std::max(160.0f, static_cast<float>(getWidth()) - railW - kRulerW - kScrollBarSize),
        std::max(80.0f, static_cast<float>(getHeight()) - kMenuBarH - kToolbarH - kTimeRulerH - kScrollBarSize)
    );
}

float ToneBlobAudioProcessorEditor::timeToScreenX(double sec, const juce::Rectangle<float>& plot) const noexcept {
    return plot.getX() + static_cast<float>(((sec - viewStartSec) / std::max(0.25, viewSpanSec)) * plot.getWidth());
}

double ToneBlobAudioProcessorEditor::screenXToTime(float x, const juce::Rectangle<float>& plot) const noexcept {
    return viewStartSec + ((static_cast<double>(x - plot.getX()) / std::max(1.0, static_cast<double>(plot.getWidth()))) * viewSpanSec);
}

float ToneBlobAudioProcessorEditor::midiToScreenY(float midi, const juce::Rectangle<float>& plot) const noexcept {
    return juce::jmap(midi, viewMinMidi, viewMaxMidi, plot.getBottom(), plot.getY());
}

float ToneBlobAudioProcessorEditor::screenYToMidi(float y, const juce::Rectangle<float>& plot) const noexcept {
    return juce::jmap(y, plot.getBottom(), plot.getY(), viewMinMidi, viewMaxMidi);
}

juce::Rectangle<float> ToneBlobAudioProcessorEditor::getTrackToggleRect() const noexcept {
    return { 8.0f, kMenuBarH + 8.0f, 26.0f, 26.0f };
}

juce::Rectangle<float> ToneBlobAudioProcessorEditor::getPlayToggleRect() const noexcept {
    return { 242.0f, kMenuBarH + 8.0f, 26.0f, 26.0f };
}

void ToneBlobAudioProcessorEditor::auditionNoteAt(int index) const noexcept {
    auto* src = getPrimaryARASource();
    if (src == nullptr || index < 0 || static_cast<size_t>(index) >= src->detectedNotes.size()) return;
    const auto& b = src->detectedNotes[static_cast<size_t>(index)];
    if (b.endSample <= b.startSample) return;
    const float shift = isBypassed ? 0.0f : std::clamp(b.targetMidi - b.origMidi, -24.0f, 24.0f);
    const float formant = isBypassed ? 0.0f : b.formantShift;
    const float gain = isBypassed ? 0.0f : b.gainDb;
    src->triggerNoteAudition(b.startSample, b.endSample, shift, formant, gain);
}

juce::Rectangle<float> ToneBlobAudioProcessorEditor::getModeToggleRect(int index) const noexcept {
    return { modeStripX + static_cast<float>(index) * 26.0f, kMenuBarH + 8.0f, 26.0f, 26.0f };
}

juce::Rectangle<float> ToneBlobAudioProcessorEditor::getToolButtonRect(int index) const noexcept {
    return { toolStripX + static_cast<float>(index) * 27.0f, kMenuBarH + 8.0f, 27.0f, 26.0f };
}

juce::Rectangle<float> ToneBlobAudioProcessorEditor::getMacroBtnRect(int index) const noexcept {
    // 0: Pitch, 1: Time, 2: Level, 3: Vibrato
    const float x = macroStripX + static_cast<float>(index) * 28.0f;
    return { x, kMenuBarH + 8.0f, 26.0f, 26.0f };
}

int ToneBlobAudioProcessorEditor::hitTestToolStrip(juce::Point<float> pt) const noexcept {
    for (int i = 0; i < kNumStripTools; ++i) {
        if (getToolButtonRect(i).contains(pt)) return i;
    }
    return -1;
}

juce::Rectangle<float> ToneBlobAudioProcessorEditor::getPaletteBounds() const noexcept {
    const float w = static_cast<float>(kPaletteCols * kPaletteCell);
    const float h = static_cast<float>(kPaletteRows * kPaletteCell);
    const float px = std::clamp(paletteOrigin.x - 18.0f, 8.0f, std::max(8.0f, static_cast<float>(getWidth()) - w - 8.0f));
    const float py = std::clamp(paletteOrigin.y - 18.0f, 34.0f, std::max(34.0f, static_cast<float>(getHeight()) - h - 8.0f));
    return { px, py, w, h };
}

int ToneBlobAudioProcessorEditor::hitTestPaletteIndex(juce::Point<float> pt) const noexcept {
    const auto pb = getPaletteBounds();
    if (!pb.contains(pt)) return -1;
    const int c = std::clamp(static_cast<int>((pt.x - pb.getX()) / kPaletteCell), 0, kPaletteCols - 1);
    const int r = std::clamp(static_cast<int>((pt.y - pb.getY()) / kPaletteCell), 0, kPaletteRows - 1);
    return kPaletteGrid[r][c];
}

ToneBlobAudioProcessorEditor::ToolMode ToneBlobAudioProcessorEditor::hitTestPalette(juce::Point<float> pt) const noexcept {
    const int id = hitTestPaletteIndex(pt);
    if (id >= 0 && id < kNumPaletteTools) return kAllTools[id];
    return activeTool;
}

juce::String ToneBlobAudioProcessorEditor::formatMidiLabel(float midi) const {
    const int rounded = static_cast<int>(std::round(midi));
    const int pc = ((rounded % 12) + 12) % 12;
    const int oct = rounded / 12 - 1;
    const int cents = static_cast<int>(std::round((midi - static_cast<float>(rounded)) * 100.0f));
    const juce::String sign = cents >= 0 ? "+" : "";
    return juce::String(kNoteNames[pc]) + juce::String(oct) + " " + sign + juce::String(cents) + juce::String::fromUTF8("\xc2\xa2");
}

void ToneBlobAudioProcessorEditor::scrollBarMoved(juce::ScrollBar* bar, double newRangeStart) {
    if (bar == &hScrollBar) {
        viewStartSec = std::max(0.0, newRangeStart);
    } else if (bar == &vScrollBar) {
        const float span = viewMaxMidi - viewMinMidi;
        const float newTop = kMaxMidiLimit - static_cast<float>(newRangeStart);
        viewMaxMidi = std::clamp(newTop, kMinMidiLimit + span, kMaxMidiLimit);
        viewMinMidi = viewMaxMidi - span;
    }
    repaint();
}

void ToneBlobAudioProcessorEditor::updateScrollBars() noexcept {
    double totalSec = 10.0;
    if (auto* src = getPrimaryARASource()) {
        const double sr = std::max(8000.0, src->getSampleRate());
        totalSec = std::max(2.0, static_cast<double>(src->getSampleCount()) / sr);
    }
    viewSpanSec = std::clamp(viewSpanSec, 1.2, std::max(2.0, totalSec));
    viewStartSec = std::clamp(viewStartSec, 0.0, std::max(0.0, totalSec - viewSpanSec));
    hScrollBar.setRangeLimits(0.0, totalSec, juce::dontSendNotification);
    hScrollBar.setCurrentRange(viewStartSec, viewSpanSec, juce::dontSendNotification);

    const float vSpan = std::clamp(viewMaxMidi - viewMinMidi, 8.0f, kMaxMidiLimit - kMinMidiLimit);
    viewMaxMidi = std::clamp(viewMaxMidi, kMinMidiLimit + vSpan, kMaxMidiLimit);
    viewMinMidi = viewMaxMidi - vSpan;
    vScrollBar.setRangeLimits(0.0, static_cast<double>(kMaxMidiLimit - kMinMidiLimit), juce::dontSendNotification);
    vScrollBar.setCurrentRange(static_cast<double>(kMaxMidiLimit - viewMaxMidi), static_cast<double>(vSpan), juce::dontSendNotification);
}

void ToneBlobAudioProcessorEditor::fitViewToClip() noexcept {
    auto* src = getPrimaryARASource();
    if (src == nullptr || src->detectedNotes.empty()) {
        updateScrollBars();
        return;
    }
    const double sr = std::max(8000.0, src->getSampleRate());
    const double totalSec = std::max(2.0, static_cast<double>(src->getSampleCount()) / sr);
    const double firstSec = static_cast<double>(src->detectedNotes.front().startSample) / sr;
    const double lastSec = static_cast<double>(src->detectedNotes.back().endSample) / sr;
    float lo = 120.0f, hi = 0.0f;
    for (const auto& b : src->detectedNotes) {
        lo = std::min(lo, std::min(b.origMidi, b.targetMidi));
        hi = std::max(hi, std::max(b.origMidi, b.targetMidi));
    }
    viewMinMidi = std::max(kMinMidiLimit, std::floor(lo - 2.5f));
    viewMaxMidi = std::min(kMaxMidiLimit, std::ceil(hi + 2.5f));
    if (viewMaxMidi - viewMinMidi < 12.0f) {
        const float mid = 0.5f * (viewMinMidi + viewMaxMidi);
        viewMinMidi = std::max(kMinMidiLimit, mid - 6.0f);
        viewMaxMidi = std::min(kMaxMidiLimit, viewMinMidi + 12.0f);
    }
    const double contentSpan = std::max(3.5, lastSec - firstSec + 0.8);
    viewSpanSec = std::clamp(std::min(contentSpan, 8.5), 2.5, totalSec);
    viewStartSec = std::clamp(firstSec - 0.25, 0.0, std::max(0.0, totalSec - viewSpanSec));
    updateScrollBars();
}

void ToneBlobAudioProcessorEditor::pushUndo() {
    auto* src = getPrimaryARASource();
    if (src == nullptr) return;
    undoStack.push_back(src->detectedNotes);
    if (undoStack.size() > 40) undoStack.erase(undoStack.begin());
    redoStack.clear();
}

void ToneBlobAudioProcessorEditor::undo() {
    auto* src = getPrimaryARASource();
    if (src == nullptr || undoStack.empty()) return;
    redoStack.push_back(src->detectedNotes);
    src->detectedNotes = undoStack.back();
    undoStack.pop_back();
    selectedNoteIndices.clear();
    primarySelectedIndex = -1;
    hoveredNoteIndex = -1;
    voviousNoteIndex = -1;
    hoveredVoviousHandle = VoviousHandle::None;
    syncNotesToAudio();
    repaint();
}

void ToneBlobAudioProcessorEditor::redo() {
    auto* src = getPrimaryARASource();
    if (src == nullptr || redoStack.empty()) return;
    undoStack.push_back(src->detectedNotes);
    src->detectedNotes = redoStack.back();
    redoStack.pop_back();
    selectedNoteIndices.clear();
    primarySelectedIndex = -1;
    hoveredNoteIndex = -1;
    voviousNoteIndex = -1;
    hoveredVoviousHandle = VoviousHandle::None;
    syncNotesToAudio();
    repaint();
}

void ToneBlobAudioProcessorEditor::openMenuPopup(int menuIndex) {
    juce::PopupMenu m;
    const auto params = audioProcessor.readPitchParams();
    if (menuIndex == 0) {
        m.addItem(1, "Show Track List", true, showTrackRail);
        m.addItem(2, "Fit View to Vocal");
        m.addSeparator();
        m.addItem(3, "Re-analyze Audio Clip");
    } else if (menuIndex == 1) {
        m.addItem(10, "Undo", !undoStack.empty());
        m.addItem(11, "Redo", !redoStack.empty());
        m.addSeparator();
        m.addItem(12, "Select All Notes");
        m.addItem(13, "Snap Notes to Scale");
        m.addItem(14, "Flatten Drift & Vibrato");
        m.addItem(16, "Clear Custom Curve (Del)");
        m.addItem(15, "Reset All Notes to Original");
    } else if (menuIndex == 2) {
        const int alg = audioProcessor.algorithmMode.load(std::memory_order_relaxed);
        m.addItem(20, "Melodic (Vocal)", true, alg == 0);
        m.addItem(21, "Universal", true, alg == 1);
        m.addItem(22, "Percussive", true, alg == 2);
    } else if (menuIndex == 3) {
        m.addItem(33, darkMode ? "Switch to Classic Light Theme" : "Switch to Dark Studio Theme");
        m.addSeparator();
        m.addItem(30, "Correct Pitch Macro...");
        m.addItem(34, "Quantize Time Macro...");
        m.addItem(31, "Note Leveling Macro...");
        m.addItem(32, "Tail Vibrato Generator...");
    } else {
        m.addItem(40, "MeLuadyne v1.1.9 (ARA2 VST3)", false);
        m.addSeparator();
        m.addItem(41, "Right-click hold + drag: Tool Palette", false);
        m.addItem(42, "Double-click note: Snap to Scale", false);
        m.addItem(43, "Double-click empty space: Vocal Play/Stop", false);
        m.addItem(44, "Ctrl/Cmd + Wheel: Zoom Time", false);
        m.addItem(45, "Shift + Wheel: Scroll Horizontal", false);
        m.addItem(46, "Pitch Tool: Drag golden arc to smooth", false);
    }
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&menuBtns[menuIndex]), [this, params](int res) {
        auto* src = getPrimaryARASource();
        if (res == 1) { showTrackRail = !showTrackRail; resized(); repaint(); }
        else if (res == 2) { fitViewToClip(); repaint(); }
        else if (res == 3 && src) {
            src->isAnalyzed = false;
            autoFitted = false;
            pendingAnalyze = true;
            analyzeRetryCountdown = 0;
            voviousNoteIndex = -1;
            hoveredVoviousHandle = VoviousHandle::None;
            repaint();
        }
        else if ((res == 20 || res == 21 || res == 22) && src) {
            audioProcessor.algorithmMode.store(res - 20, std::memory_order_relaxed);
            src->isAnalyzed = false;
            autoFitted = false;
            pendingAnalyze = true;
            analyzeRetryCountdown = 0;
            repaint();
        }
        else if (res == 10) undo();
        else if (res == 11) redo();
        else if (res == 12 && src) {
            selectedNoteIndices.clear();
            for (int i = 0; i < static_cast<int>(src->detectedNotes.size()); ++i) selectedNoteIndices.insert(i);
            primarySelectedIndex = src->detectedNotes.empty() ? -1 : 0;
            repaint();
        } else if (res == 13 && src) {
            pushUndo();
            for (size_t i = 0; i < src->detectedNotes.size(); ++i) {
                if (selectedNoteIndices.empty() || selectedNoteIndices.count(static_cast<int>(i)) > 0) {
                    auto& b = src->detectedNotes[i];
                    if (!b.isSibilant)
                        b.targetMidi = toneblob::OfflinePitchEngine::snapToScale(b.origMidi, params.keyRoot, params.scale);
                }
            }
            syncNotesToAudio();
            repaint();
        } else if (res == 14 && src) {
            pushUndo();
            for (size_t i = 0; i < src->detectedNotes.size(); ++i) {
                if (selectedNoteIndices.empty() || selectedNoteIndices.count(static_cast<int>(i)) > 0) {
                    src->detectedNotes[i].driftPct = 0.0f;
                    src->detectedNotes[i].modulationPct = 0.0f;
                }
            }
            syncNotesToAudio();
            repaint();
        } else if (res == 16 && src) {
            pushUndo();
            for (size_t i = 0; i < src->detectedNotes.size(); ++i) {
                if (selectedNoteIndices.empty() || selectedNoteIndices.count(static_cast<int>(i)) > 0) {
                    src->detectedNotes[i].customCurve.clear();
                }
            }
            syncNotesToAudio();
            repaint();
        } else if (res == 15 && src) {
            pushUndo();
            for (auto& b : src->detectedNotes) {
                b.targetMidi = b.origMidi;
                b.startSample = b.origStartSample;
                b.endSample = b.origEndSample;
                b.driftPct = 100.0f;
                b.modulationPct = 100.0f;
                b.formantShift = 0.0f;
                b.gainDb = 0.0f;
                b.attackPct = 100.0f;
                b.transitionMs = 18.0f;
                b.transitionSmoothPct = 20.0f;
                b.vibEnabled = false;
                b.customCurve.clear();
            }
            syncNotesToAudio();
            repaint();
        } else if (res == 33) {
            darkMode = !darkMode;
            audioProcessor.editorDarkMode.store(darkMode, std::memory_order_relaxed);
            applyTheme();
        } else if (res == 30) openPitchMacroPopup();
        else if (res == 34) openTimeMacroPopup();
        else if (res == 31) openLevelMacroPopup();
        else if (res == 32) openVibratoPopup();
    });
}

void ToneBlobAudioProcessorEditor::openPitchMacroPopup() {
    juce::PopupMenu m;
    m.addSectionHeader("Correct Pitch Macro");
    m.addItem(1, "Center 50% (Gentle)");
    m.addItem(2, "Center 85% (Natural Studio)");
    m.addItem(3, "Center 100% (Hard Snap to Scale)");
    m.addSeparator();
    m.addItem(4, "Reduce Drift 50%");
    m.addItem(5, "Flatten Drift 0%");
    m.addItem(6, "Center 85% + Drift 35% (Recommended)");
    const auto r = getMacroBtnRect(0).toNearestInt();
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(r)), [this](int res) {
        auto* src = getPrimaryARASource();
        if (!src || res == 0) return;
        const auto params = audioProcessor.readPitchParams();
        pushUndo();
        for (size_t i = 0; i < src->detectedNotes.size(); ++i) {
            if (!selectedNoteIndices.empty() && selectedNoteIndices.count(static_cast<int>(i)) == 0) continue;
            auto& b = src->detectedNotes[i];
            if (b.isSibilant) continue;
            const float target = snapToScale
                ? toneblob::OfflinePitchEngine::snapToScale(b.origMidi, params.keyRoot, params.scale)
                : std::round(b.origMidi);
            if (res == 1) b.targetMidi = b.origMidi + (target - b.origMidi) * 0.50f;
            else if (res == 2) b.targetMidi = b.origMidi + (target - b.origMidi) * 0.85f;
            else if (res == 3) b.targetMidi = target;
            else if (res == 4) b.driftPct = 50.0f;
            else if (res == 5) b.driftPct = 0.0f;
            else if (res == 6) { b.targetMidi = b.origMidi + (target - b.origMidi) * 0.85f; b.driftPct = 35.0f; }
        }
        syncNotesToAudio();
        repaint();
    });
}

void ToneBlobAudioProcessorEditor::openTimeMacroPopup() {
    juce::PopupMenu m;
    m.addSectionHeader("Quantize Time Macro (1/8 Grid)");
    m.addItem(1, "Intensity 50% (Natural)");
    m.addItem(2, "Intensity 75% (Tight)");
    m.addItem(3, "Intensity 100% (Snap to Grid)");
    m.addSeparator();
    m.addItem(4, "Reset Timing to Original");
    const auto r = getMacroBtnRect(1).toNearestInt();
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(r)), [this](int res) {
        auto* src = getPrimaryARASource();
        if (!src || res == 0) return;
        const double sr = std::max(8000.0, src->getSampleRate());
        const double stepSec = (60.0 / std::max(40.0, hostBpm)) * 0.5; // 1/8 note
        pushUndo();
        for (size_t i = 0; i < src->detectedNotes.size(); ++i) {
            if (!selectedNoteIndices.empty() && selectedNoteIndices.count(static_cast<int>(i)) == 0) continue;
            auto& b = src->detectedNotes[i];
            if (res == 4) {
                b.startSample = b.origStartSample;
                b.endSample = b.origEndSample;
            } else {
                const float amt = res == 1 ? 0.5f : res == 2 ? 0.75f : 1.0f;
                const double startSec = static_cast<double>(b.startSample) / sr;
                const double snapped = std::round(startSec / stepSec) * stepSec;
                const int64_t delta = static_cast<int64_t>((snapped - startSec) * amt * sr);
                const int64_t dur = std::max<int64_t>(256, b.endSample - b.startSample);
                b.startSample = std::max<int64_t>(0, b.startSample + delta);
                b.endSample = b.startSample + dur;
            }
        }
        syncNotesToAudio();
        repaint();
    });
}

void ToneBlobAudioProcessorEditor::openLevelMacroPopup() {
    juce::PopupMenu m;
    m.addSectionHeader("Leveling Macro (Melodyne 5)");
    m.addItem(1, "Quiet +35% / Loud -35% (Balanced)");
    m.addItem(2, "Quiet +60% / Loud -50% (Tight Pop)");
    m.addItem(3, "Boost Quiet +80% Only");
    m.addItem(4, "Tame Loud -60% Only");
    m.addItem(5, "Sibilants -4 dB");
    m.addSeparator();
    m.addItem(6, "Reset All Gains (0 dB)");
    const auto r = getMacroBtnRect(2).toNearestInt();
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(r)), [this](int res) {
        auto* src = getPrimaryARASource();
        if (!src || res == 0 || src->detectedNotes.empty()) return;
        pushUndo();
        if (res == 6) {
            for (auto& b : src->detectedNotes) b.gainDb = 0.0f;
            syncNotesToAudio(); repaint(); return;
        }
        if (res == 5) {
            for (auto& b : src->detectedNotes) if (b.isSibilant) b.gainDb = std::clamp(b.gainDb - 4.0f, -18.0f, 12.0f);
            syncNotesToAudio(); repaint(); return;
        }
        float qPct = 35.0f, lPct = 35.0f;
        if (res == 2) { qPct = 60.0f; lPct = 50.0f; }
        else if (res == 3) { qPct = 80.0f; lPct = 0.0f; }
        else if (res == 4) { qPct = 0.0f; lPct = 60.0f; }
        float avgAmp = 0.0f;
        int cnt = 0;
        for (const auto& b : src->detectedNotes) {
            if (!b.envPeaks.empty()) {
                float s = 0.0f; for (float p : b.envPeaks) s += p;
                avgAmp += s / static_cast<float>(b.envPeaks.size()); cnt++;
            }
        }
        avgAmp = cnt > 0 ? std::max(0.05f, avgAmp / static_cast<float>(cnt)) : 0.5f;
        for (size_t i = 0; i < src->detectedNotes.size(); ++i) {
            if (!selectedNoteIndices.empty() && selectedNoteIndices.count(static_cast<int>(i)) == 0) continue;
            auto& b = src->detectedNotes[i];
            if (b.isSibilant) continue;
            float noteAmp = avgAmp;
            if (!b.envPeaks.empty()) {
                float s = 0.0f; for (float p : b.envPeaks) s += p;
                noteAmp = std::max(0.05f, s / static_cast<float>(b.envPeaks.size()));
            }
            const float diffDb = 20.0f * std::log10(avgAmp / noteAmp);
            const float amt = diffDb > 0.0f ? (qPct / 100.0f) : (lPct / 100.0f);
            b.gainDb = std::clamp(diffDb * amt, -14.0f, 12.0f);
        }
        syncNotesToAudio();
        repaint();
    });
}

void ToneBlobAudioProcessorEditor::openVibratoPopup() {
    juce::PopupMenu m;
    m.addSectionHeader("Tail Vibrato Generator");
    m.addItem(1, "Natural (38c / 42% / 5.4 Hz)");
    m.addItem(2, "Ballad (54c / 32% / 5.1 Hz)");
    m.addItem(3, "Pop (30c / 48% / 6.0 Hz)");
    m.addItem(4, "R&B (68c / 26% / 6.4 Hz)");
    m.addSeparator();
    m.addItem(5, "Disable Vibrato");
    const auto r = getMacroBtnRect(3).toNearestInt();
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(r)), [this](int res) {
        auto* src = getPrimaryARASource();
        if (!src || res == 0) return;
        pushUndo();
        for (size_t i = 0; i < src->detectedNotes.size(); ++i) {
            if (!selectedNoteIndices.empty() && selectedNoteIndices.count(static_cast<int>(i)) == 0) continue;
            auto& b = src->detectedNotes[i];
            if (b.isSibilant) continue;
            if (res == 5) { b.vibEnabled = false; b.vibDepthCents = 0.0f; continue; }
            b.vibEnabled = true;
            if (res == 1) { b.vibDepthCents = 38.0f; b.vibOnsetPct = 42.0f; b.vibRateHz = 5.4f; b.vibNaturalPct = 78.0f; b.vibFadeInPct = 45.0f; }
            else if (res == 2) { b.vibDepthCents = 54.0f; b.vibOnsetPct = 32.0f; b.vibRateHz = 5.1f; b.vibNaturalPct = 85.0f; b.vibFadeInPct = 52.0f; }
            else if (res == 3) { b.vibDepthCents = 30.0f; b.vibOnsetPct = 48.0f; b.vibRateHz = 6.0f; b.vibNaturalPct = 55.0f; b.vibFadeInPct = 38.0f; }
            else if (res == 4) { b.vibDepthCents = 68.0f; b.vibOnsetPct = 26.0f; b.vibRateHz = 6.4f; b.vibNaturalPct = 70.0f; b.vibFadeInPct = 40.0f; }
        }
        syncNotesToAudio();
        repaint();
    });
}

// ============================================================================
// Crisp Vector Icons matching MelodyneToolIcons.tsx 1-to-1
// ============================================================================
void ToneBlobAudioProcessorEditor::drawToolIcon(juce::Graphics& g, ToolMode t,
                                                juce::Rectangle<float> r, juce::Colour col,
                                                float strokeBoost) const {
    const bool isHalo = strokeBoost > 0.0f;
    g.setColour(col);
    const float cx = r.getCentreX();
    const float cy = r.getCentreY();
    const float s = std::min(r.getWidth(), r.getHeight()) / 24.0f;
    auto px = [cx, s](float x) { return cx + (x - 12.0f) * s; };
    auto py = [cy, s](float y) { return cy + (y - 12.0f) * s; };
    const float baseW = std::max(1.25f, 1.85f * s) + strokeBoost;
    const juce::PathStrokeType st(baseW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path p;

    switch (t) {
        case ToolMode::Main:
            p.startNewSubPath(px(6.5f), py(3.5f)); p.lineTo(px(17.5f), py(12.8f));
            p.lineTo(px(12.3f), py(13.7f)); p.lineTo(px(15.0f), py(19.6f));
            p.lineTo(px(12.4f), py(20.7f)); p.lineTo(px(9.8f), py(14.8f));
            p.lineTo(px(6.5f), py(18.0f)); p.closeSubPath();
            if (isHalo) g.strokePath(p, st);
            g.fillPath(p);
            return;
        case ToolMode::Pitch:
            p.startNewSubPath(px(12.0f), py(3.0f)); p.lineTo(px(12.0f), py(7.5f));
            p.startNewSubPath(px(9.5f), py(5.6f)); p.lineTo(px(12.0f), py(3.0f)); p.lineTo(px(14.5f), py(5.6f));
            p.startNewSubPath(px(12.0f), py(21.0f)); p.lineTo(px(12.0f), py(16.5f));
            p.startNewSubPath(px(9.5f), py(18.4f)); p.lineTo(px(12.0f), py(21.0f)); p.lineTo(px(14.5f), py(18.4f));
            g.strokePath(p, st);
            g.drawEllipse(px(7.6f), py(9.5f), 8.8f * s, 5.0f * s, std::max(1.2f, 1.9f * s) + strokeBoost);
            return;
        case ToolMode::Modulation:
            p.startNewSubPath(px(12.0f), py(3.0f)); p.lineTo(px(12.0f), py(21.0f));
            p.startNewSubPath(px(9.6f), py(5.4f)); p.lineTo(px(12.0f), py(3.0f)); p.lineTo(px(14.4f), py(5.4f));
            p.startNewSubPath(px(9.6f), py(18.6f)); p.lineTo(px(12.0f), py(21.0f)); p.lineTo(px(14.4f), py(18.6f));
            p.startNewSubPath(px(4.2f), py(13.0f));
            p.cubicTo(px(6.2f), py(7.5f), px(8.5f), py(16.5f), px(12.0f), py(12.0f));
            p.cubicTo(px(15.5f), py(7.5f), px(17.8f), py(16.5f), px(19.8f), py(11.0f));
            g.strokePath(p, st);
            return;
        case ToolMode::Drift:
            p.startNewSubPath(px(4.0f), py(15.2f));
            p.cubicTo(px(6.8f), py(15.2f), px(8.8f), py(9.2f), px(12.2f), py(9.2f));
            p.cubicTo(px(15.6f), py(9.2f), px(17.4f), py(14.8f), px(20.0f), py(14.8f));
            // Top down-pointing arrow
            p.startNewSubPath(px(6.2f), py(4.5f)); p.lineTo(px(6.2f), py(10.5f));
            p.startNewSubPath(px(4.4f), py(8.7f)); p.lineTo(px(6.2f), py(10.5f)); p.lineTo(px(8.0f), py(8.7f));
            // Bottom up-pointing arrow
            p.startNewSubPath(px(17.8f), py(19.5f)); p.lineTo(px(17.8f), py(13.5f));
            p.startNewSubPath(px(16.0f), py(15.3f)); p.lineTo(px(17.8f), py(13.5f)); p.lineTo(px(19.6f), py(15.3f));
            g.strokePath(p, st);
            return;
        case ToolMode::Formant:
            p.startNewSubPath(px(3.0f), py(18.5f)); p.lineTo(px(21.0f), py(18.5f));
            p.startNewSubPath(px(5.5f), py(18.5f)); p.lineTo(px(5.5f), py(9.5f));
            p.startNewSubPath(px(8.8f), py(18.5f)); p.lineTo(px(8.8f), py(13.0f));
            p.startNewSubPath(px(12.0f), py(18.5f)); p.lineTo(px(12.0f), py(6.5f));
            p.startNewSubPath(px(15.2f), py(18.5f)); p.lineTo(px(15.2f), py(11.5f));
            p.startNewSubPath(px(18.5f), py(18.5f)); p.lineTo(px(18.5f), py(15.0f));
            g.strokePath(p, juce::PathStrokeType(std::max(1.3f, 2.0f * s) + strokeBoost,
                                                 juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            return;
        case ToolMode::Amplitude:
            p.startNewSubPath(px(5.0f), py(4.0f)); p.lineTo(px(19.0f), py(4.0f));
            p.startNewSubPath(px(5.0f), py(20.0f)); p.lineTo(px(19.0f), py(20.0f));
            g.strokePath(p, juce::PathStrokeType(std::max(1.3f, 2.0f * s) + strokeBoost,
                                                 juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            p.clear();
            p.startNewSubPath(px(12.0f), py(7.5f)); p.lineTo(px(12.0f), py(16.5f));
            p.startNewSubPath(px(9.0f), py(10.2f)); p.lineTo(px(12.0f), py(7.5f)); p.lineTo(px(15.0f), py(10.2f));
            p.startNewSubPath(px(9.0f), py(13.8f)); p.lineTo(px(12.0f), py(16.5f)); p.lineTo(px(15.0f), py(13.8f));
            g.strokePath(p, st);
            return;
        case ToolMode::Sibilant:
            for (float yy = 4.0f; yy < 19.5f; yy += 4.2f) {
                p.startNewSubPath(px(5.0f), py(yy));
                p.lineTo(px(5.0f), py(std::min(20.0f, yy + 2.0f)));
            }
            p.startNewSubPath(px(11.0f), py(4.0f)); p.lineTo(px(11.0f), py(20.0f));
            p.startNewSubPath(px(14.5f), py(9.0f)); p.lineTo(px(14.5f), py(15.0f));
            p.startNewSubPath(px(17.5f), py(6.5f)); p.lineTo(px(17.5f), py(17.5f));
            p.startNewSubPath(px(20.5f), py(10.5f)); p.lineTo(px(20.5f), py(13.5f));
            p.startNewSubPath(px(7.5f), py(12.0f)); p.lineTo(px(10.0f), py(12.0f));
            g.strokePath(p, st);
            return;
        case ToolMode::Timing:
            if (isHalo) g.drawEllipse(px(9.7f), py(9.7f), 4.6f * s, 4.6f * s, strokeBoost);
            g.fillEllipse(px(9.7f), py(9.7f), 4.6f * s, 4.6f * s);
            p.startNewSubPath(px(3.5f), py(12.0f)); p.lineTo(px(9.2f), py(12.0f));
            p.startNewSubPath(px(6.0f), py(9.2f)); p.lineTo(px(3.5f), py(12.0f)); p.lineTo(px(6.0f), py(14.8f));
            p.startNewSubPath(px(20.5f), py(12.0f)); p.lineTo(px(14.8f), py(12.0f));
            p.startNewSubPath(px(18.0f), py(9.2f)); p.lineTo(px(20.5f), py(12.0f)); p.lineTo(px(18.0f), py(14.8f));
            g.strokePath(p, st);
            return;
        case ToolMode::Attack:
            if (isHalo) g.drawEllipse(px(9.8f), py(9.8f), 4.4f * s, 4.4f * s, strokeBoost);
            g.fillEllipse(px(9.8f), py(9.8f), 4.4f * s, 4.4f * s);
            p.startNewSubPath(px(12.0f), py(4.0f)); p.lineTo(px(12.0f), py(20.0f));
            p.startNewSubPath(px(9.8f), py(6.0f)); p.lineTo(px(12.0f), py(4.0f)); p.lineTo(px(14.2f), py(6.0f));
            p.startNewSubPath(px(9.8f), py(18.0f)); p.lineTo(px(12.0f), py(20.0f)); p.lineTo(px(14.2f), py(18.0f));
            p.startNewSubPath(px(4.0f), py(12.0f)); p.lineTo(px(20.0f), py(12.0f));
            p.startNewSubPath(px(6.0f), py(9.8f)); p.lineTo(px(4.0f), py(12.0f)); p.lineTo(px(6.0f), py(14.2f));
            p.startNewSubPath(px(18.0f), py(9.8f)); p.lineTo(px(20.0f), py(12.0f)); p.lineTo(px(18.0f), py(14.2f));
            g.strokePath(p, st);
            return;
        case ToolMode::Split:
            for (float yy = 4.0f; yy < 19.5f; yy += 4.6f) {
                p.startNewSubPath(px(12.0f), py(yy));
                p.lineTo(px(12.0f), py(std::min(20.0f, yy + 2.4f)));
            }
            p.startNewSubPath(px(3.5f), py(12.0f)); p.lineTo(px(9.0f), py(12.0f));
            p.startNewSubPath(px(6.2f), py(9.6f)); p.lineTo(px(9.0f), py(12.0f)); p.lineTo(px(6.2f), py(14.4f));
            p.startNewSubPath(px(20.5f), py(12.0f)); p.lineTo(px(15.0f), py(12.0f));
            p.startNewSubPath(px(17.8f), py(9.6f)); p.lineTo(px(15.0f), py(12.0f)); p.lineTo(px(17.8f), py(14.4f));
            g.strokePath(p, st);
            return;
        case ToolMode::Fade: {
            juce::Path trap;
            trap.startNewSubPath(px(5.5f), py(18.5f));
            trap.lineTo(px(9.5f), py(7.0f));
            trap.lineTo(px(14.5f), py(7.0f));
            trap.lineTo(px(18.5f), py(18.5f));
            if (!isHalo) {
                juce::Path trapFill(trap);
                trapFill.closeSubPath();
                g.setColour(col.withMultipliedAlpha(0.14f));
                g.fillPath(trapFill);
                g.setColour(col);
            }
            g.strokePath(trap, st);
            p.startNewSubPath(px(3.5f), py(18.5f)); p.lineTo(px(20.5f), py(18.5f));
            p.startNewSubPath(px(12.0f), py(7.0f)); p.lineTo(px(12.0f), py(18.5f));
            g.strokePath(p, st);
            return;
        }
        case ToolMode::Draw: {
            // Pointed artist brush pointing diagonally to bottom-left tip (3.2, 20.8)
            juce::Path handle;
            handle.startNewSubPath(px(18.6f), py(3.4f));
            handle.cubicTo(px(19.8f), py(2.2f), px(21.8f), py(4.2f), px(20.6f), py(5.4f));
            handle.lineTo(px(12.6f), py(13.4f));
            handle.lineTo(px(10.6f), py(11.4f));
            handle.closeSubPath();
            if (!isHalo) {
                g.setColour(col.withMultipliedAlpha(0.18f));
                g.fillPath(handle);
                g.setColour(col);
            }
            g.strokePath(handle, st);

            juce::Path ferrule;
            ferrule.startNewSubPath(px(11.6f), py(12.4f));
            ferrule.lineTo(px(9.2f), py(14.8f));
            g.strokePath(ferrule, juce::PathStrokeType(std::max(1.6f, 2.3f * s) + strokeBoost,
                                                       juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            juce::Path tip;
            tip.startNewSubPath(px(9.6f), py(14.4f));
            tip.cubicTo(px(7.2f), py(14.2f), px(5.4f), py(15.6f), px(4.8f), py(18.0f));
            tip.cubicTo(px(4.4f), py(19.3f), px(3.9f), py(20.1f), px(3.2f), py(20.8f));
            tip.cubicTo(px(5.2f), py(20.6f), px(7.4f), py(20.2f), px(8.7f), py(18.8f));
            tip.cubicTo(px(10.0f), py(17.5f), px(10.2f), py(15.8f), px(9.6f), py(14.4f));
            tip.closeSubPath();
            if (isHalo) g.strokePath(tip, st);
            g.fillPath(tip);
            return;
        }
        case ToolMode::Pan:
            // Authentic curved open hand matching MelodyneToolIcons.tsx 1-to-1
            p.startNewSubPath(px(8.5f), py(12.0f));
            p.lineTo(px(8.5f), py(6.2f));
            p.cubicTo(px(8.5f), py(5.4f), px(9.1f), py(4.8f), px(9.9f), py(4.8f));
            p.cubicTo(px(10.7f), py(4.8f), px(11.3f), py(5.4f), px(11.3f), py(6.2f));
            p.lineTo(px(11.3f), py(11.0f));

            p.startNewSubPath(px(11.3f), py(11.0f));
            p.lineTo(px(11.3f), py(5.0f));
            p.cubicTo(px(11.3f), py(4.2f), px(11.9f), py(3.6f), px(12.7f), py(3.6f));
            p.cubicTo(px(13.5f), py(3.6f), px(14.1f), py(4.2f), px(14.1f), py(5.0f));
            p.lineTo(px(14.1f), py(11.0f));

            p.startNewSubPath(px(14.1f), py(11.0f));
            p.lineTo(px(14.1f), py(6.3f));
            p.cubicTo(px(14.1f), py(5.5f), px(14.7f), py(4.9f), px(15.5f), py(4.9f));
            p.cubicTo(px(16.3f), py(4.9f), px(16.9f), py(5.5f), px(16.9f), py(6.3f));
            p.lineTo(px(16.9f), py(13.6f));
            p.cubicTo(px(16.9f), py(17.2f), px(14.8f), py(20.0f), px(11.8f), py(20.0f));
            p.cubicTo(px(9.1f), py(20.0f), px(7.2f), py(18.2f), px(6.1f), py(15.6f));
            p.lineTo(px(4.6f), py(12.2f));
            p.cubicTo(px(4.2f), py(11.4f), px(4.8f), py(10.6f), px(5.6f), py(10.6f));
            p.cubicTo(px(6.3f), py(10.6f), px(6.8f), py(11.0f), px(7.1f), py(11.6f));
            p.lineTo(px(8.5f), py(13.5f));
            g.strokePath(p, st);
            return;
        case ToolMode::Zoom:
            g.drawEllipse(px(5.0f), py(5.0f), 11.0f * s, 11.0f * s, std::max(1.25f, 1.85f * s) + strokeBoost);
            p.startNewSubPath(px(14.8f), py(14.8f)); p.lineTo(px(20.0f), py(20.0f));
            g.strokePath(p, juce::PathStrokeType(std::max(1.4f, 2.2f * s) + strokeBoost,
                                                 juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            return;
    }
}

// ============================================================================
// Organic Quadratic-Bezier Blob Path (ported directly from PitchCanvas.tsx!)
// ============================================================================
void ToneBlobAudioProcessorEditor::drawOrganicBlobPath(juce::Path& path, float x, float width,
                                                       float cy, float maxHalfH,
                                                       const std::vector<float>& peaks,
                                                       float gainScale,
                                                       bool flatLeft, bool flatRight) const {
    path.clear();
    const float effMaxHalfH = (width < 22.0f) ? std::min(maxHalfH, std::max(7.0f, width * 0.55f)) : maxHalfH;
    const int sampleCount = std::clamp(static_cast<int>(std::round(width / 4.5f)), 12, 48);
    std::vector<float> env(static_cast<size_t>(sampleCount), 4.0f);

    for (int i = 0; i < sampleCount; ++i) {
        const float t = sampleCount > 1 ? static_cast<float>(i) / static_cast<float>(sampleCount - 1) : 0.5f;
        float raw = 0.58f;
        if (!peaks.empty()) {
            const float fIdx = t * static_cast<float>(peaks.size() - 1);
            const size_t i0 = static_cast<size_t>(fIdx);
            const size_t i1 = std::min(peaks.size() - 1, i0 + 1);
            const float frac = fIdx - static_cast<float>(i0);
            raw = peaks[i0] * (1.0f - frac) + peaks[i1] * frac;
        }
        float edgeTaper = 1.0f;
        if (!flatLeft && t < 0.08f) edgeTaper = std::sin(((t / 0.08f) * kPi) * 0.5f);
        if (!flatRight && t > 0.92f) edgeTaper = std::sin((((1.0f - t) / 0.08f) * kPi) * 0.5f);

        const float organic = 0.88f + 0.12f * std::sin(t * kPi * 6.0f + static_cast<float>(i) * 0.45f);
        const float amp = std::clamp(raw * gainScale * organic, 0.18f, 1.06f) * edgeTaper;
        const float minH = ((flatLeft && i == 0) || (flatRight && i == sampleCount - 1)) ? effMaxHalfH * 0.50f : 2.5f;
        env[static_cast<size_t>(i)] = std::max(minH, amp * effMaxHalfH);
    }

    std::vector<juce::Point<float>> topPts(static_cast<size_t>(sampleCount));
    std::vector<juce::Point<float>> botPts(static_cast<size_t>(sampleCount));
    for (int i = 0; i < sampleCount; ++i) {
        const float prev = env[static_cast<size_t>(std::max(0, i - 1))];
        const float curr = env[static_cast<size_t>(i)];
        const float next = env[static_cast<size_t>(std::min(sampleCount - 1, i + 1))];
        const float sm = prev * 0.22f + curr * 0.56f + next * 0.22f;
        const float px = x + (sampleCount > 1 ? (static_cast<float>(i) / static_cast<float>(sampleCount - 1)) * width : 0.0f);
        topPts[static_cast<size_t>(i)] = { px, cy - sm };
        botPts[static_cast<size_t>(i)] = { px, cy + sm };
    }

    path.startNewSubPath(topPts.front());
    for (int i = 1; i < sampleCount - 1; ++i) {
        const auto& c = topPts[static_cast<size_t>(i)];
        const auto& n = topPts[static_cast<size_t>(i + 1)];
        path.quadraticTo(c.x, c.y, (c.x + n.x) * 0.5f, (c.y + n.y) * 0.5f);
    }
    path.lineTo(topPts.back());

    if (flatRight) {
        path.lineTo(botPts.back());
    } else {
        path.quadraticTo(topPts.back().x + 4.0f, cy, botPts.back().x, botPts.back().y);
    }

    for (int i = sampleCount - 2; i > 0; --i) {
        const auto& c = botPts[static_cast<size_t>(i)];
        const auto& n = botPts[static_cast<size_t>(i - 1)];
        path.quadraticTo(c.x, c.y, (c.x + n.x) * 0.5f, (c.y + n.y) * 0.5f);
    }
    path.lineTo(botPts.front());

    if (flatLeft) {
        path.closeSubPath();
    } else {
        path.quadraticTo(topPts.front().x - 4.0f, cy, topPts.front().x, topPts.front().y);
        path.closeSubPath();
    }
}

void ToneBlobAudioProcessorEditor::getTransitionArcGeometry(const toneblob::NoteBlob& a,
                                                            const toneblob::NoteBlob& b,
                                                            double sr,
                                                            const juce::Rectangle<float>& plot,
                                                            float& ax, float& ay, float& bx, float& by,
                                                            float& c1x, float& c2x) const noexcept {
    const float smoothPct = std::clamp(b.transitionSmoothPct, 0.0f, 100.0f);
    const float ax1 = timeToScreenX(static_cast<double>(a.startSample) / sr, plot);
    const float ax2 = timeToScreenX(static_cast<double>(a.endSample) / sr, plot);
    const float bx1 = timeToScreenX(static_cast<double>(b.startSample) / sr, plot);
    const float bx2 = timeToScreenX(static_cast<double>(b.endSample) / sr, plot);
    const float aW = std::max(12.0f, ax2 - ax1);
    const float bW = std::max(12.0f, bx2 - bx1);
    // Keep default (20%) short, calm and tight right near the note boundary
    const float pullA = std::min(aW * 0.34f, 2.5f + (smoothPct / 100.0f) * std::max(18.0f, aW * 0.28f));
    const float pullB = std::min(bW * 0.34f, 2.5f + (smoothPct / 100.0f) * std::max(18.0f, bW * 0.28f));
    ax = ax2 - pullA;
    ay = midiToScreenY(a.targetMidi, plot);
    bx = bx1 + pullB;
    by = midiToScreenY(b.targetMidi, plot);
    const float tension = 0.04f + (smoothPct / 100.0f) * 0.38f;
    c1x = ax + (bx - ax) * (0.5f - tension * 0.65f);
    c2x = bx - (bx - ax) * (0.5f - tension * 0.65f);
}

int ToneBlobAudioProcessorEditor::hitTestTransitionArc(juce::Point<float> pt,
                                                       const std::vector<toneblob::NoteBlob>& notes,
                                                       const juce::Rectangle<float>& plot, double sr) const noexcept {
    if (notes.size() < 2 || !plot.contains(pt)) return -1;
    int bestIdx = -1;
    float bestDistSq = 12.0f * 12.0f;
    for (size_t i = 0; i + 1 < notes.size(); ++i) {
        const auto& a = notes[i];
        const auto& b = notes[i + 1];
        if (static_cast<double>(b.startSample - a.endSample) / sr > 0.28) continue;
        float ax, ay, bx, by, c1x, c2x;
        getTransitionArcGeometry(a, b, sr, plot, ax, ay, bx, by, c1x, c2x);
        if (pt.x < std::min(ax, bx) - 10.0f || pt.x > std::max(ax, bx) + 10.0f) continue;
        for (int s = 0; s <= 18; ++s) {
            const float t = static_cast<float>(s) / 18.0f;
            const float u = 1.0f - t;
            const float px = u*u*u*ax + 3.0f*u*u*t*c1x + 3.0f*u*t*t*c2x + t*t*t*bx;
            const float py = u*u*u*ay + 3.0f*u*u*t*ay  + 3.0f*u*t*t*by  + t*t*t*by;
            const float dSq = (pt.x - px) * (pt.x - px) + (pt.y - py) * (pt.y - py);
            if (dSq < bestDistSq) { bestDistSq = dSq; bestIdx = static_cast<int>(i + 1); }
        }
    }
    return bestIdx;
}

int ToneBlobAudioProcessorEditor::hitTestNoteAt(juce::Point<float> pt,
                                                const std::vector<toneblob::NoteBlob>& notes,
                                                const juce::Rectangle<float>& plot, double sr,
                                                int& outEdge) const noexcept {
    outEdge = 0;
    if (!plot.contains(pt)) return -1;
    const float laneH = plot.getHeight() / std::max(1.0f, viewMaxMidi - viewMinMidi);
    const float halfH = std::max(14.0f, laneH * 0.95f);
    for (int i = static_cast<int>(notes.size()) - 1; i >= 0; --i) {
        const auto& n = notes[static_cast<size_t>(i)];
        const float x1 = timeToScreenX(static_cast<double>(n.startSample) / sr, plot);
        const float x2 = timeToScreenX(static_cast<double>(n.endSample) / sr, plot);
        const float cy = midiToScreenY(n.targetMidi, plot);
        if (pt.x >= x1 - 4.0f && pt.x <= x2 + 4.0f && std::abs(pt.y - cy) <= halfH) {
            if (std::abs(pt.x - x1) <= 8.0f) outEdge = -1;
            else if (std::abs(pt.x - x2) <= 8.0f) outEdge = 1;
            else outEdge = 0;
            return i;
        }
    }
    return -1;
}

// ============================================================================
// Vovious-style On-Note Hover Tool Overlay
// ============================================================================
juce::Rectangle<float> ToneBlobAudioProcessorEditor::getVoviousOverlayRect(const toneblob::NoteBlob& b,
                                                                           double sr,
                                                                           const juce::Rectangle<float>& plot) const noexcept {
    const float laneH = plot.getHeight() / std::max(1.0f, viewMaxMidi - viewMinMidi);
    const float x1 = timeToScreenX(static_cast<double>(b.startSample) / sr, plot);
    const float x2 = timeToScreenX(static_cast<double>(b.endSample) / sr, plot);
    const float bw = std::max(44.0f, x2 - x1 + 6.0f);
    const float cx = 0.5f * (x1 + x2);
    const float cy = midiToScreenY(b.targetMidi, plot);
    const float bh = std::clamp(laneH * 1.48f, 26.0f, 44.0f);
    return { cx - bw * 0.5f, cy - bh * 0.5f, bw, bh };
}

ToneBlobAudioProcessorEditor::VoviousHandle ToneBlobAudioProcessorEditor::hitTestVoviousHandle(
    juce::Point<float> pt, const toneblob::NoteBlob& b, double sr,
    const juce::Rectangle<float>& plot, bool& outInsideZone) const noexcept {
    const auto r = getVoviousOverlayRect(b, sr, plot);
    const juce::Rectangle<float> stickyZone(r.getX() - 10.0f, r.getY() - 10.0f, r.getWidth() + 20.0f, r.getHeight() + 38.0f);
    outInsideZone = stickyZone.contains(pt);
    if (!outInsideZone) return VoviousHandle::None;

    const float cx = r.getCentreX();
    const float cy = r.getCentreY();
    const float sideInset = std::min(16.0f, r.getWidth() * 0.24f);
    const float barX[3] = { r.getX() + sideInset, cx, r.getRight() - sideInset };

    // Two circular buttons directly beneath the bottom frame edge (exact Vovious layout)
    const float btnY = r.getBottom() + 13.0f;
    const float btnR = 10.5f;
    if (pt.getDistanceFrom({ cx - 12.0f, btnY }) <= btnR) return VoviousHandle::BtnAudition;
    if (pt.getDistanceFrom({ cx + 12.0f, btnY }) <= btnR) return VoviousHandle::BtnReset;

    // Top 3 horizontal handle bars
    if (std::abs(pt.y - r.getY()) <= 7.0f) {
        if (std::abs(pt.x - barX[0]) <= 9.0f) return VoviousHandle::DriftTopL;
        if (std::abs(pt.x - barX[1]) <= 9.0f) return VoviousHandle::GainTopC;
        if (std::abs(pt.x - barX[2]) <= 9.0f) return VoviousHandle::FormantTopR;
    }

    // Bottom 3 handles (left bar, center dot, right bar)
    if (std::abs(pt.y - r.getBottom()) <= 7.0f) {
        if (std::abs(pt.x - barX[0]) <= 9.0f) return VoviousHandle::SmoothBotL;
        if (std::abs(pt.x - barX[1]) <= 8.0f) return VoviousHandle::ModBotC;
        if (std::abs(pt.x - barX[2]) <= 9.0f) return VoviousHandle::FadeBotR;
    }

    // Side vertical trim bars
    if (std::abs(pt.y - cy) <= r.getHeight() * 0.42f) {
        if (std::abs(pt.x - r.getX()) <= 7.5f) return VoviousHandle::TrimL;
        if (std::abs(pt.x - r.getRight()) <= 7.5f) return VoviousHandle::TrimR;
    }

    return VoviousHandle::None;
}

void ToneBlobAudioProcessorEditor::paintVoviousOverlay(juce::Graphics& g, const toneblob::NoteBlob& b,
                                                       double sr, const juce::Rectangle<float>& plot) const {
    const auto r = getVoviousOverlayRect(b, sr, plot);
    const float cx = r.getCentreX();
    const float cy = r.getCentreY();
    const float sideInset = std::min(16.0f, r.getWidth() * 0.24f);
    const float corner = 5.0f;
    const bool isClassic = !darkMode;

    const juce::Colour frameBg = isClassic ? juce::Colour(0x99262930) : juce::Colour(0xbb14161b);
    const juce::Colour frameOuter = isClassic ? juce::Colour(0xe61c1f26) : juce::Colour(0xd9000000);
    const juce::Colour frameInner = juce::Colour(0xf2ffffff);
    const juce::Colour activeCol(0xffe67e32);

    auto handleCol = [&](VoviousHandle h) -> juce::Colour {
        if (activeVoviousHandle == h) return activeCol;
        if (hoveredVoviousHandle == h) return juce::Colour(0xffffb36b);
        return frameInner;
    };

    // Subtle dark backing border behind brackets so white handles read crisply on light AND dark canvases
    const float bracketL = std::min(11.0f, r.getWidth() * 0.16f);
    juce::Path corners;
    // Top-left L bracket
    corners.startNewSubPath(r.getX(), r.getY() + corner + 4.0f);
    corners.lineTo(r.getX(), r.getY() + corner);
    corners.quadraticTo(r.getX(), r.getY(), r.getX() + corner, r.getY());
    corners.lineTo(r.getX() + bracketL, r.getY());
    // Top-right L bracket
    corners.startNewSubPath(r.getRight() - bracketL, r.getY());
    corners.lineTo(r.getRight() - corner, r.getY());
    corners.quadraticTo(r.getRight(), r.getY(), r.getRight(), r.getY() + corner);
    corners.lineTo(r.getRight(), r.getY() + corner + 4.0f);
    // Bottom-right L bracket
    corners.startNewSubPath(r.getRight(), r.getBottom() - corner - 4.0f);
    corners.lineTo(r.getRight(), r.getBottom() - corner);
    corners.quadraticTo(r.getRight(), r.getBottom(), r.getRight() - corner, r.getBottom());
    corners.lineTo(r.getRight() - bracketL, r.getBottom());
    // Bottom-left L bracket
    corners.startNewSubPath(r.getX() + bracketL, r.getBottom());
    corners.lineTo(r.getX() + corner, r.getBottom());
    corners.quadraticTo(r.getX(), r.getBottom(), r.getX(), r.getBottom() - corner);
    corners.lineTo(r.getX(), r.getBottom() - corner - 4.0f);

    g.setColour(frameOuter);
    g.strokePath(corners, juce::PathStrokeType(3.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(frameInner);
    g.strokePath(corners, juce::PathStrokeType(1.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Top 3 horizontal pill bar handles: Drift | Gain | Formant
    const float barW = std::min(12.0f, std::max(7.0f, r.getWidth() * 0.14f));
    const float barH = 3.2f;
    const float barX[3] = { r.getX() + sideInset, cx, r.getRight() - sideInset };
    const VoviousHandle topHandles[3] = { VoviousHandle::DriftTopL, VoviousHandle::GainTopC, VoviousHandle::FormantTopR };
    for (int i = 0; i < 3; ++i) {
        const juce::Rectangle<float> hr(barX[i] - barW * 0.5f, r.getY() - barH * 0.5f, barW, barH);
        g.setColour(frameOuter);
        g.fillRoundedRectangle(hr.expanded(1.1f), 2.2f);
        g.setColour(handleCol(topHandles[i]));
        g.fillRoundedRectangle(hr, 1.6f);
    }

    // Bottom handles: Smooth (left bar) | Mod/Vibrato (center dot) | Fade (right bar)
    {
        const juce::Rectangle<float> hl(barX[0] - barW * 0.5f, r.getBottom() - barH * 0.5f, barW, barH);
        g.setColour(frameOuter);
        g.fillRoundedRectangle(hl.expanded(1.1f), 2.2f);
        g.setColour(handleCol(VoviousHandle::SmoothBotL));
        g.fillRoundedRectangle(hl, 1.6f);

        const float dotR = (activeVoviousHandle == VoviousHandle::ModBotC || hoveredVoviousHandle == VoviousHandle::ModBotC) ? 4.2f : 3.2f;
        g.setColour(frameOuter);
        g.fillEllipse(cx - dotR - 1.2f, r.getBottom() - dotR - 1.2f, (dotR + 1.2f) * 2.0f, (dotR + 1.2f) * 2.0f);
        g.setColour(handleCol(VoviousHandle::ModBotC));
        g.fillEllipse(cx - dotR, r.getBottom() - dotR, dotR * 2.0f, dotR * 2.0f);

        const juce::Rectangle<float> hrt(barX[2] - barW * 0.5f, r.getBottom() - barH * 0.5f, barW, barH);
        g.setColour(frameOuter);
        g.fillRoundedRectangle(hrt.expanded(1.1f), 2.2f);
        g.setColour(handleCol(VoviousHandle::FadeBotR));
        g.fillRoundedRectangle(hrt, 1.6f);
    }

    // Side vertical trim bars
    const float vBarH = std::min(14.0f, r.getHeight() * 0.42f);
    const juce::Rectangle<float> trimLRect(r.getX() - 1.6f, cy - vBarH * 0.5f, 3.2f, vBarH);
    const juce::Rectangle<float> trimRRect(r.getRight() - 1.6f, cy - vBarH * 0.5f, 3.2f, vBarH);
    g.setColour(frameOuter);
    g.fillRoundedRectangle(trimLRect.expanded(1.0f), 2.0f);
    g.fillRoundedRectangle(trimRRect.expanded(1.0f), 2.0f);
    g.setColour(handleCol(VoviousHandle::TrimL));
    g.fillRoundedRectangle(trimLRect, 1.5f);
    g.setColour(handleCol(VoviousHandle::TrimR));
    g.fillRoundedRectangle(trimRRect, 1.5f);

    // Two tiny circular action buttons right below the note box (Audition headphones + Reset arrow)
    const float btnY = r.getBottom() + 13.0f;
    const float btnD = 18.0f;
    const juce::Rectangle<float> btnAudRect(cx - 12.0f - btnD * 0.5f, btnY - btnD * 0.5f, btnD, btnD);
    const juce::Rectangle<float> btnRstRect(cx + 12.0f - btnD * 0.5f, btnY - btnD * 0.5f, btnD, btnD);

    auto drawMiniBtn = [&](const juce::Rectangle<float>& br, VoviousHandle h) {
        const bool isHov = (hoveredVoviousHandle == h);
        g.setColour(isHov ? activeCol : frameBg);
        g.fillEllipse(br);
        g.setColour(isHov ? juce::Colours::white : juce::Colour(0xd0ffffff));
        g.drawEllipse(br, isHov ? 1.35f : 1.0f);
    };
    drawMiniBtn(btnAudRect, VoviousHandle::BtnAudition);
    drawMiniBtn(btnRstRect, VoviousHandle::BtnReset);

    // Headphones icon inside left button
    {
        const float hx = btnAudRect.getCentreX();
        const float hy = btnAudRect.getCentreY();
        juce::Path hp;
        hp.addCentredArc(hx, hy + 0.5f, 4.3f, 4.3f, 0.0f, -kPi * 0.92f, kPi * 0.92f, true);
        g.setColour(juce::Colours::white);
        g.strokePath(hp, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.fillRoundedRectangle(hx - 5.1f, hy + 0.2f, 2.4f, 4.1f, 0.9f);
        g.fillRoundedRectangle(hx + 2.7f, hy + 0.2f, 2.4f, 4.1f, 0.9f);
    }

    // Circular reset arrow icon inside right button
    {
        const float rx = btnRstRect.getCentreX();
        const float ry = btnRstRect.getCentreY();
        juce::Path rp;
        rp.addCentredArc(rx, ry, 4.0f, 4.0f, 0.0f, 0.3f, kPi * 1.85f, true);
        g.setColour(juce::Colours::white);
        g.strokePath(rp, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path arrow;
        arrow.addTriangle(rx + 2.2f, ry - 4.8f, rx + 5.1f, ry - 1.5f, rx + 1.0f, ry - 1.3f);
        g.fillPath(arrow);
    }
}

void ToneBlobAudioProcessorEditor::paintFloatingPalette(juce::Graphics& g) const {
    const auto pb = getPaletteBounds();
    const juce::String tip = (hoveredPaletteIndex >= 0 && hoveredPaletteIndex < kNumPaletteTools)
        ? juce::String(kToolLabels[hoveredPaletteIndex])
        : juce::String("Drag to tool & release right-click");

    g.setFont(juce::Font(11.0f, juce::Font::plain));
    const int tipW = std::max(150, static_cast<int>(g.getCurrentFont().getStringWidthFloat(tip)) + 16);
    const juce::Rectangle<float> tipRect(pb.getX(), std::max(2.0f, pb.getY() - 24.0f), static_cast<float>(tipW), 20.0f);
    g.setColour(juce::Colour(0xee181a1f));
    g.fillRoundedRectangle(tipRect, 2.0f);
    g.setColour(juce::Colour(0xff5f646e));
    g.drawRoundedRectangle(tipRect, 2.0f, 1.0f);
    g.setColour(juce::Colour(0xfff5f7fa));
    g.drawText(tip, tipRect.reduced(6.0f, 0.0f).toNearestInt(), juce::Justification::centredLeft);

    // Shadow behind occupied grid cells
    for (int r = 0; r < kPaletteRows; ++r) {
        for (int c = 0; c < kPaletteCols; ++c) {
            if (kPaletteGrid[r][c] < 0) continue;
            const juce::Rectangle<float> cell(pb.getX() + static_cast<float>(c * kPaletteCell),
                                              pb.getY() + static_cast<float>(r * kPaletteCell),
                                              static_cast<float>(kPaletteCell),
                                              static_cast<float>(kPaletteCell));
            g.setColour(juce::Colour(0x50000000));
            g.fillRect(cell.translated(2.0f, 3.0f));
        }
    }

    for (int r = 0; r < kPaletteRows; ++r) {
        for (int c = 0; c < kPaletteCols; ++c) {
            const int id = kPaletteGrid[r][c];
            if (id < 0) continue;
            const auto toolId = kAllTools[id];
            const juce::Rectangle<float> cell(pb.getX() + static_cast<float>(c * kPaletteCell),
                                              pb.getY() + static_cast<float>(r * kPaletteCell),
                                              static_cast<float>(kPaletteCell),
                                              static_cast<float>(kPaletteCell));
            const bool isHov = (id == hoveredPaletteIndex);
            const bool isAct = (toolId == activeTool);
            if (isHov) {
                g.setColour(juce::Colour(0xff3c78d8));
                g.fillRect(cell);
            } else if (isAct) {
                g.setColour(juce::Colours::white);
                g.fillRect(cell);
            } else {
                juce::ColourGradient grad(juce::Colour(0xfff1f2f4), cell.getX(), cell.getY(),
                                          juce::Colour(0xffcacdd3), cell.getX(), cell.getBottom(), false);
                grad.addColour(0.5, juce::Colour(0xffe2e4e8));
                g.setGradientFill(grad);
                g.fillRect(cell);
            }
            g.setColour(isAct ? juce::Colour(0xffe67e32) : juce::Colour(0xff747982));
            g.drawRect(cell, isAct ? 2.0f : 0.9f);
            drawToolIcon(g, toolId, cell.reduced(9.0f), isHov ? juce::Colours::white : juce::Colour(0xff17191e));

            if (kToolHasSub[id]) {
                juce::Path tri;
                const float rx = cell.getRight() - 3.5f;
                const float ry = cell.getBottom() - 3.5f;
                tri.startNewSubPath(rx, ry);
                tri.lineTo(rx - 4.0f, ry);
                tri.lineTo(rx, ry - 4.0f);
                tri.closeSubPath();
                g.setColour(isHov ? juce::Colours::white : juce::Colour(0xff1d2026));
                g.fillPath(tri);
            }
        }
    }
}

// ============================================================================
// Main Paint — Authentic MeLửa-dyne Studio (Classic Light / Dark Studio)
// ============================================================================
void ToneBlobAudioProcessorEditor::paint(juce::Graphics& g) {
    const auto params = audioProcessor.readPitchParams();
    const bool isClassic = !darkMode;
    const float W = static_cast<float>(getWidth());
    const float H = static_cast<float>(getHeight());

    g.fillAll(isClassic ? juce::Colour(0xfff5f6f8) : juce::Colour(0xff131417));

    auto* src = getPrimaryARASource();
    const double sr = src ? std::max(8000.0, src->getSampleRate()) : 48000.0;

    // 1. Menu Bar (26px)
    g.setColour(isClassic ? juce::Colour(0xffececef) : juce::Colour(0xff181a1f));
    g.fillRect(0.0f, 0.0f, W, kMenuBarH);
    g.setColour(isClassic ? juce::Colour(0xffb4b7be) : juce::Colour(0xff2a2e37));
    g.drawHorizontalLine(static_cast<int>(kMenuBarH) - 1, 0.0f, W);

    // Subtle right-side wordmark matching MelodyneMenuBar.tsx
    const juce::String brand = juce::String::fromUTF8("MeL\xe1\xbb\xad" "a-dyne");
    g.setColour(isClassic ? juce::Colour(0xff1c1f24) : juce::Colour(0xfff2f4f7));
    g.setFont(juce::Font(12.5f, juce::Font::bold));
    g.drawText(brand, getWidth() - 172, 0, 80, static_cast<int>(kMenuBarH), juce::Justification::centredRight);
    g.setColour(isClassic ? juce::Colour(0xffc96226) : juce::Colour(0xffe67e32));
    g.setFont(juce::Font(12.0f, juce::Font::plain));
    g.drawText("studio", getWidth() - 90, 0, 42, static_cast<int>(kMenuBarH), juce::Justification::centredLeft);
    g.setColour(isClassic ? juce::Colour(0xff727885) : juce::Colour(0xff6b7280));
    g.setFont(juce::Font(9.5f, juce::Font::plain));
    g.drawText("v1.1.9", getWidth() - 48, 0, 40, static_cast<int>(kMenuBarH), juce::Justification::centredRight);

    // 2. Main Toolbar (42px)
    g.setColour(isClassic ? juce::Colour(0xffd0d2d7) : juce::Colour(0xff1a1c21));
    g.fillRect(0.0f, kMenuBarH, W, kToolbarH);
    g.setColour(isClassic ? juce::Colour(0xffa5a8b0) : juce::Colour(0xff2a2e37));
    g.drawHorizontalLine(static_cast<int>(kMenuBarH + kToolbarH) - 1, 0.0f, W);

    // Track list toggle icon button
    {
        const auto tr = getTrackToggleRect();
        g.setColour(showTrackRail
            ? juce::Colours::white
            : (isClassic ? juce::Colour(0xffdcdee2) : juce::Colour(0xff20232a)));
        g.fillRoundedRectangle(tr, 2.0f);
        g.setColour(showTrackRail
            ? juce::Colour(0xff98643a)
            : (isClassic ? juce::Colour(0xffa7aab2) : juce::Colour(0xff2e333e)));
        g.drawRoundedRectangle(tr, 2.0f, 1.0f);
        const juce::Colour ic = showTrackRail ? juce::Colour(0xffc9591d) : (isClassic ? juce::Colour(0xff22252b) : juce::Colour(0xffcfd4de));
        g.setColour(ic);
        g.drawRect(tr.reduced(6.5f, 7.0f), 1.3f);
        g.drawVerticalLine(static_cast<int>(tr.getX() + 10.5f), tr.getY() + 7.5f, tr.getBottom() - 7.5f);
    }

    // BPM chip (synced from Cubase host) + compact Phrase Play/Stop audition button
    {
        const juce::Rectangle<float> bpmRect(194.0f, kMenuBarH + 8.0f, 44.0f, 26.0f);
        if (bpmRect.getRight() < modeStripX - 4.0f || (!showModeStrip && bpmRect.getRight() < toolStripX - 4.0f)) {
            g.setColour(isClassic ? juce::Colour(0xffc7cad0) : juce::Colour(0xff14161a));
            g.fillRoundedRectangle(bpmRect, 2.0f);
            g.setColour(isClassic ? juce::Colour(0xff9fa3ab) : juce::Colour(0xff2f3440));
            g.drawRoundedRectangle(bpmRect, 2.0f, 1.0f);
            g.setColour(isClassic ? juce::Colour(0xff1f2329) : juce::Colour(0xffcfd4de));
            g.setFont(juce::Font(11.0f, juce::Font::plain));
            g.drawText(juce::String(static_cast<int>(std::round(hostBpm))), bpmRect.toNearestInt(), juce::Justification::centred);
        }

        const auto pr = getPlayToggleRect();
        if (pr.getRight() < modeStripX - 4.0f || (!showModeStrip && pr.getRight() < toolStripX - 4.0f)) {
            const bool isPreviewPlaying = (src != nullptr && src->auditionActiveFlag.load(std::memory_order_relaxed)
                && src->auditionMode.load(std::memory_order_relaxed) == 2);
            g.setColour(isPreviewPlaying
                ? juce::Colour(0xffe67e32)
                : (isClassic ? juce::Colour(0xffdcdee2) : juce::Colour(0xff20232a)));
            g.fillRoundedRectangle(pr, 2.0f);
            g.setColour(isPreviewPlaying
                ? juce::Colour(0xffa94e16)
                : (isClassic ? juce::Colour(0xff9fa3ab) : juce::Colour(0xff2f3440)));
            g.drawRoundedRectangle(pr, 2.0f, 1.0f);
            g.setColour(isPreviewPlaying
                ? juce::Colours::white
                : (isClassic ? juce::Colour(0xff22252b) : juce::Colour(0xffcfd4de)));
            const float pcx = pr.getCentreX();
            const float pcy = pr.getCentreY();
            if (isPreviewPlaying) {
                g.fillRect(pcx - 4.0f, pcy - 4.0f, 8.0f, 8.0f);
            } else {
                juce::Path tri;
                tri.addTriangle(pcx - 3.5f, pcy - 5.0f, pcx + 5.0f, pcy, pcx - 3.5f, pcy + 5.0f);
                g.fillPath(tri);
            }
        }
    }

    // Iconic 3-button Mode Box (Tuned / Original Bypass / # Scale Snap)
    if (showModeStrip) {
        const juce::Rectangle<float> modeBox(modeStripX, kMenuBarH + 8.0f, 78.0f, 26.0f);
        g.setColour(isClassic ? juce::Colour(0xffe2e3e7) : juce::Colour(0xff20232a));
        g.fillRoundedRectangle(modeBox, 2.0f);

        // Button 0: Tuned blobs
        const auto m0 = getModeToggleRect(0);
        if (!isBypassed) {
            g.setColour(isClassic ? juce::Colours::white : juce::Colour(0xff2c2f38));
            g.fillRect(m0.reduced(1.0f));
            g.setColour(juce::Colour(0xffb56534));
            g.drawRect(m0.reduced(0.8f), 1.2f);
        }
        g.setColour(juce::Colour(0xffe67e32));
        g.fillEllipse(m0.getX() + 5.0f, m0.getY() + 12.0f, 9.0f, 5.2f);
        g.setColour(juce::Colour(0xffffd966));
        g.fillEllipse(m0.getX() + 11.5f, m0.getY() + 7.5f, 8.2f, 4.8f);
        g.setColour(juce::Colour(0xff8f135c));
        g.drawEllipse(m0.getX() + 5.0f, m0.getY() + 12.0f, 9.0f, 5.2f, 1.0f);
        g.drawEllipse(m0.getX() + 11.5f, m0.getY() + 7.5f, 8.2f, 4.8f, 1.0f);

        // Button 1: Bypass dashed oval
        const auto m1 = getModeToggleRect(1);
        if (isBypassed) {
            g.setColour(isClassic ? juce::Colours::white : juce::Colour(0xff2c2f38));
            g.fillRect(m1.reduced(1.0f));
            g.setColour(juce::Colour(0xff2f6ca8));
            g.drawRect(m1.reduced(0.8f), 1.2f);
        }
        g.setColour(isClassic ? juce::Colour(0xff5c6370) : juce::Colour(0xff8b93a2));
        {
            juce::Path oval, dashedOval;
            oval.addEllipse(m1.getCentreX() - 5.5f, m1.getCentreY() - 3.0f, 11.0f, 6.0f);
            const float dashLen[2] = { 2.4f, 1.8f };
            juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)
                .createDashedStroke(dashedOval, oval, dashLen, 2);
            g.strokePath(dashedOval, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Button 2: # Scale Snap
        const auto m2 = getModeToggleRect(2);
        if (snapToScale) {
            g.setColour(isClassic ? juce::Colour(0xffdff2e8) : juce::Colour(0xff1e3a2f));
            g.fillRect(m2.reduced(1.0f));
        }
        g.setColour(snapToScale ? (isClassic ? juce::Colour(0xff1c6b47) : juce::Colour(0xff6ee7b7))
                                : (isClassic ? juce::Colour(0xff6c7280) : juce::Colour(0xff8b93a2)));
        g.setFont(juce::Font(11.5f, juce::Font::bold));
        g.drawText("#", m2.toNearestInt(), juce::Justification::centred);

        g.setColour(isClassic ? juce::Colour(0xff9ea2aa) : juce::Colour(0xff2e333e));
        g.drawRoundedRectangle(modeBox, 2.0f, 1.0f);
        g.drawVerticalLine(static_cast<int>(m1.getX()), modeBox.getY(), modeBox.getBottom());
        g.drawVerticalLine(static_cast<int>(m2.getX()), modeBox.getY(), modeBox.getBottom());
    }

    // Classic 7-Tool Beveled Strip matching TopBar.tsx 1-to-1
    {
        const juce::Rectangle<float> stripRect(toolStripX, kMenuBarH + 8.0f, static_cast<float>(kNumStripTools) * 27.0f, 26.0f);
        {
            juce::Graphics::ScopedSaveState ss(g);
            juce::Path clipPath;
            clipPath.addRoundedRectangle(stripRect, 2.0f);
            g.reduceClipRegion(clipPath);
            for (int i = 0; i < kNumStripTools; ++i) {
                const auto r = getToolButtonRect(i);
                const bool active = (kStripOrder[i] == activeTool);
                if (active) {
                    g.setColour(isClassic ? juce::Colours::white : juce::Colour(0xffe67e32));
                    g.fillRect(r);
                    if (isClassic) {
                        g.setColour(juce::Colour(0xffe67e32));
                        g.fillRect(r.getX(), r.getBottom() - 2.5f, r.getWidth(), 2.5f);
                    }
                } else if (isClassic) {
                    juce::ColourGradient tg(juce::Colour(0xfff3f4f6), r.getX(), r.getY(),
                                              juce::Colour(0xffcccfd5), r.getX(), r.getBottom(), false);
                    tg.addColour(0.5, juce::Colour(0xffe4e6ea));
                    g.setGradientFill(tg);
                    g.fillRect(r);
                } else {
                    g.setColour(juce::Colour(0xff20232a));
                    g.fillRect(r);
                }
                if (i > 0) {
                    g.setColour(isClassic ? juce::Colour(0xffabafb7) : juce::Colour(0xff343946));
                    g.drawVerticalLine(static_cast<int>(r.getX()), r.getY(), r.getBottom());
                }
                const juce::Colour ic = active
                    ? (isClassic ? juce::Colour(0xff111317) : juce::Colour(0xff131417))
                    : (isClassic ? juce::Colour(0xff1a1d22) : juce::Colour(0xffcfd4de));
                drawToolIcon(g, kStripOrder[i], r.reduced(5.0f, 4.5f), ic);
            }
        }
        g.setColour(isClassic ? juce::Colour(0xff8a8e96) : juce::Colour(0xff383d49));
        g.drawRoundedRectangle(stripRect, 2.0f, 1.0f);
    }

    // Inline recessed Note Readouts (matching TopBar.tsx "-" boxes)
    if (showReadouts) {
        juce::String pitchTxt = "-";
        juce::String formTxt = "-";
        if (src != nullptr && primarySelectedIndex >= 0 && static_cast<size_t>(primarySelectedIndex) < src->detectedNotes.size()) {
            const auto& sel = src->detectedNotes[static_cast<size_t>(primarySelectedIndex)];
            pitchTxt = formatMidiLabel(sel.targetMidi);
            formTxt = (sel.formantShift >= 0.0f ? "+" : "") + juce::String(sel.formantShift, 1) + "st";
        }
        const juce::Rectangle<float> r1(readoutX, kMenuBarH + 9.0f, 68.0f, 24.0f);
        const juce::Rectangle<float> r2(readoutX + 72.0f, kMenuBarH + 9.0f, 52.0f, 24.0f);
        g.setColour(isClassic ? juce::Colour(0xffc7cad0) : juce::Colour(0xff14161a));
        g.fillRoundedRectangle(r1, 2.0f); g.fillRoundedRectangle(r2, 2.0f);
        g.setColour(isClassic ? juce::Colour(0xff9fa3ab) : juce::Colour(0xff2d323d));
        g.drawRoundedRectangle(r1, 2.0f, 1.0f); g.drawRoundedRectangle(r2, 2.0f, 1.0f);
        g.setColour(isClassic ? juce::Colour(0xff1f2329) : juce::Colour(0xffcfd4de));
        g.setFont(juce::Font(10.5f, juce::Font::plain));
        g.drawText(pitchTxt, r1.toNearestInt(), juce::Justification::centred);
        g.drawText(formTxt, r2.toNearestInt(), juce::Justification::centred);
    }

    // 4 Compact Macro Icon Buttons (Pitch / Time / Level / Vibrato)
    for (int i = 0; i < 4; ++i) {
        const auto mr = getMacroBtnRect(i);
        g.setColour(isClassic ? juce::Colour(0xffdcdee2) : juce::Colour(0xff20232a));
        g.fillRoundedRectangle(mr, 2.0f);
        g.setColour(isClassic ? juce::Colour(0xffa7aab2) : juce::Colour(0xff2e333e));
        g.drawRoundedRectangle(mr, 2.0f, 1.0f);
        g.setColour(isClassic ? juce::Colour(0xff22252b) : juce::Colour(0xffcfd4de));
        const float cx = mr.getCentreX();
        const float cy = mr.getCentreY();
        if (i == 0) {
            // Pitch macro sliders icon
            g.drawLine(cx - 5, cy - 3.5f, cx + 5, cy - 3.5f, 1.3f);
            g.drawLine(cx - 5, cy + 3.5f, cx + 5, cy + 3.5f, 1.3f);
            g.fillEllipse(cx - 1.5f, cy - 5.5f, 4.0f, 4.0f);
            g.fillEllipse(cx + 0.5f, cy + 1.5f, 4.0f, 4.0f);
        } else if (i == 1) {
            // Time clock icon
            g.drawEllipse(cx - 5.2f, cy - 5.2f, 10.4f, 10.4f, 1.3f);
            g.drawLine(cx, cy, cx, cy - 3.2f, 1.3f);
            g.drawLine(cx, cy, cx + 2.8f, cy + 1.2f, 1.3f);
        } else if (i == 2) {
            // Leveling pulse icon
            juce::Path p;
            p.startNewSubPath(cx - 6, cy); p.lineTo(cx - 3, cy); p.lineTo(cx - 1, cy - 4.5f);
            p.lineTo(cx + 1.5f, cy + 4.5f); p.lineTo(cx + 3.5f, cy); p.lineTo(cx + 6, cy);
            g.strokePath(p, juce::PathStrokeType(1.3f));
        } else {
            // Vibrato waves icon
            juce::Path p;
            p.startNewSubPath(cx - 6, cy);
            p.cubicTo(cx - 4, cy - 5, cx - 2, cy + 5, cx, cy);
            p.cubicTo(cx + 2, cy - 5, cx + 4, cy + 5, cx + 6, cy);
            g.strokePath(p, juce::PathStrokeType(1.35f));
        }
    }

    // 3. Left Track Rail (matching Melodyne Studio track list)
    const float railW = (showTrackRail && !isCompactWidth) ? kTrackRailW : 0.0f;
    const auto plot = getEditorPlotBounds();

    if (railW > 0.0f) {
        g.setColour(isClassic ? juce::Colour(0xffd0d3d8) : juce::Colour(0xff17191e));
        g.fillRect(0.0f, kMenuBarH + kToolbarH, railW, H - kMenuBarH - kToolbarH);

        // Rail Header aligned with Time Ruler
        g.setColour(isClassic ? juce::Colour(0xffd9dce1) : juce::Colour(0xff1b1e24));
        g.fillRect(0.0f, kMenuBarH + kToolbarH, railW, kTimeRulerH);
        g.setColour(isClassic ? juce::Colour(0xff525866) : juce::Colour(0xff8b92a1));
        g.setFont(juce::Font(10.0f, juce::Font::bold));
        g.drawText("TRACKS", 10, static_cast<int>(kMenuBarH + kToolbarH), static_cast<int>(railW) - 16, static_cast<int>(kTimeRulerH), juce::Justification::centredLeft);
        g.setColour(isClassic ? juce::Colour(0xff9fa4ae) : juce::Colour(0xff2a2e37));
        g.drawHorizontalLine(static_cast<int>(plot.getY()) - 1, 0.0f, railW);

        // Track card with crisp orange left accent bar
        const juce::Rectangle<float> card(6.0f, plot.getY() + 8.0f, railW - 12.0f, 52.0f);
        g.setColour(isClassic ? juce::Colour(0xffeceef2) : juce::Colour(0xff20232b));
        g.fillRoundedRectangle(card, 3.0f);
        g.setColour(juce::Colour(0xffe67e32));
        g.fillRoundedRectangle(card.withWidth(3.5f), 2.0f);
        g.setColour(isClassic ? juce::Colour(0xffa4a9b3) : juce::Colour(0xff303542));
        g.drawRoundedRectangle(card, 3.0f, 0.9f);

        g.setColour(isClassic ? juce::Colour(0xff1a1d24) : juce::Colour(0xfff2f4f7));
        g.setFont(juce::Font(11.5f, juce::Font::bold));
        g.drawText("VOCAL ARA", card.withTrimmedLeft(10.0f).withTrimmedTop(6.0f).withHeight(16.0f).toNearestInt(), juce::Justification::left);

        const int nCount = src ? static_cast<int>(src->detectedNotes.size()) : 0;
        g.setColour(isClassic ? juce::Colour(0xff5a606e) : juce::Colour(0xff8b92a1));
        g.setFont(juce::Font(10.0f, juce::Font::plain));
        g.drawText(juce::String(nCount) + juce::String::fromUTF8(" n\xe1\xbb\x91t \xc2\xb7 Melodic"),
                   card.withTrimmedLeft(10.0f).withTrimmedTop(22.0f).withHeight(14.0f).toNearestInt(), juce::Justification::left);
        g.setColour(isClassic ? juce::Colour(0xffc96226) : juce::Colour(0xffe67e32));
        g.setFont(juce::Font(9.5f, juce::Font::plain));
        g.drawText(juce::String(kNoteNames[params.keyRoot]) + " " + kScaleShort[static_cast<int>(params.scale)] + "  " + juce::String(static_cast<int>(std::round(hostBpm))) + " BPM",
                   card.withTrimmedLeft(10.0f).withTrimmedTop(35.0f).withHeight(13.0f).toNearestInt(), juce::Justification::left);

        g.setColour(isClassic ? juce::Colour(0xff9fa4ae) : juce::Colour(0xff2a2e37));
        g.drawVerticalLine(static_cast<int>(railW) - 1, kMenuBarH + kToolbarH, H);
    }

    // 4. Top Timeline Ruler (32px, Bar.Beat + Seconds synced to Cubase BPM)
    g.setColour(isClassic ? juce::Colour(0xffd2d4d9) : juce::Colour(0xff1a1c21));
    g.fillRect(railW + kRulerW, kMenuBarH + kToolbarH, W - railW - kRulerW, kTimeRulerH);
    g.setColour(isClassic ? juce::Colour(0xff9fa4ae) : juce::Colour(0xff2a2e37));
    g.drawHorizontalLine(static_cast<int>(plot.getY()) - 1, railW, W);

    // Top-left 3-column ruler headers: [440] | [Key/Scale] | [Oct]
    g.setColour(isClassic ? juce::Colour(0xffd9dce1) : juce::Colour(0xff1b1e24));
    g.fillRect(railW, kMenuBarH + kToolbarH, kRulerW, kTimeRulerH);
    g.setColour(isClassic ? juce::Colour(0xff434853) : juce::Colour(0xff9aa1b0));
    g.setFont(juce::Font(9.5f, juce::Font::bold));
    g.drawText("440", static_cast<int>(railW), static_cast<int>(kMenuBarH + kToolbarH), static_cast<int>(kColTuneW), static_cast<int>(kTimeRulerH), juce::Justification::centred);
    g.drawText("Key/Scale", static_cast<int>(railW + kColTuneW), static_cast<int>(kMenuBarH + kToolbarH), static_cast<int>(kColKeyW), static_cast<int>(kTimeRulerH), juce::Justification::centred);
    g.drawText("Oct", static_cast<int>(railW + kColTuneW + kColKeyW), static_cast<int>(kMenuBarH + kToolbarH), static_cast<int>(kColClefW), static_cast<int>(kTimeRulerH), juce::Justification::centred);

    const double beatSec = 60.0 / std::max(40.0, hostBpm);
    const int firstBeat = std::max(0, static_cast<int>(std::floor(viewStartSec / beatSec)));
    const int lastBeat = static_cast<int>(std::ceil((viewStartSec + viewSpanSec) / beatSec)) + 1;
    const float pxPerSec = plot.getWidth() / static_cast<float>(std::max(0.25, viewSpanSec));

    {
        g.saveState();
        g.reduceClipRegion(static_cast<int>(plot.getX()), static_cast<int>(kMenuBarH + kToolbarH),
                             static_cast<int>(plot.getWidth()), static_cast<int>(kTimeRulerH));
        for (int bi = firstBeat; bi <= lastBeat; ++bi) {
            const double t = bi * beatSec;
            const float rx = timeToScreenX(t, plot);
            if (rx < plot.getX() - 2.0f || rx > plot.getRight() + 2.0f) continue;
            const bool isBar = (bi % 4 == 0);
            const int barNum = bi / 4 + 1;
            const int beatInBar = bi % 4 + 1;

            g.setColour(isClassic ? (isBar ? juce::Colour(0xff7f8490) : juce::Colour(0xffadb2bc))
                                  : (isBar ? juce::Colour(0xff565d6c) : juce::Colour(0xff2f3540)));
            g.drawVerticalLine(static_cast<int>(rx), isBar ? (kMenuBarH + kToolbarH) : (plot.getY() - 9.0f), plot.getY());

            if (isBar || pxPerSec >= 150.0f) {
                g.setColour(isClassic ? (isBar ? juce::Colour(0xff1f2329) : juce::Colour(0xff636a78))
                                      : (isBar ? juce::Colour(0xffe6e8ec) : juce::Colour(0xff737b8c)));
                g.setFont(juce::Font(10.5f, isBar ? juce::Font::bold : juce::Font::plain));
                g.drawText(isBar ? juce::String(barNum) : (juce::String(barNum) + "." + juce::String(beatInBar)),
                           static_cast<int>(rx) + 4, static_cast<int>(kMenuBarH + kToolbarH) + 2, 34, 14, juce::Justification::left);
            }
            if (isBar && pxPerSec >= 90.0f) {
                g.setColour(isClassic ? juce::Colour(0xff6e7584) : juce::Colour(0xff687080));
                g.setFont(juce::Font(9.0f, juce::Font::plain));
                g.drawText(juce::String(t, 1) + "s", static_cast<int>(rx) + 4, static_cast<int>(kMenuBarH + kToolbarH) + 16, 40, 13, juce::Justification::left);
            }
        }
        g.restoreState();
    }

    // 5. Left 3-Column Melodyne Studio Ruler + Semitone Lanes
    const int loInt = static_cast<int>(std::floor(viewMinMidi));
    const int hiInt = static_cast<int>(std::ceil(viewMaxMidi));
    const float laneH = plot.getHeight() / std::max(1.0f, viewMaxMidi - viewMinMidi);
    const bool isChromatic = (params.scale == toneblob::ScaleType::Chromatic);
    const juce::String shortScale = kScaleShort[static_cast<int>(params.scale)];

    g.setColour(isClassic ? juce::Colour(0xffcfd2d7) : juce::Colour(0xff181a1f));
    g.fillRect(railW, plot.getY(), kRulerW, plot.getHeight());

    // Plot lanes & ruler rows clipped neatly
    {
        g.saveState();
        g.reduceClipRegion(static_cast<int>(railW), static_cast<int>(plot.getY()),
                             static_cast<int>(kRulerW + plot.getWidth()), static_cast<int>(plot.getHeight()));

        for (int m = loInt; m <= hiInt; ++m) {
            const float yCenter = midiToScreenY(static_cast<float>(m), plot);
            const float yTop = yCenter - laneH * 0.5f;
            const int pc = ((m % 12) + 12) % 12;
            const bool isRoot = (!isChromatic && pc == params.keyRoot);
            const bool inScale = toneblob::OfflinePitchEngine::isMidiInScale(m, params.keyRoot, params.scale);
            const bool isBlack = kIsBlackKey[pc];

            // Canvas row fill
            juce::Colour laneFill;
            if (isClassic) {
                laneFill = !isChromatic
                    ? (isRoot ? juce::Colour(0xfff6f7f9) : inScale ? juce::Colour(0xfff2f3f5) : juce::Colour(0xffe1e3e7))
                    : (isBlack ? juce::Colour(0xffe2e4e8) : juce::Colour(0xfff3f4f6));
            } else {
                laneFill = !isChromatic
                    ? (isRoot ? juce::Colour(0xff20242c) : inScale ? juce::Colour(0xff1a1d24) : juce::Colour(0xff13151a))
                    : (isBlack ? juce::Colour(0xff131519) : juce::Colour(0xff181b21));
            }
            g.setColour(laneFill);
            g.fillRect(plot.getX(), yTop, plot.getWidth(), laneH);

            // Crisp horizontal line
            g.setColour(isClassic
                ? (isRoot ? juce::Colour(0x38000000) : pc == 0 ? juce::Colour(0x24000000) : juce::Colour(0x14000000))
                : (isRoot ? juce::Colour(0x28ffffff) : pc == 0 ? juce::Colour(0x1affffff) : juce::Colour(0x0cffffff)));
            g.drawHorizontalLine(static_cast<int>(yTop), plot.getX(), plot.getRight());

            // Col 1: 440 tuning mini bar
            g.setColour(isClassic ? juce::Colour(0xffe4e6ea) : juce::Colour(0xff17191e));
            g.fillRect(railW, yTop, kColTuneW, laneH);
            if (laneH >= 10.0f) {
                const float barW = isRoot ? 14.0f : 11.0f;
                const float barH = std::clamp(laneH * 0.14f, 2.0f, 3.0f);
                const float bx = railW + (kColTuneW - barW) * 0.5f;
                g.setColour(isClassic ? (isRoot ? juce::Colours::white : juce::Colour(0xfff2f3f5)) : juce::Colour(0xff232730));
                g.fillRect(bx, yCenter - barH * 0.5f, barW, barH);
                g.setColour(isClassic ? (isRoot ? juce::Colour(0xff2e3239) : juce::Colour(0xff8d929d))
                                      : (isRoot ? juce::Colour(0xffe67e32) : juce::Colour(0xff4d5463)));
                g.drawRect(bx, yCenter - barH * 0.5f, barW, barH, isRoot ? 1.2f : 0.8f);
                if (isRoot) {
                    g.setColour(isClassic ? juce::Colour(0xffe4e6ea) : juce::Colour(0xff17191e));
                    g.fillEllipse(railW + kColTuneW * 0.5f + 1.5f, yCenter - 2.2f, 4.4f, 4.4f);
                    g.setColour(isClassic ? juce::Colour(0xff2e3239) : juce::Colour(0xffe67e32));
                    g.drawEllipse(railW + kColTuneW * 0.5f + 1.5f, yCenter - 2.2f, 4.4f, 4.4f, 1.0f);
                }
            }

            // Col 2: Key/Scale boxed row
            const float c2x = railW + kColTuneW;
            g.setColour(isClassic ? juce::Colour(0xffd2d5da) : juce::Colour(0xff14161a));
            g.fillRect(c2x, yTop, kColKeyW, laneH);
            const float padY = laneH >= 16.0f ? 1.5f : 0.7f;
            const juce::Rectangle<float> box(c2x + 3.0f, yTop + padY, kColKeyW - 6.0f, std::max(5.0f, laneH - padY * 2.0f));
            g.setColour(isRoot
                ? (isClassic ? juce::Colour(0xfff9fafb) : juce::Colour(0xff2a2e38))
                : ((!isChromatic ? inScale : !isBlack)
                    ? (isClassic ? juce::Colour(0xffeaecf0) : juce::Colour(0xff1f232b))
                    : (isClassic ? juce::Colour(0xffd6d9df) : juce::Colour(0xff16181e))));
            g.fillRect(box);
            g.setColour(isRoot
                ? (isClassic ? juce::Colour(0xff262930) : juce::Colour(0xffe67e32))
                : (isClassic ? juce::Colour(0xffa9aeb8) : juce::Colour(0xff2c313c)));
            g.drawRect(box, isRoot ? 1.1f : 0.7f);

            if (laneH >= 7.0f) {
                const juce::String rowLabel = isRoot ? (juce::String(kNoteNames[pc]) + " " + shortScale) : juce::String(kNoteNames[pc]);
                g.setColour(isRoot
                    ? (isClassic ? juce::Colour(0xff121418) : juce::Colours::white)
                    : (inScale
                        ? (isClassic ? juce::Colour(0xff3d424d) : juce::Colour(0xffb4bac6))
                        : (isClassic ? juce::Colour(0xff6b717d) : juce::Colour(0xff5c6372))));
                g.setFont(juce::Font(std::clamp(laneH * 0.66f, 6.8f, 10.5f), isRoot ? juce::Font::bold : juce::Font::plain));
                const float trimR = (laneH >= 11.5f) ? 11.0f : 2.0f;
                g.drawText(rowLabel, box.withTrimmedRight(trimR).toNearestInt(), juce::Justification::centred);

                if (laneH >= 11.5f) {
                    // Subtle up/down stepper arrows matching PitchCanvas.tsx
                    const float ax = box.getRight() - 6.5f;
                    juce::Path tri;
                    tri.addTriangle(ax, yCenter - 3.3f, ax - 2.1f, yCenter - 0.8f, ax + 2.1f, yCenter - 0.8f);
                    tri.addTriangle(ax, yCenter + 3.3f, ax - 2.1f, yCenter + 0.8f, ax + 2.1f, yCenter + 0.8f);
                    g.setColour(isClassic ? (isRoot ? juce::Colour(0xff585e6a) : juce::Colour(0xff969ba6)) : juce::Colour(0xff5d6473));
                    g.fillPath(tri);
                }
            }

            // Col 3: Octave number column
            const float c3x = railW + kColTuneW + kColKeyW;
            g.setColour(isClassic ? (isRoot ? juce::Colour(0xfff1f2f5) : juce::Colour(0xffe6e8ec))
                                  : (isRoot ? juce::Colour(0xff1d2027) : juce::Colour(0xff16181d)));
            g.fillRect(c3x, yTop, kColClefW, laneH);
            if ((isRoot || (isChromatic && pc == 0)) && laneH >= 7.0f) {
                g.setColour(isClassic ? juce::Colour(0xff2c3038) : juce::Colour(0xffd2d7e2));
                g.setFont(juce::Font(std::clamp(laneH * 0.68f, 7.2f, 10.0f), juce::Font::bold));
                g.drawText(juce::String(m / 12 - 1), static_cast<int>(c3x), static_cast<int>(yTop),
                           static_cast<int>(kColClefW), static_cast<int>(std::max(8.0f, laneH)), juce::Justification::centred);
            }
            g.setColour(isClassic ? juce::Colour(0xffbec2cb) : juce::Colour(0xff262a33));
            g.drawHorizontalLine(static_cast<int>(yTop), railW, railW + kColTuneW);
            g.drawHorizontalLine(static_cast<int>(yTop), c3x, railW + kRulerW);
        }
        g.restoreState();
    }

    // Ruler column dividers
    g.setColour(isClassic ? juce::Colour(0xff9fa4ae) : juce::Colour(0xff2f3440));
    g.drawVerticalLine(static_cast<int>(railW + kColTuneW), kMenuBarH + kToolbarH, plot.getBottom());
    g.drawVerticalLine(static_cast<int>(railW + kColTuneW + kColKeyW), kMenuBarH + kToolbarH, plot.getBottom());
    g.drawVerticalLine(static_cast<int>(plot.getX()) - 1, kMenuBarH + kToolbarH, plot.getBottom());

    // 6. Plot Contents (clipped cleanly)
    g.saveState();
    g.reduceClipRegion(plot.toNearestInt());

    // Vertical BPM bar/beat grid lines
    for (int bi = firstBeat; bi <= lastBeat; ++bi) {
        const float tx = timeToScreenX(bi * beatSec, plot);
        if (tx < plot.getX() || tx > plot.getRight()) continue;
        const bool isBar = (bi % 4 == 0);
        g.setColour(isClassic
            ? (isBar ? juce::Colour(0x2e000000) : juce::Colour(0x16000000))
            : (isBar ? juce::Colour(0x24ffffff) : juce::Colour(0x11ffffff)));
        g.drawVerticalLine(static_cast<int>(tx), plot.getY(), plot.getBottom());
    }

    if (src == nullptr) {
        g.setColour(isClassic ? juce::Colour(0xff525866) : juce::Colour(0xff8b92a1));
        g.setFont(juce::Font(13.0f, juce::Font::plain));
        g.drawText(juce::String::fromUTF8("Ch\xe1\xbb\x8dn Audio Event vocal trong Cubase \xe2\x86\x92 Audio \xe2\x86\x92 Extensions \xe2\x86\x92 MeLuadyne"),
                   plot.toNearestInt(), juce::Justification::centred);
    } else if (src->isAnalyzing) {
        g.setColour(isClassic ? juce::Colour(0xff525866) : juce::Colour(0xff8b92a1));
        g.setFont(juce::Font(13.0f, juce::Font::plain));
        g.drawText(juce::String::fromUTF8("\xc4\x90" "ang ph\xc3\xa2n t\xc3\xad" "ch cao \xc4\x91\xe1\xbb\x99 vocal..."),
                   plot.toNearestInt(), juce::Justification::centred);
    } else if (!src->detectedNotes.empty()) {
        const auto& notes = src->detectedNotes;
        const float maxHalfH = std::max(14.0f, laneH * 1.18f);

        // Determine flat vertical seams between adjacent notes (< 0.08s gap)
        std::vector<bool> flatL(notes.size(), false);
        std::vector<bool> flatR(notes.size(), false);
        for (size_t i = 0; i + 1 < notes.size(); ++i) {
            const double gapSec = static_cast<double>(notes[i + 1].startSample - notes[i].endSample) / sr;
            if (gapSec < 0.08) { flatR[i] = true; flatL[i + 1] = true; }
        }

        // 6. Melodyne Gray Metallic Target Boxes (Pitch & Split tools) & Vertical Cut Lines
        if (activeTool == ToolMode::Pitch || activeTool == ToolMode::Split) {
            const float boxH = std::max(10.0f, laneH);
            const float cutExt = std::max(9.0f, laneH * 0.52f);
            for (size_t i = 0; i < notes.size(); ++i) {
                const auto& b = notes[i];
                const float x1 = timeToScreenX(static_cast<double>(b.startSample) / sr, plot);
                const float x2 = timeToScreenX(static_cast<double>(b.endSample) / sr, plot);
                const float bw = std::max(10.0f, x2 - x1);
                if (x1 + bw < plot.getX() - 12.0f || x1 > plot.getRight() + 12.0f) continue;

                const bool isSel = selectedNoteIndices.count(static_cast<int>(i)) > 0;
                const float snappedRow = std::round(b.targetMidi);
                const float rowCenter = midiToScreenY(snappedRow, plot);
                const float boxTop = rowCenter - boxH * 0.5f;
                const juce::Rectangle<float> boxRect(x1, boxTop, bw, boxH);

                // Soft silver-gray metallic vertical gradient matching Melodyne screenshot
                if (isClassic) {
                    juce::ColourGradient bg(
                        isSel ? juce::Colour(0xffc9cdd5) : juce::Colour(0xffd2d5dc), x1, boxTop,
                        isSel ? juce::Colour(0xffdfe2e8) : juce::Colour(0xffeceef2), x1, boxTop + boxH, false);
                    bg.addColour(0.55, isSel ? juce::Colour(0xffeaecf0) : juce::Colour(0xfff5f6f8));
                    g.setGradientFill(bg);
                } else {
                    juce::ColourGradient bg(
                        isSel ? juce::Colour(0xff343a47) : juce::Colour(0xff272c36), x1, boxTop,
                        isSel ? juce::Colour(0xff232732) : juce::Colour(0xff1b1f27), x1, boxTop + boxH, false);
                    g.setGradientFill(bg);
                }
                g.fillRect(boxRect);

                // Crisp 1px border around gray note box
                g.setColour(isClassic
                    ? (isSel ? juce::Colour(0xff2f343d) : juce::Colour(0xff5b6069))
                    : (isSel ? juce::Colour(0xff8e98ab) : juce::Colour(0xff4a5160)));
                g.drawRect(boxRect, isSel ? 1.15f : 0.85f);

                // Vertical thin dark-gray cut/separation lines extending ABOVE & BELOW semitone box
                const bool showLeftCut = (activeTool == ToolMode::Split) || flatL[i];
                const bool showRightCut = (activeTool == ToolMode::Split) || flatR[i];
                g.setColour(isClassic ? juce::Colour(0xff5a5f68) : juce::Colour(0xff8f97a8));
                if (showLeftCut) {
                    g.drawLine(x1, boxTop - cutExt, x1, boxTop + boxH + cutExt, 1.0f);
                }
                if (showRightCut) {
                    g.drawLine(x1 + bw, boxTop - cutExt, x1 + bw, boxTop + boxH + cutExt, 1.0f);
                }
            }
        }

        // 6A. Organic Melodyne Thermal Blobs
        for (size_t i = 0; i < notes.size(); ++i) {
            const auto& b = notes[i];
            const float x1 = timeToScreenX(static_cast<double>(b.startSample) / sr, plot);
            const float x2 = timeToScreenX(static_cast<double>(b.endSample) / sr, plot);
            const float bw = std::max(10.0f, x2 - x1);
            if (x1 + bw < plot.getX() - 10.0f || x1 > plot.getRight() + 10.0f) continue;

            const float cy = midiToScreenY(b.targetMidi, plot);
            const float gainScale = std::clamp(std::pow(10.0f, b.gainDb / 20.0f), 0.35f, 1.48f);
            const bool isSel = selectedNoteIndices.count(static_cast<int>(i)) > 0;
            const bool isHov = (hoveredNoteIndex == static_cast<int>(i));
            const bool isOut = !isChromatic && !b.isSibilant && !isBypassed
                && !toneblob::OfflinePitchEngine::isMidiInScale(static_cast<int>(std::round(b.targetMidi)), params.keyRoot, params.scale);

            juce::Path blob;
            drawOrganicBlobPath(blob, x1, bw, cy, maxHalfH, b.envPeaks, gainScale, flatL[i], flatR[i]);

            // Subtle Melodyne drop shadow on classic light canvas
            if (isClassic) {
                g.setColour(isOut
                    ? (isSel ? juce::Colour(0x40192d82) : juce::Colour(0x281e40af))
                    : (isSel ? juce::Colour(0x3a500a28) : juce::Colour(0x243c0f19)));
                g.fillPath(blob, juce::AffineTransform::translation(0.0f, isSel ? 2.5f : 1.8f));
            }

            // Exact 9-stop thermal gradient from PitchCanvas.tsx (no duplicate stops at 0/1!)
            juce::Colour edgeCol, c20, c38, c50;
            bool isNineStop = false;
            juce::Colour c47, c48;
            if (isBypassed) {
                edgeCol = juce::Colour(0x458a919e);
                c50 = juce::Colour(0x66c3c8d2);
            } else if (b.isSibilant) {
                edgeCol = juce::Colour(0xb0808694);
                c50 = juce::Colour(0xc8dadee6);
            } else if (isOut && isSel) {
                edgeCol = juce::Colour(0xff1e1b5e);
                c20 = juce::Colour(0xff3137a8);
                c38 = juce::Colour(0xff2d76d8);
                c50 = juce::Colour(0xff72d5ff);
            } else if (isOut) {
                isNineStop = true;
                edgeCol = juce::Colour(0xff2a2f78);
                c20 = juce::Colour(0xff3c5ec2);
                c38 = juce::Colour(0xff53a2eb);
                c48 = juce::Colour(0xffc7efff);
                c50 = juce::Colour(0xffe8f9ff);
            } else if (isSel) {
                edgeCol = juce::Colour(0xff72084d);
                c20 = juce::Colour(0xffb4125f);
                c38 = juce::Colour(0xffdf4840);
                c50 = juce::Colour(0xfff06f3e);
            } else {
                isNineStop = true;
                edgeCol = juce::Colour(0xff8f135c);
                c20 = juce::Colour(0xffcc2a5c);
                c38 = juce::Colour(0xffee783d);
                c47 = juce::Colour(0xffffe896);
                c50 = juce::Colour(0xfffffadf);
            }
            juce::ColourGradient grad(edgeCol, x1, cy - maxHalfH,
                                      edgeCol, x1, cy + maxHalfH, false);
            if (isBypassed || b.isSibilant) {
                grad.addColour(0.50, c50);
            } else if (isNineStop) {
                grad.addColour(0.20, c20);
                grad.addColour(0.37, c38);
                grad.addColour(0.47, isOut ? c48 : c47);
                grad.addColour(0.50, c50);
                grad.addColour(0.53, isOut ? c48 : c47);
                grad.addColour(0.63, c38);
                grad.addColour(0.80, c20);
            } else {
                grad.addColour(0.19, c20);
                grad.addColour(0.38, c38);
                grad.addColour(0.50, c50);
                grad.addColour(0.62, c38);
                grad.addColour(0.81, c20);
            }
            g.setGradientFill(grad);
            g.fillPath(blob);

            // Interior clipped details (hover highlight, formant dashed bar, sibilance hatching, attack wedge, fade)
            {
                g.saveState();
                g.reduceClipRegion(blob);
                if (isHov && !isSel) {
                    g.setColour(juce::Colour(0x16ffffff));
                    g.fillRect(x1, cy - maxHalfH, bw, maxHalfH * 2.0f);
                }
                if (std::abs(b.formantShift) >= 0.08f) {
                    const float fy = cy - std::clamp(b.formantShift / 12.0f, -1.0f, 1.0f) * (maxHalfH * 0.65f);
                    g.setColour(juce::Colour(0xebfff082));
                    const float dash[2] = { 5.0f, 3.0f };
                    g.drawDashedLine(juce::Line<float>(x1 + 2.0f, fy, x1 + bw - 2.0f, fy), dash, 2, 1.8f);
                }
                if (b.isSibilant || activeTool == ToolMode::Sibilant) {
                    g.setColour(b.isSibilant
                        ? (isClassic ? juce::Colour(0x6b373e4a) : juce::Colour(0x58dce2ec))
                        : juce::Colour(0x24ffffff));
                    for (float hx = x1 - maxHalfH; hx < x1 + bw + maxHalfH; hx += 6.0f) {
                        g.drawLine(hx, cy + maxHalfH, hx + maxHalfH * 1.4f, cy - maxHalfH, 1.0f);
                    }
                }
                if (activeTool == ToolMode::Attack || std::abs(b.attackPct - 100.0f) >= 8.0f) {
                    const float atkW = std::clamp((200.0f - b.attackPct) / 200.0f, 0.08f, 0.45f) * std::min(44.0f, bw * 0.65f);
                    juce::Path wedge;
                    wedge.addTriangle(x1, cy - maxHalfH * 0.55f, x1 + atkW, cy, x1, cy + maxHalfH * 0.55f);
                    g.setColour(isClassic ? juce::Colour(0x9effffff) : juce::Colour(0x73ffebaa));
                    g.fillPath(wedge);
                }
                if (activeTool == ToolMode::Fade || b.transitionMs > 30.0f) {
                    const float fw = std::min(bw * 0.35f, (b.transitionMs / 1000.0f) * pxPerSec);
                    g.setColour(isClassic ? juce::Colour(0x45ffffff) : juce::Colour(0x45000000));
                    g.fillRect(x1, cy - maxHalfH, fw, maxHalfH * 2.0f);
                    g.fillRect(x1 + bw - fw, cy - maxHalfH, fw, maxHalfH * 2.0f);
                }
                g.restoreState();
            }

            // Crisp outline
            juce::Colour outlineCol;
            if (isOut) outlineCol = isSel ? juce::Colour(0xff0f172a) : (isClassic ? juce::Colour(0xb81e3a8a) : juce::Colour(0xad7dd3fc));
            else outlineCol = isSel ? juce::Colour(0xff3b0711) : (isClassic ? juce::Colour(0x6b6e0c3a) : juce::Colour(0x61ffbe82));
            g.setColour(outlineCol);
            g.strokePath(blob, juce::PathStrokeType(isSel ? 1.55f : isOut ? 1.15f : 0.85f));

            if (flatL[i]) {
                g.setColour(isOut ? juce::Colour(0xff1e3a8a) : (isSel ? juce::Colour(0xff2e050c) : juce::Colour(0xa6780e34)));
                g.drawLine(x1, cy - maxHalfH * 0.52f, x1, cy + maxHalfH * 0.52f, 1.35f);
            }
        }

        // 6B. Sleek Glowing Golden Transition Arcs (Pitch tool ONLY!)
        if (activeTool == ToolMode::Pitch) {
            for (size_t i = 0; i + 1 < notes.size(); ++i) {
                const auto& a = notes[i];
                const auto& b = notes[i + 1];
                if (static_cast<double>(b.startSample - a.endSample) / sr > 0.28) continue;
                float ax, ay, bx, by, c1x, c2x;
                getTransitionArcGeometry(a, b, sr, plot, ax, ay, bx, by, c1x, c2x);
                if (std::max(ax, bx) < plot.getX() - 12.0f || std::min(ax, bx) > plot.getRight() + 12.0f) continue;

                const bool isTransHov = (hoveredTransitionIndex == static_cast<int>(i + 1));
                juce::Path arc;
                arc.startNewSubPath(ax, ay);
                arc.cubicTo(c1x, ay, c2x, by, bx, by);

                g.setColour(isBypassed ? juce::Colour(0x5578a5dc)
                                       : isTransHov ? juce::Colour(0xebffc832) : juce::Colour(0x52ffb030));
                g.strokePath(arc, juce::PathStrokeType(isTransHov ? 5.8f : 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour(isBypassed ? juce::Colour(0xff8ec0f0)
                                       : isTransHov ? juce::Colour(0xfffff9c4) : juce::Colour(0xdcffdf55));
                g.strokePath(arc, juce::PathStrokeType(isTransHov ? 2.1f : 1.15f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

                const float dr = isTransHov ? 4.0f : 2.2f;
                g.setColour(isBypassed ? juce::Colour(0x8c8ec0f0)
                                       : isTransHov ? juce::Colour(0xfffff3a1) : juce::Colour(0x6effd24b));
                g.fillEllipse(ax - dr, ay - dr, dr * 2.0f, dr * 2.0f);
                g.fillEllipse(bx - dr, by - dr, dr * 2.0f, dr * 2.0f);
                if (isTransHov) {
                    g.setColour(juce::Colour(0xff6b3a00));
                    g.drawEllipse(ax - dr, ay - dr, dr * 2.0f, dr * 2.0f, 1.0f);
                    g.drawEllipse(bx - dr, by - dr, dr * 2.0f, dr * 2.0f, 1.0f);
                }
            }
        }

        // 6C. ONE Continuous Dark-Crimson Pitch Curve WITH Crisp Pale Halo (exact PitchCanvas.tsx look!)
        {
            juce::Path pitchCurve;
            bool started = false;
            for (size_t i = 0; i < notes.size(); ++i) {
                const auto& b = notes[i];
                const float x1 = timeToScreenX(static_cast<double>(b.startSample) / sr, plot);
                const float x2 = timeToScreenX(static_cast<double>(b.endSample) / sr, plot);
                const float bw = std::max(10.0f, x2 - x1);
                if (x1 + bw < plot.getX() - 40.0f || x1 > plot.getRight() + 40.0f) { started = false; continue; }

                const auto* prev = i > 0 ? &notes[i - 1] : nullptr;
                const auto* next = i + 1 < notes.size() ? &notes[i + 1] : nullptr;
                const double prevGap = prev ? static_cast<double>(b.startSample - prev->endSample) / sr : 99.0;
                const bool connected = prev != nullptr && prevGap >= -0.01 && prevGap <= 0.16
                    && std::abs(b.targetMidi - prev->targetMidi) <= 13.0f;
                const int steps = std::clamp(static_cast<int>(bw / 2.8f), 12, 52);

                for (int s = 0; s <= steps; ++s) {
                    const float t = static_cast<float>(s) / static_cast<float>(steps);
                    const float px = x1 + t * bw;
                    float dispMidi;
                    if (isBypassed) {
                        auto origCopy = b;
                        origCopy.targetMidi = b.origMidi;
                        origCopy.driftPct = 100.0f;
                        origCopy.modulationPct = 100.0f;
                        origCopy.transitionSmoothPct = 0.0f;
                        origCopy.vibEnabled = false;
                        origCopy.customCurve.clear();
                        dispMidi = toneblob::OfflinePitchEngine::evaluateDisplayedMidi(origCopy, t, sr, prev, next);
                    } else {
                        dispMidi = toneblob::OfflinePitchEngine::evaluateDisplayedMidi(b, t, sr, prev, next);
                    }
                    const float py = midiToScreenY(dispMidi, plot);
                    if (!started || (s == 0 && !connected)) {
                        pitchCurve.startNewSubPath(px, py);
                        started = true;
                    } else {
                        pitchCurve.lineTo(px, py);
                    }
                }
            }
            if (!pitchCurve.isEmpty()) {
                g.setColour(isClassic ? juce::Colour(0xd9fffcf0) : juce::Colour(0x47ffebc8));
                g.strokePath(pitchCurve, juce::PathStrokeType(3.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour(isBypassed ? juce::Colour(0xff2f65a3) : juce::Colour(0xff941404));
                g.strokePath(pitchCurve, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }

        // 6D. Vovious-style White Custom Curve & Hollow Circle Nodes (○)
        for (size_t i = 0; i < notes.size(); ++i) {
            const auto& b = notes[i];
            if (b.customCurve.size() < 2) continue;
            const float x1 = timeToScreenX(static_cast<double>(b.startSample) / sr, plot);
            const float x2 = timeToScreenX(static_cast<double>(b.endSample) / sr, plot);
            const float bw = std::max(10.0f, x2 - x1);
            juce::Path wp;
            for (size_t k = 0; k < b.customCurve.size(); ++k) {
                const float px = x1 + b.customCurve[k].t * bw;
                const float py = midiToScreenY(b.targetMidi + b.customCurve[k].offset, plot);
                if (k == 0) wp.startNewSubPath(px, py); else wp.lineTo(px, py);
            }
            g.setColour(isClassic ? juce::Colour(0x8c1c0c18) : juce::Colour(0x8c000000));
            g.strokePath(wp, juce::PathStrokeType(3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colours::white);
            g.strokePath(wp, juce::PathStrokeType(1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            if (activeTool == ToolMode::Draw || selectedNoteIndices.count(static_cast<int>(i)) > 0) {
                for (const auto& nd : b.customCurve) {
                    const float px = x1 + nd.t * bw;
                    const float py = midiToScreenY(b.targetMidi + nd.offset, plot);
                    g.setColour(juce::Colour(0x6e1e0a19)); g.fillEllipse(px - 4.8f, py - 4.8f, 9.6f, 9.6f);
                    g.setColour(juce::Colours::white); g.drawEllipse(px - 4.8f, py - 4.8f, 9.6f, 9.6f, 1.65f);
                }
            }
        }

        // Live freehand Brush Draw stroke preview (works inside OR outside notes & across multiple notes!)
        if (dragKind == DragKind::DrawCurve && drawStrokeWorld.size() >= 2) {
            juce::Path wp;
            for (size_t k = 0; k < drawStrokeWorld.size(); ++k) {
                const float px = timeToScreenX(drawStrokeWorld[k].timeSec, plot);
                const float py = midiToScreenY(drawStrokeWorld[k].midi, plot);
                if (k == 0) wp.startNewSubPath(px, py); else wp.lineTo(px, py);
            }
            g.setColour(juce::Colour(0x80000000));
            g.strokePath(wp, juce::PathStrokeType(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colours::white);
            g.strokePath(wp, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Split (Cut) tool crisp vertical cut guide line extending above & below semitone box
        if (activeTool == ToolMode::Split && hoverSplitNote >= 0 && static_cast<size_t>(hoverSplitNote) < notes.size()) {
            const float rowCenter = midiToScreenY(std::round(notes[static_cast<size_t>(hoverSplitNote)].targetMidi), plot);
            const float cutExt = std::max(11.0f, laneH * 0.62f);
            const float yTopCut = rowCenter - laneH * 0.5f - cutExt;
            const float yBotCut = rowCenter + laneH * 0.5f + cutExt;
            g.setColour(isClassic ? juce::Colour(0xff1e2228) : juce::Colours::white);
            g.drawLine(hoverSplitX, yTopCut, hoverSplitX, yBotCut, 1.4f);

            // Tiny crisp cut triangles at top & bottom (authentic Melodyne Note Separation marker)
            juce::Path marker;
            marker.addTriangle(hoverSplitX, yTopCut + 4.5f, hoverSplitX - 3.6f, yTopCut, hoverSplitX + 3.6f, yTopCut);
            marker.addTriangle(hoverSplitX, yBotCut - 4.5f, hoverSplitX - 3.6f, yBotCut, hoverSplitX + 3.6f, yBotCut);
            g.setColour(juce::Colour(0xffe67e32));
            g.fillPath(marker);
        }

        // Vovious-style On-Note Hover Tool Overlay (hidden during Draw/Split/Pan/Zoom so brush always draws cleanly)
        const int vovIdx = (activeVoviousHandle != VoviousHandle::None && dragNoteIndex >= 0)
            ? dragNoteIndex : voviousNoteIndex;
        if (!paletteOpen && activeTool != ToolMode::Split && activeTool != ToolMode::Draw
            && activeTool != ToolMode::Pan && activeTool != ToolMode::Zoom
            && dragKind != DragKind::Marquee && dragKind != DragKind::DrawCurve && dragKind != DragKind::Pan
            && vovIdx >= 0 && static_cast<size_t>(vovIdx) < notes.size()) {
            paintVoviousOverlay(g, notes[static_cast<size_t>(vovIdx)], sr, plot);
        }

        // Marquee selection box
        if (dragKind == DragKind::Marquee) {
            const auto mq = juce::Rectangle<float>::leftTopRightBottom(
                std::min(dragStartX, dragCurrX), std::min(dragStartY, dragCurrY),
                std::max(dragStartX, dragCurrX), std::max(dragStartY, dragCurrY));
            g.setColour(isClassic ? juce::Colour(0x1ab41655) : juce::Colour(0x24e67e32));
            g.fillRect(mq);
            g.setColour(isClassic ? juce::Colour(0xb8911044) : juce::Colour(0xcce67e32));
            g.drawRect(mq, 1.0f);
        }

        // Live playhead cursor (prefers active in-editor preview, else Cubase host playhead)
        const int64_t prevPh = src->previewPlayheadSample.load(std::memory_order_relaxed);
        const int64_t phSample = prevPh >= 0 ? prevPh : src->lastPlayheadSample.load(std::memory_order_relaxed);
        if (phSample >= 0) {
            const float phX = timeToScreenX(static_cast<double>(phSample) / sr, plot);
            if (phX >= plot.getX() && phX <= plot.getRight()) {
                g.setColour(juce::Colour(0xffe67e32));
                g.drawLine(phX, plot.getY(), phX, plot.getBottom(), 1.6f);
            }
        }
    }

    g.restoreState(); // end plot clip

    // Playhead pentagon cap inside timeline ruler
    if (src != nullptr) {
        const int64_t prevPh = src->previewPlayheadSample.load(std::memory_order_relaxed);
        const int64_t phSample = prevPh >= 0 ? prevPh : src->lastPlayheadSample.load(std::memory_order_relaxed);
        if (phSample >= 0) {
            const float phX = timeToScreenX(static_cast<double>(phSample) / sr, plot);
            if (phX >= plot.getX() - 6.0f && phX <= plot.getRight() + 6.0f) {
                juce::Path cap;
                cap.startNewSubPath(phX - 5.5f, kMenuBarH + kToolbarH + 4.0f);
                cap.lineTo(phX + 5.5f, kMenuBarH + kToolbarH + 4.0f);
                cap.lineTo(phX + 5.5f, kMenuBarH + kToolbarH + 12.0f);
                cap.lineTo(phX, kMenuBarH + kToolbarH + 19.0f);
                cap.lineTo(phX - 5.5f, kMenuBarH + kToolbarH + 12.0f);
                cap.closeSubPath();
                g.setColour(juce::Colour(0xffe67e32));
                g.fillPath(cap);
            }
        }
    }

    // Bottom-right corner cap between scrollbars
    g.setColour(isClassic ? juce::Colour(0xffcfd2d7) : juce::Colour(0xff15171c));
    g.fillRect(plot.getRight(), plot.getBottom(), kScrollBarSize, kScrollBarSize);
    g.setColour(isClassic ? juce::Colour(0xff9fa4ae) : juce::Colour(0xff2a2e37));
    g.drawHorizontalLine(static_cast<int>(plot.getBottom()), railW, W);

    // Floating Drag Tooltip
    if (showDragTooltip && dragTooltipText.isNotEmpty()) {
        g.setFont(juce::Font(11.0f, juce::Font::bold));
        const float tw = g.getCurrentFont().getStringWidthFloat(dragTooltipText) + 14.0f;
        const float tx = std::clamp(dragCurrX + 12.0f, plot.getX() + 4.0f, plot.getRight() - tw - 4.0f);
        const float ty = std::clamp(dragCurrY - 26.0f, plot.getY() + 4.0f, plot.getBottom() - 22.0f);
        const juce::Rectangle<float> tr(tx, ty, tw, 20.0f);
        g.setColour(juce::Colour(0xeb181a1f));
        g.fillRoundedRectangle(tr, 3.0f);
        g.setColour(juce::Colour(0xffe67e32));
        g.drawRoundedRectangle(tr, 3.0f, 1.0f);
        g.setColour(juce::Colours::white);
        g.drawText(dragTooltipText, tr.toNearestInt(), juce::Justification::centred);
    }

    // 7. Right-click hold-drag-release Floating Tool Palette
    if (paletteOpen) paintFloatingPalette(g);
}

// ============================================================================
// Responsive Layout — NOTHING clips even inside narrow Cubase Lower Zone!
// ============================================================================
void ToneBlobAudioProcessorEditor::resized() {
    const int w = getWidth();
    isCompactWidth = (w < 840);

    // Menu Bar (26px)
    int mx = 6;
    const int menuWidths[5] = { 62, 42, 68, 58, 44 };
    for (int i = 0; i < 5; ++i) {
        menuBtns[i].setBounds(mx, 2, menuWidths[i], static_cast<int>(kMenuBarH) - 4);
        mx += menuWidths[i] + 2;
    }

    // Toolbar (42px)
    const int ty = static_cast<int>(kMenuBarH) + 8;
    keyBox.setBounds(40, ty, 52, 26);
    scaleBox.setBounds(96, ty, 94, 26);

    // Right cluster (always anchored inside w - 8 so Fit NEVER clips!)
    const int endX = w - 8;
    fitBtn.setBounds(endX - 34, ty, 34, 26);
    zoomInBtn.setBounds(endX - 60, ty, 24, 26);
    zoomOutBtn.setBounds(endX - 86, ty, 24, 26);
    redoBtn.setBounds(endX - 114, ty, 24, 26);
    undoBtn.setBounds(endX - 140, ty, 24, 26);
    const float rightLimit = static_cast<float>(endX - 148);

    // Center cluster sizes
    const float toolStripW = static_cast<float>(kNumStripTools) * 27.0f; // 189px
    const float modeW = 78.0f;
    const float readoutW = 126.0f;
    const float macroW = 4.0f * 28.0f - 2.0f; // 110px

    const float leftEnd = (w >= 960) ? 276.0f : (w >= 900 ? 246.0f : 198.0f);
    const float avail = rightLimit - leftEnd;

    showModeStrip = (avail >= toolStripW + macroW + modeW + 24.0f);
    showReadouts  = (avail >= toolStripW + macroW + modeW + readoutW + 38.0f);

    float totalCenter = toolStripW + macroW + 10.0f
        + (showModeStrip ? modeW + 8.0f : 0.0f)
        + (showReadouts ? readoutW + 8.0f : 0.0f);

    float cx = leftEnd + std::max(0.0f, (avail - totalCenter) * 0.5f);
    if (showModeStrip) {
        modeStripX = cx;
        cx += modeW + 8.0f;
    } else {
        modeStripX = -999.0f;
    }
    toolStripX = cx;
    cx += toolStripW + 8.0f;
    if (showReadouts) {
        readoutX = cx;
        cx += readoutW + 8.0f;
    } else {
        readoutX = -999.0f;
    }
    macroStripX = cx;

    const auto plot = getEditorPlotBounds();
    hScrollBar.setBounds(static_cast<int>(plot.getX()), static_cast<int>(plot.getBottom()),
                         static_cast<int>(plot.getWidth()), static_cast<int>(kScrollBarSize));
    vScrollBar.setBounds(static_cast<int>(plot.getRight()), static_cast<int>(plot.getY()),
                         static_cast<int>(kScrollBarSize), static_cast<int>(plot.getHeight()));
    updateScrollBars();
}

// ============================================================================
// Mouse & Keyboard Interactions
// ============================================================================
void ToneBlobAudioProcessorEditor::mouseMove(const juce::MouseEvent& e) {
    if (paletteOpen) return;
    auto* src = getPrimaryARASource();
    const auto plot = getEditorPlotBounds();
    if (!src || !plot.contains(e.position)) {
        const bool hadHover = (hoveredNoteIndex != -1 || voviousNoteIndex != -1
            || hoveredVoviousHandle != VoviousHandle::None || hoveredTransitionIndex != -1 || hoverSplitNote != -1);
        hoveredNoteIndex = -1;
        voviousNoteIndex = -1;
        hoveredVoviousHandle = VoviousHandle::None;
        hoveredTransitionIndex = -1;
        hoverSplitNote = -1;
        hoverSplitX = -1.0f;
        setMouseCursor(juce::MouseCursor::NormalCursor);
        if (hadHover) repaint();
        return;
    }

    const double sr = std::max(8000.0, src->getSampleRate());
    const int prevHovNote = hoveredNoteIndex;
    const int prevVovNote = voviousNoteIndex;
    const VoviousHandle prevVovHandle = hoveredVoviousHandle;
    const int prevTrans = hoveredTransitionIndex;
    const int prevSplitNote = hoverSplitNote;
    const float prevSplitX = hoverSplitX;

    hoverSplitNote = -1;
    hoverSplitX = -1.0f;
    if (activeTool == ToolMode::Pitch) {
        hoveredTransitionIndex = hitTestTransitionArc(e.position, src->detectedNotes, plot, sr);
    } else {
        hoveredTransitionIndex = -1;
    }

    // Sticky Vovious overlay check so user can move onto top/bottom handles & circular buttons without flicker
    VoviousHandle nextVovHandle = VoviousHandle::None;
    int nextVovNote = -1;
    const bool allowVovious = (activeTool != ToolMode::Split && activeTool != ToolMode::Draw
                               && activeTool != ToolMode::Pan && activeTool != ToolMode::Zoom);
    if (allowVovious && voviousNoteIndex >= 0 && static_cast<size_t>(voviousNoteIndex) < src->detectedNotes.size()) {
        bool insideZone = false;
        nextVovHandle = hitTestVoviousHandle(e.position, src->detectedNotes[static_cast<size_t>(voviousNoteIndex)],
                                             sr, plot, insideZone);
        if (insideZone) nextVovNote = voviousNoteIndex;
    }

    int edge = 0;
    hoveredNoteIndex = hitTestNoteAt(e.position, src->detectedNotes, plot, sr, edge);
    if (activeTool == ToolMode::Split && hoveredNoteIndex >= 0) {
        hoverSplitNote = hoveredNoteIndex;
        hoverSplitX = e.position.x;
    }

    if (allowVovious) {
        if (nextVovHandle == VoviousHandle::None && hoveredNoteIndex >= 0) {
            nextVovNote = hoveredNoteIndex;
            bool insideZone = false;
            nextVovHandle = hitTestVoviousHandle(e.position, src->detectedNotes[static_cast<size_t>(hoveredNoteIndex)],
                                                 sr, plot, insideZone);
        }
    } else {
        nextVovNote = -1;
        nextVovHandle = VoviousHandle::None;
    }

    voviousNoteIndex = nextVovNote;
    hoveredVoviousHandle = nextVovHandle;

    // Cursor priority: Vovious handle > Golden Transition arc > Edge trim > Active tool icon!
    if (hoveredVoviousHandle == VoviousHandle::BtnAudition || hoveredVoviousHandle == VoviousHandle::BtnReset) {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    } else if (hoveredVoviousHandle == VoviousHandle::TrimL || hoveredVoviousHandle == VoviousHandle::TrimR) {
        setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
    } else if (hoveredVoviousHandle != VoviousHandle::None) {
        setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    } else if (hoveredTransitionIndex >= 0) {
        setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    } else if (hoveredNoteIndex >= 0 && edge != 0 && (activeTool == ToolMode::Main || activeTool == ToolMode::Timing)) {
        setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
    } else {
        setMouseCursor(getActiveToolCursor());
    }

    if (hoveredNoteIndex != prevHovNote || voviousNoteIndex != prevVovNote
        || hoveredVoviousHandle != prevVovHandle || hoveredTransitionIndex != prevTrans
        || hoverSplitNote != prevSplitNote || (hoverSplitNote >= 0 && std::abs(hoverSplitX - prevSplitX) > 0.5f)) {
        repaint();
    }
}

void ToneBlobAudioProcessorEditor::mouseExit(const juce::MouseEvent&) {
    if (dragKind != DragKind::None || paletteOpen) return;
    hoveredNoteIndex = -1;
    voviousNoteIndex = -1;
    hoveredVoviousHandle = VoviousHandle::None;
    hoveredTransitionIndex = -1;
    hoverSplitNote = -1;
    hoverSplitX = -1.0f;
    repaint();
}

void ToneBlobAudioProcessorEditor::mouseDown(const juce::MouseEvent& e) {
    if (e.mods.isRightButtonDown()) {
        paletteOpen = true;
        paletteDragged = false;
        paletteOrigin = e.position;
        paletteDownPos = e.position;
        hoveredPaletteIndex = hitTestPaletteIndex(e.position);
        repaint();
        return;
    }

    // Track rail toggle
    if (getTrackToggleRect().contains(e.position)) {
        showTrackRail = !showTrackRail;
        resized();
        repaint();
        return;
    }

    // Play/Stop vocal phrase preview toggle (only when visible)
    {
        const auto pr = getPlayToggleRect();
        const bool playVisible = (pr.getRight() < modeStripX - 4.0f || (!showModeStrip && pr.getRight() < toolStripX - 4.0f));
        if (playVisible && pr.contains(e.position)) {
            if (auto* psrc = getPrimaryARASource()) {
                const bool isPrev = psrc->auditionActiveFlag.load(std::memory_order_relaxed)
                    && psrc->auditionMode.load(std::memory_order_relaxed) == 2;
                if (isPrev) {
                    psrc->stopAudition();
                } else {
                    const double psr = std::max(8000.0, psrc->getSampleRate());
                    const int64_t totalLen = psrc->getSampleCount();
                    const int64_t startSamp = !psrc->detectedNotes.empty()
                        ? std::max<int64_t>(0, std::min<int64_t>(totalLen - 1, static_cast<int64_t>(viewStartSec * psr)))
                        : 0;
                    const int64_t endSamp = !psrc->detectedNotes.empty()
                        ? std::min<int64_t>(totalLen, psrc->detectedNotes.back().endSample + static_cast<int64_t>(psr * 0.2))
                        : totalLen;
                    psrc->triggerPhrasePreview(startSamp, endSamp);
                }
                repaint();
            }
            return;
        }
    }

    // 3-Button Mode Toggle (Tuned / Bypass / # Scale Snap)
    if (showModeStrip) {
        if (getModeToggleRect(0).contains(e.position)) {
            isBypassed = false;
            audioProcessor.editorBypassed.store(false, std::memory_order_relaxed);
            repaint(); return;
        }
        if (getModeToggleRect(1).contains(e.position)) {
            isBypassed = !isBypassed;
            audioProcessor.editorBypassed.store(isBypassed, std::memory_order_relaxed);
            repaint(); return;
        }
        if (getModeToggleRect(2).contains(e.position)) {
            snapToScale = !snapToScale;
            audioProcessor.editorSnapToScale.store(snapToScale, std::memory_order_relaxed);
            repaint(); return;
        }
    }

    // Tool strip click
    const int toolIdx = hitTestToolStrip(e.position);
    if (toolIdx >= 0) {
        activeTool = kStripOrder[toolIdx];
        hoveredTransitionIndex = -1;
        if (activeTool == ToolMode::Split || activeTool == ToolMode::Pan || activeTool == ToolMode::Zoom) {
            voviousNoteIndex = -1;
            hoveredVoviousHandle = VoviousHandle::None;
        }
        setMouseCursor(getActiveToolCursor());
        repaint();
        return;
    }

    // Macro buttons click
    for (int i = 0; i < 4; ++i) {
        if (getMacroBtnRect(i).contains(e.position)) {
            if (i == 0) openPitchMacroPopup();
            else if (i == 1) openTimeMacroPopup();
            else if (i == 2) openLevelMacroPopup();
            else openVibratoPopup();
            return;
        }
    }

    auto* src = getPrimaryARASource();
    if (!src) return;
    const auto plot = getEditorPlotBounds();
    if (!plot.contains(e.position)) return;
    const double sr = std::max(8000.0, src->getSampleRate());

    dragStartX = e.position.x;
    dragStartY = e.position.y;
    dragCurrX = e.position.x;
    dragCurrY = e.position.y;
    showDragTooltip = false;

    if (activeTool == ToolMode::Zoom) {
        viewSpanSec = std::clamp(viewSpanSec * (e.mods.isAltDown() ? 1.35 : 0.72), 1.2, 120.0);
        updateScrollBars(); repaint(); return;
    }
    if (activeTool == ToolMode::Pan || e.mods.isMiddleButtonDown()) {
        dragKind = DragKind::Pan;
        dragInitViewStart = viewStartSec;
        dragInitViewMinMidi = viewMinMidi;
        return;
    }

    // Brush Draw tool starts ANYWHERE in the plot area — inside OR outside notes!
    if (activeTool == ToolMode::Draw) {
        pushUndo();
        dragKind = DragKind::DrawCurve;
        dragNoteIndex = -1;
        drawStrokeWorld.clear();
        drawStrokeWorld.push_back({ std::max(0.0, screenXToTime(e.position.x, plot)),
                                    std::clamp(screenYToMidi(e.position.y, plot), kMinMidiLimit, kMaxMidiLimit) });
        repaint();
        return;
    }

    // Vovious-style On-Note Hover Handles & Buttons (highest priority when hovering a note overlay)
    if (activeTool != ToolMode::Split && activeTool != ToolMode::Pan && activeTool != ToolMode::Zoom
        && voviousNoteIndex >= 0 && static_cast<size_t>(voviousNoteIndex) < src->detectedNotes.size()) {
        bool insideZone = false;
        const auto vh = hitTestVoviousHandle(e.position, src->detectedNotes[static_cast<size_t>(voviousNoteIndex)],
                                             sr, plot, insideZone);
        if (vh != VoviousHandle::None) {
            auto& b = src->detectedNotes[static_cast<size_t>(voviousNoteIndex)];
            selectedNoteIndices.clear();
            selectedNoteIndices.insert(voviousNoteIndex);
            primarySelectedIndex = voviousNoteIndex;

            if (vh == VoviousHandle::BtnAudition) {
                auditionNoteAt(voviousNoteIndex);
                repaint();
                return;
            }
            if (vh == VoviousHandle::BtnReset) {
                pushUndo();
                b.targetMidi = b.origMidi;
                b.startSample = b.origStartSample;
                b.endSample = b.origEndSample;
                b.driftPct = 100.0f;
                b.modulationPct = 100.0f;
                b.formantShift = 0.0f;
                b.gainDb = 0.0f;
                b.attackPct = 100.0f;
                b.transitionMs = 18.0f;
                b.transitionSmoothPct = 20.0f;
                b.vibEnabled = false;
                b.customCurve.clear();
                syncNotesToAudio();
                auditionNoteAt(voviousNoteIndex);
                repaint();
                return;
            }

            pushUndo();
            dragInitNotes = src->detectedNotes;
            dragInitStartSample = b.startSample;
            dragInitEndSample = b.endSample;
            dragNoteIndex = voviousNoteIndex;
            activeVoviousHandle = vh;
            if (vh == VoviousHandle::DriftTopL) { dragKind = DragKind::NoteDrift; dragInitVal = b.driftPct; }
            else if (vh == VoviousHandle::GainTopC) { dragKind = DragKind::NoteAmp; dragInitVal = b.gainDb; }
            else if (vh == VoviousHandle::FormantTopR) { dragKind = DragKind::NoteFormant; dragInitVal = b.formantShift; }
            else if (vh == VoviousHandle::TrimL) { dragKind = DragKind::NoteResizeLeft; }
            else if (vh == VoviousHandle::TrimR) { dragKind = DragKind::NoteResizeRight; }
            else if (vh == VoviousHandle::SmoothBotL) { dragKind = DragKind::Transition; dragInitVal = b.transitionSmoothPct; }
            else if (vh == VoviousHandle::ModBotC) { dragKind = DragKind::NoteMod; dragInitVal = b.modulationPct; }
            else if (vh == VoviousHandle::FadeBotR) { dragKind = DragKind::NoteFade; dragInitVal = b.transitionMs; }
            repaint();
            return;
        }
    }

    // Pitch tool golden transition arc drag
    if (activeTool == ToolMode::Pitch) {
        const int tIdx = hitTestTransitionArc(e.position, src->detectedNotes, plot, sr);
        if (tIdx >= 0) {
            pushUndo();
            dragKind = DragKind::Transition;
            dragNoteIndex = tIdx;
            dragInitVal = src->detectedNotes[static_cast<size_t>(tIdx)].transitionSmoothPct;
            return;
        }
    }

    int edge = 0;
    const int hitIdx = hitTestNoteAt(e.position, src->detectedNotes, plot, sr, edge);
    if (hitIdx >= 0) {
        auto& b = src->detectedNotes[static_cast<size_t>(hitIdx)];
        if (e.mods.isShiftDown()) {
            if (selectedNoteIndices.count(hitIdx)) selectedNoteIndices.erase(hitIdx);
            else selectedNoteIndices.insert(hitIdx);
        } else if (selectedNoteIndices.count(hitIdx) == 0) {
            selectedNoteIndices.clear();
            selectedNoteIndices.insert(hitIdx);
        }
        primarySelectedIndex = hitIdx;
        dragNoteIndex = hitIdx;

        if (activeTool == ToolMode::Split) {
            const float x1 = timeToScreenX(static_cast<double>(b.startSample) / sr, plot);
            const float x2 = timeToScreenX(static_cast<double>(b.endSample) / sr, plot);
            const float frac = std::clamp((e.position.x - x1) / std::max(1.0f, x2 - x1), 0.12f, 0.88f);
            pushUndo();
            toneblob::NoteBlob right = b;
            const int64_t splitSample = b.startSample + static_cast<int64_t>(static_cast<double>(b.endSample - b.startSample) * frac);
            b.endSample = splitSample;
            right.startSample = splitSample;
            right.customCurve.clear();
            src->detectedNotes.insert(src->detectedNotes.begin() + hitIdx + 1, right);
            voviousNoteIndex = -1;
            hoveredVoviousHandle = VoviousHandle::None;
            syncNotesToAudio();
            repaint();
            return;
        }

        pushUndo();
        dragInitNotes = src->detectedNotes;
        dragInitStartSample = b.startSample;
        dragInitEndSample = b.endSample;

        if (edge == -1 && (activeTool == ToolMode::Main || activeTool == ToolMode::Timing)) {
            dragKind = DragKind::NoteResizeLeft;
        } else if (edge == 1 && (activeTool == ToolMode::Main || activeTool == ToolMode::Timing)) {
            dragKind = DragKind::NoteResizeRight;
        } else if (activeTool == ToolMode::Modulation) { dragKind = DragKind::NoteMod; dragInitVal = b.modulationPct; }
        else if (activeTool == ToolMode::Drift) { dragKind = DragKind::NoteDrift; dragInitVal = b.driftPct; }
        else if (activeTool == ToolMode::Formant) { dragKind = DragKind::NoteFormant; dragInitVal = b.formantShift; }
        else if (activeTool == ToolMode::Amplitude || activeTool == ToolMode::Sibilant) { dragKind = DragKind::NoteAmp; dragInitVal = b.gainDb; }
        else if (activeTool == ToolMode::Attack) { dragKind = DragKind::NoteAttack; dragInitVal = b.attackPct; }
        else if (activeTool == ToolMode::Fade) { dragKind = DragKind::NoteFade; dragInitVal = b.transitionMs; }
        else if (activeTool == ToolMode::Timing) { dragKind = DragKind::NoteTiming; }
        else { dragKind = DragKind::NotePitch; dragInitVal = b.targetMidi; }
        lastAuditionMidi = b.targetMidi;
        auditionNoteAt(hitIdx);
        repaint();
        return;
    }

    // Empty background drag starts Marquee selection
    if (!e.mods.isShiftDown()) {
        selectedNoteIndices.clear();
        primarySelectedIndex = -1;
    }
    dragKind = DragKind::Marquee;
    repaint();
}

void ToneBlobAudioProcessorEditor::mouseDrag(const juce::MouseEvent& e) {
    dragCurrX = e.position.x;
    dragCurrY = e.position.y;

    if (paletteOpen) {
        if (e.position.getDistanceFrom(paletteDownPos) >= 5.0f) paletteDragged = true;
        hoveredPaletteIndex = hitTestPaletteIndex(e.position);
        repaint();
        return;
    }

    auto* src = getPrimaryARASource();
    if (!src || dragKind == DragKind::None) return;
    const auto plot = getEditorPlotBounds();
    const double sr = std::max(8000.0, src->getSampleRate());

    if (dragKind == DragKind::Pan) {
        const double dxSec = (static_cast<double>(dragStartX - e.position.x) / std::max(1.0, static_cast<double>(plot.getWidth()))) * viewSpanSec;
        const float vSpan = viewMaxMidi - viewMinMidi;
        const float dyMidi = ((e.position.y - dragStartY) / std::max(1.0f, plot.getHeight())) * vSpan;
        viewStartSec = dragInitViewStart + dxSec;
        viewMinMidi = std::clamp(dragInitViewMinMidi + dyMidi, kMinMidiLimit, kMaxMidiLimit - vSpan);
        viewMaxMidi = viewMinMidi + vSpan;
        updateScrollBars();
        repaint();
        return;
    }

    if (dragKind == DragKind::Marquee) {
        const auto mq = juce::Rectangle<float>::leftTopRightBottom(
            std::min(dragStartX, dragCurrX), std::min(dragStartY, dragCurrY),
            std::max(dragStartX, dragCurrX), std::max(dragStartY, dragCurrY));
        selectedNoteIndices.clear();
        for (size_t i = 0; i < src->detectedNotes.size(); ++i) {
            const auto& n = src->detectedNotes[i];
            const float x1 = timeToScreenX(static_cast<double>(n.startSample) / sr, plot);
            const float x2 = timeToScreenX(static_cast<double>(n.endSample) / sr, plot);
            const float cy = midiToScreenY(n.targetMidi, plot);
            if (mq.intersects(juce::Rectangle<float>(x1, cy - 10.0f, std::max(6.0f, x2 - x1), 20.0f))) {
                selectedNoteIndices.insert(static_cast<int>(i));
                if (primarySelectedIndex < 0) primarySelectedIndex = static_cast<int>(i);
            }
        }
        repaint();
        return;
    }

    if (dragKind == DragKind::DrawCurve) {
        drawStrokeWorld.push_back({ std::max(0.0, screenXToTime(e.position.x, plot)),
                                    std::clamp(screenYToMidi(e.position.y, plot), kMinMidiLimit, kMaxMidiLimit) });
        showDragTooltip = false;
        repaint();
        return;
    }

    if (dragNoteIndex < 0 || static_cast<size_t>(dragNoteIndex) >= src->detectedNotes.size()) return;
    auto& b = src->detectedNotes[static_cast<size_t>(dragNoteIndex)];
    const float dy = dragStartY - e.position.y;
    const float dx = e.position.x - dragStartX;
    showDragTooltip = true;

    if (dragKind == DragKind::NotePitch) {
        const float pxPerSemi = plot.getHeight() / std::max(1.0f, viewMaxMidi - viewMinMidi);
        const float fine = e.mods.isAltDown() ? 0.25f : 1.0f;
        const float rawDelta = (dy / std::max(4.0f, pxPerSemi)) * fine;
        float nextMidi = std::clamp(dragInitVal + rawDelta, 32.0f, 92.0f);
        if (snapToScale && !e.mods.isAltDown()) {
            const auto params = audioProcessor.readPitchParams();
            nextMidi = toneblob::OfflinePitchEngine::snapToScale(nextMidi, params.keyRoot, params.scale);
        }
        const float shift = nextMidi - dragInitVal;
        for (int idx : selectedNoteIndices) {
            if (idx >= 0 && static_cast<size_t>(idx) < src->detectedNotes.size() && static_cast<size_t>(idx) < dragInitNotes.size()) {
                src->detectedNotes[static_cast<size_t>(idx)].targetMidi = std::clamp(dragInitNotes[static_cast<size_t>(idx)].targetMidi + shift, 32.0f, 92.0f);
            }
        }
        dragTooltipText = formatMidiLabel(b.targetMidi);
        if (std::abs(b.targetMidi - lastAuditionMidi) >= 0.45f) {
            lastAuditionMidi = b.targetMidi;
            auditionNoteAt(dragNoteIndex);
        }
    } else if (dragKind == DragKind::NoteMod) {
        b.modulationPct = std::clamp(dragInitVal + dy * 1.4f, 0.0f, 200.0f);
        dragTooltipText = "Mod " + juce::String(static_cast<int>(std::round(b.modulationPct))) + "%";
    } else if (dragKind == DragKind::NoteDrift) {
        b.driftPct = std::clamp(dragInitVal + dy * 1.4f, 0.0f, 200.0f);
        dragTooltipText = "Drift " + juce::String(static_cast<int>(std::round(b.driftPct))) + "%";
    } else if (dragKind == DragKind::NoteFormant) {
        b.formantShift = std::clamp(dragInitVal + dy * 0.10f, -12.0f, 12.0f);
        dragTooltipText = "Formant " + juce::String(b.formantShift >= 0.0f ? "+" : "") + juce::String(b.formantShift, 1) + "st";
    } else if (dragKind == DragKind::NoteAmp) {
        b.gainDb = std::clamp(dragInitVal + dy * 0.15f, -18.0f, 12.0f);
        dragTooltipText = juce::String(b.gainDb >= 0.0f ? "+" : "") + juce::String(b.gainDb, 1) + " dB";
    } else if (dragKind == DragKind::NoteAttack) {
        b.attackPct = std::clamp(dragInitVal + dy * 1.2f, 0.0f, 200.0f);
        dragTooltipText = "Attack " + juce::String(static_cast<int>(std::round(b.attackPct))) + "%";
    } else if (dragKind == DragKind::NoteFade) {
        b.transitionMs = std::clamp(dragInitVal + dy * 0.8f, 5.0f, 180.0f);
        dragTooltipText = "Fade " + juce::String(static_cast<int>(std::round(b.transitionMs))) + "ms";
    } else if (dragKind == DragKind::NoteTiming) {
        const double dSec = (static_cast<double>(dx) / std::max(1.0, static_cast<double>(plot.getWidth()))) * viewSpanSec;
        const int64_t dSamp = static_cast<int64_t>(dSec * sr);
        b.startSample = std::max<int64_t>(0, dragInitStartSample + dSamp);
        b.endSample = std::max<int64_t>(b.startSample + 256, dragInitEndSample + dSamp);
        dragTooltipText = juce::String(dSec >= 0.0 ? "+" : "") + juce::String(dSec * 1000.0, 0) + "ms";
    } else if (dragKind == DragKind::NoteResizeLeft) {
        const double dSec = (static_cast<double>(dx) / std::max(1.0, static_cast<double>(plot.getWidth()))) * viewSpanSec;
        b.startSample = std::clamp(dragInitStartSample + static_cast<int64_t>(dSec * sr), int64_t(0), b.endSample - 256);
        dragTooltipText = "Start";
    } else if (dragKind == DragKind::NoteResizeRight) {
        const double dSec = (static_cast<double>(dx) / std::max(1.0, static_cast<double>(plot.getWidth()))) * viewSpanSec;
        b.endSample = std::max<int64_t>(b.startSample + 256, dragInitEndSample + static_cast<int64_t>(dSec * sr));
        dragTooltipText = "End";
    } else if (dragKind == DragKind::Transition) {
        b.transitionSmoothPct = std::clamp(dragInitVal + dy * 0.8f, 0.0f, 100.0f);
        dragTooltipText = "Smooth " + juce::String(static_cast<int>(std::round(b.transitionSmoothPct))) + "%";
    }

    syncNotesToAudio();
    repaint();
}

void ToneBlobAudioProcessorEditor::mouseUp(const juce::MouseEvent& e) {
    if (paletteOpen) {
        if (paletteDragged) activeTool = hitTestPalette(e.position);
        else activeTool = ToolMode::Main;
        paletteOpen = false;
        paletteDragged = false;
        hoveredPaletteIndex = -1;
        if (activeTool == ToolMode::Split || activeTool == ToolMode::Pan || activeTool == ToolMode::Zoom) {
            voviousNoteIndex = -1;
            hoveredVoviousHandle = VoviousHandle::None;
        }
        setMouseCursor(getActiveToolCursor());
        repaint();
        return;
    }

    if (dragKind == DragKind::DrawCurve && drawStrokeWorld.size() >= 2) {
        if (auto* src = getPrimaryARASource()) {
            const double sr = std::max(8000.0, src->getSampleRate());
            auto sorted = drawStrokeWorld;
            std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.timeSec < b.timeSec; });
            const double strokeMinT = sorted.front().timeSec;
            const double strokeMaxT = sorted.back().timeSec;

            auto sampleMidiAt = [&](double tSec) -> float {
                if (tSec <= sorted.front().timeSec) return sorted.front().midi;
                if (tSec >= sorted.back().timeSec) return sorted.back().midi;
                for (size_t k = 0; k + 1 < sorted.size(); ++k) {
                    if (tSec >= sorted[k].timeSec && tSec <= sorted[k + 1].timeSec) {
                        const double span = std::max(1e-6, sorted[k + 1].timeSec - sorted[k].timeSec);
                        const float frac = static_cast<float>((tSec - sorted[k].timeSec) / span);
                        return sorted[k].midi + (sorted[k + 1].midi - sorted[k].midi) * frac;
                    }
                }
                return sorted.back().midi;
            };

            bool anyUpdated = false;
            for (auto& note : src->detectedNotes) {
                const double nStart = static_cast<double>(note.startSample) / sr;
                const double nEnd = static_cast<double>(note.endSample) / sr;
                const double nLen = std::max(0.01, nEnd - nStart);
                if (strokeMaxT < nStart || strokeMinT > nEnd) continue;

                const double ovStart = std::max(nStart, strokeMinT);
                const double ovEnd = std::min(nEnd, strokeMaxT);
                if (ovEnd - ovStart < 0.004) continue;

                std::vector<toneblob::CurveNode> kept;
                const int steps = std::clamp(static_cast<int>((ovEnd - ovStart) / 0.018) + 2, 3, 28);
                for (int s = 0; s < steps; ++s) {
                    const double u = static_cast<double>(s) / static_cast<double>(steps - 1);
                    const double ts = ovStart + (ovEnd - ovStart) * u;
                    const float tn = std::clamp(static_cast<float>((ts - nStart) / nLen), 0.0f, 1.0f);
                    const float off = std::clamp(sampleMidiAt(ts) - note.targetMidi, -6.0f, 6.0f);
                    kept.push_back({ tn, off });
                }
                if (kept.size() >= 3) {
                    std::vector<toneblob::CurveNode> sm = kept;
                    for (size_t i = 1; i + 1 < kept.size(); ++i) {
                        sm[i].offset = 0.25f * kept[i - 1].offset + 0.50f * kept[i].offset + 0.25f * kept[i + 1].offset;
                    }
                    kept = std::move(sm);
                }
                note.customCurve = std::move(kept);
                anyUpdated = true;
            }
            if (anyUpdated) syncNotesToAudio();
        }
        drawStrokeWorld.clear();
        drawStroke.clear();
    }

    dragKind = DragKind::None;
    dragNoteIndex = -1;
    activeVoviousHandle = VoviousHandle::None;
    dragInitNotes.clear();
    showDragTooltip = false;
    setMouseCursor(getActiveToolCursor());
    repaint();
}

void ToneBlobAudioProcessorEditor::mouseDoubleClick(const juce::MouseEvent& e) {
    auto* src = getPrimaryARASource();
    if (!src) return;
    const auto plot = getEditorPlotBounds();
    const double sr = std::max(8000.0, src->getSampleRate());
    const auto params = audioProcessor.readPitchParams();

    // In Split (Cut) tool, double-clicking on a vertical cut seam merges adjacent split notes back together!
    if (activeTool == ToolMode::Split && src->detectedNotes.size() >= 2 && plot.contains(e.position)) {
        for (size_t i = 0; i + 1 < src->detectedNotes.size(); ++i) {
            const auto& a = src->detectedNotes[i];
            const auto& b = src->detectedNotes[i + 1];
            const double gapSec = static_cast<double>(b.startSample - a.endSample) / sr;
            if (gapSec > 0.08) continue;
            const float seamX = timeToScreenX(static_cast<double>(a.endSample) / sr, plot);
            const float seamY = 0.5f * (midiToScreenY(a.targetMidi, plot) + midiToScreenY(b.targetMidi, plot));
            if (std::abs(e.position.x - seamX) <= 8.0f && std::abs(e.position.y - seamY) <= 36.0f) {
                pushUndo();
                auto& merged = src->detectedNotes[i];
                merged.endSample = b.endSample;
                merged.origEndSample = std::max(merged.origEndSample, b.origEndSample);
                merged.envPeaks.insert(merged.envPeaks.end(), b.envPeaks.begin(), b.envPeaks.end());
                merged.contour.insert(merged.contour.end(), b.contour.begin(), b.contour.end());
                src->detectedNotes.erase(src->detectedNotes.begin() + static_cast<std::ptrdiff_t>(i + 1));
                selectedNoteIndices.clear();
                selectedNoteIndices.insert(static_cast<int>(i));
                primarySelectedIndex = static_cast<int>(i);
                voviousNoteIndex = -1;
                hoveredVoviousHandle = VoviousHandle::None;
                syncNotesToAudio();
                repaint();
                return;
            }
        }
    }

    int edge = 0;
    const int hitIdx = hitTestNoteAt(e.position, src->detectedNotes, plot, sr, edge);
    if (hitIdx >= 0) {
        pushUndo();
        auto& b = src->detectedNotes[static_cast<size_t>(hitIdx)];
        b.targetMidi = toneblob::OfflinePitchEngine::snapToScale(b.origMidi, params.keyRoot, params.scale);
        selectedNoteIndices.clear();
        selectedNoteIndices.insert(hitIdx);
        primarySelectedIndex = hitIdx;
        syncNotesToAudio();
        auditionNoteAt(hitIdx);
        repaint();
        return;
    }

    // Double-click empty space: toggle standalone vocal-only preview right at clicked position (no host music!)
    if (plot.contains(e.position)) {
        const bool isPreviewPlaying = src->auditionActiveFlag.load(std::memory_order_relaxed)
            && src->auditionMode.load(std::memory_order_relaxed) == 2;
        if (isPreviewPlaying) {
            src->stopAudition();
        } else {
            const double clickSec = std::max(0.0, screenXToTime(e.position.x, plot));
            const int64_t startSamp = static_cast<int64_t>(clickSec * sr);
            int64_t endSamp = static_cast<int64_t>(src->getSampleLength());
            if (!src->detectedNotes.empty()) {
                endSamp = std::max(endSamp, src->detectedNotes.back().endSample);
            }
            if (startSamp < endSamp - 64) {
                src->triggerPhrasePreview(startSamp, endSamp);
            } else if (!src->detectedNotes.empty()) {
                src->triggerPhrasePreview(src->detectedNotes.front().startSample, endSamp);
            }
        }
        repaint();
    }
}

void ToneBlobAudioProcessorEditor::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) {
    if (e.mods.isCommandDown() || e.mods.isCtrlDown()) {
        if (e.mods.isAltDown()) {
            const float mid = 0.5f * (viewMinMidi + viewMaxMidi);
            const float halfSpan = std::clamp((viewMaxMidi - viewMinMidi) * 0.5f * (wheel.deltaY > 0.0f ? 0.85f : 1.18f), 4.5f, 30.0f);
            viewMinMidi = std::max(kMinMidiLimit, mid - halfSpan);
            viewMaxMidi = std::min(kMaxMidiLimit, mid + halfSpan);
        } else {
            viewSpanSec = std::clamp(viewSpanSec * (wheel.deltaY > 0.0f ? 0.80 : 1.25), 1.2, 120.0);
        }
    } else if (e.mods.isShiftDown() || std::abs(wheel.deltaX) > std::abs(wheel.deltaY)) {
        const float d = std::abs(wheel.deltaX) > std::abs(wheel.deltaY) ? -wheel.deltaX : -wheel.deltaY;
        viewStartSec += d * viewSpanSec * 0.45;
    } else {
        const float vSpan = viewMaxMidi - viewMinMidi;
        const float shift = wheel.deltaY * 4.5f;
        viewMinMidi = std::clamp(viewMinMidi + shift, kMinMidiLimit, kMaxMidiLimit - vSpan);
        viewMaxMidi = viewMinMidi + vSpan;
    }
    updateScrollBars();
    repaint();
}

bool ToneBlobAudioProcessorEditor::keyPressed(const juce::KeyPress& key) {
    if (key.getModifiers().isCommandDown() || key.getModifiers().isCtrlDown()) {
        if (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z') {
            if (key.getModifiers().isShiftDown()) redo(); else undo();
            return true;
        }
        if (key.getKeyCode() == 'Y' || key.getKeyCode() == 'y') { redo(); return true; }
        if (key.getKeyCode() == 'A' || key.getKeyCode() == 'a') {
            if (auto* src = getPrimaryARASource()) {
                selectedNoteIndices.clear();
                for (int i = 0; i < static_cast<int>(src->detectedNotes.size()); ++i) selectedNoteIndices.insert(i);
                primarySelectedIndex = src->detectedNotes.empty() ? -1 : 0;
                repaint();
            }
            return true;
        }
    }
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey) {
        if (auto* src = getPrimaryARASource()) {
            if (!selectedNoteIndices.empty()) {
                pushUndo();
                for (int idx : selectedNoteIndices) {
                    if (idx >= 0 && static_cast<size_t>(idx) < src->detectedNotes.size()) {
                        src->detectedNotes[static_cast<size_t>(idx)].customCurve.clear();
                    }
                }
                syncNotesToAudio();
                repaint();
                return true;
            }
        }
    }
    const char c = static_cast<char>(key.getTextCharacter());
    if (c == '1') activeTool = ToolMode::Main;
    else if (c == '2') activeTool = ToolMode::Pitch;
    else if (c == '3') activeTool = ToolMode::Formant;
    else if (c == '4') activeTool = ToolMode::Amplitude;
    else if (c == '5') activeTool = ToolMode::Timing;
    else if (c == '6') activeTool = ToolMode::Split;
    else if (c == '7' || c == 'l' || c == 'L') activeTool = ToolMode::Draw;
    else if (c == 'm' || c == 'M') activeTool = ToolMode::Modulation;
    else if (c == 'd' || c == 'D') activeTool = ToolMode::Drift;
    else if (c == 's' || c == 'S') activeTool = ToolMode::Sibilant;
    else if (c == 'a' || c == 'A') activeTool = ToolMode::Attack;
    else if (c == 'f' || c == 'F') activeTool = ToolMode::Fade;
    else if (c == 'h' || c == 'H') activeTool = ToolMode::Pan;
    else if (c == 'z' || c == 'Z') activeTool = ToolMode::Zoom;
    else return false;
    if (activeTool == ToolMode::Split || activeTool == ToolMode::Pan || activeTool == ToolMode::Zoom) {
        voviousNoteIndex = -1;
        hoveredVoviousHandle = VoviousHandle::None;
    }
    setMouseCursor(getActiveToolCursor());
    repaint();
    return true;
}
