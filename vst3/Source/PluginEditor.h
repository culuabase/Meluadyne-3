#pragma once
#include <JuceHeader.h>
#include <set>
#include <vector>
#include "PluginProcessor.h"

class MelodyneLookAndFeel : public juce::LookAndFeel_V4 {
public:
    bool darkMode = false;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    juce::Font getComboBoxFont(juce::ComboBox&) override {
        return juce::Font(11.5f, juce::Font::plain);
    }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted,
                           bool isTicked, bool hasSubMenu,
                           const juce::String& text, const juce::String& shortcutKeyText,
                           const juce::Drawable* icon, const juce::Colour* textColour) override;

    void drawScrollbar(juce::Graphics& g, juce::ScrollBar& scrollbar,
                       int x, int y, int width, int height,
                       bool isScrollbarVertical, int thumbStartPosition, int thumbSize,
                       bool isMouseOver, bool isMouseDown) override;
};

class ToneBlobAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     public juce::AudioProcessorEditorARAExtension,
                                     private juce::Timer,
                                     private juce::ScrollBar::Listener {
public:
    enum class ToolMode : int {
        Main = 0,
        Pitch,
        Formant,
        Amplitude,
        Timing,
        Split,
        Draw,
        Modulation,
        Drift,
        Sibilant,
        Attack,
        Fade,
        Pan,
        Zoom
    };

    explicit ToneBlobAudioProcessorEditor(ToneBlobAudioProcessor&);
    ~ToneBlobAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;

private:
    enum class VoviousHandle : int {
        None = 0,
        DriftTopL,
        GainTopC,
        FormantTopR,
        TrimL,
        TrimR,
        SmoothBotL,
        ModBotC,
        FadeBotR,
        BtnAudition,
        BtnReset
    };

    void timerCallback() override;
    void scrollBarMoved(juce::ScrollBar*, double newRangeStart) override;
    void applyTheme();
    void rebuildToolCursors();
    juce::MouseCursor getActiveToolCursor() const;
    void updateScrollBars() noexcept;
    void fitViewToClip() noexcept;
    void pushUndo();
    void undo();
    void redo();
    void syncNotesToAudio();
    void openMenuPopup(int menuIndex);
    void openPitchMacroPopup();
    void openTimeMacroPopup();
    void openLevelMacroPopup();
    void openVibratoPopup();
    void drawToolIcon(juce::Graphics& g, ToolMode t, juce::Rectangle<float> r, juce::Colour col,
                      float strokeBoost = 0.0f) const;
    void drawOrganicBlobPath(juce::Path& path, float x, float width, float cy, float maxHalfH,
                             const std::vector<float>& peaks, float gainScale,
                             bool flatLeft, bool flatRight) const;
    void getTransitionArcGeometry(const toneblob::NoteBlob& a, const toneblob::NoteBlob& b,
                                  double sr, const juce::Rectangle<float>& plot,
                                  float& ax, float& ay, float& bx, float& by,
                                  float& c1x, float& c2x) const noexcept;
    juce::Rectangle<float> getVoviousOverlayRect(const toneblob::NoteBlob& b, double sr,
                                                 const juce::Rectangle<float>& plot) const noexcept;
    VoviousHandle hitTestVoviousHandle(juce::Point<float> pt, const toneblob::NoteBlob& b, double sr,
                                       const juce::Rectangle<float>& plot, bool& outInsideZone) const noexcept;
    void paintVoviousOverlay(juce::Graphics& g, const toneblob::NoteBlob& b, double sr,
                             const juce::Rectangle<float>& plot) const;
    void paintFloatingPalette(juce::Graphics& g) const;
    ToolMode hitTestPalette(juce::Point<float> pt) const noexcept;
    int hitTestPaletteIndex(juce::Point<float> pt) const noexcept;
    juce::Rectangle<float> getPaletteBounds() const noexcept;
    juce::Rectangle<float> getToolButtonRect(int index) const noexcept;
    juce::Rectangle<float> getModeToggleRect(int index) const noexcept;
    juce::Rectangle<float> getTrackToggleRect() const noexcept;
    juce::Rectangle<float> getPlayToggleRect() const noexcept;
    juce::Rectangle<float> getMacroBtnRect(int index) const noexcept;
    void auditionNoteAt(int index) const noexcept;
    int hitTestToolStrip(juce::Point<float> pt) const noexcept;
    int hitTestTransitionArc(juce::Point<float> pt, const std::vector<toneblob::NoteBlob>& notes,
                             const juce::Rectangle<float>& plot, double sr) const noexcept;
    int hitTestNoteAt(juce::Point<float> pt, const std::vector<toneblob::NoteBlob>& notes,
                      const juce::Rectangle<float>& plot, double sr, int& outEdge) const noexcept;
    juce::String formatMidiLabel(float midi) const;

    ToneBlobARAAudioSource* getPrimaryARASource() const noexcept;
    juce::Rectangle<float> getEditorPlotBounds() const noexcept;
    float timeToScreenX(double sec, const juce::Rectangle<float>& plot) const noexcept;
    double screenXToTime(float x, const juce::Rectangle<float>& plot) const noexcept;
    float midiToScreenY(float midi, const juce::Rectangle<float>& plot) const noexcept;
    float screenYToMidi(float y, const juce::Rectangle<float>& plot) const noexcept;

    ToneBlobAudioProcessor& audioProcessor;
    MelodyneLookAndFeel lnf;

    juce::ComboBox keyBox, scaleBox;
    juce::TextButton undoBtn { "<" }, redoBtn { ">" }, zoomOutBtn { "-" }, zoomInBtn { "+" }, fitBtn { "Fit" };
    juce::TextButton menuBtns[5];
    juce::ScrollBar hScrollBar { false };
    juce::ScrollBar vScrollBar { true };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt, scaleAtt;

    ToolMode activeTool = ToolMode::Pitch;
    juce::MouseCursor toolCursors[14];
    bool toolCursorsReady = false;
    bool showTrackRail = true;
    bool darkMode = false;
    bool isBypassed = false;
    bool snapToScale = true;
    bool isCompactWidth = false;

    std::set<int> selectedNoteIndices;
    int primarySelectedIndex = -1;
    int hoveredNoteIndex = -1;
    int voviousNoteIndex = -1;
    VoviousHandle hoveredVoviousHandle = VoviousHandle::None;
    VoviousHandle activeVoviousHandle = VoviousHandle::None;
    int hoveredTransitionIndex = -1;
    int hoveredPaletteIndex = -1;
    float hoverSplitX = -1.0f;
    int hoverSplitNote = -1;

    // Right-click hold-drag-release palette
    bool paletteOpen = false;
    bool paletteDragged = false;
    juce::Point<float> paletteOrigin;
    juce::Point<float> paletteDownPos;

    // Cached toolbar geometry computed in resized()
    float modeStripX = 0.0f;
    float toolStripX = 0.0f;
    float readoutX = 0.0f;
    float macroStripX = 0.0f;
    bool showModeStrip = true;
    bool showReadouts = true;

    // Active drag operation
    enum class DragKind {
        None,
        NotePitch,
        NoteMod,
        NoteDrift,
        NoteFormant,
        NoteAmp,
        NoteAttack,
        NoteFade,
        NoteTiming,
        NoteResizeLeft,
        NoteResizeRight,
        Transition,
        DrawCurve,
        Pan,
        Marquee
    };
    DragKind dragKind = DragKind::None;
    int dragNoteIndex = -1;
    float dragStartX = 0.0f;
    float dragStartY = 0.0f;
    float dragCurrX = 0.0f;
    float dragCurrY = 0.0f;
    float dragInitVal = 0.0f;
    int64_t dragInitStartSample = 0;
    int64_t dragInitEndSample = 0;
    double dragInitViewStart = 0.0;
    float dragInitViewMinMidi = 46.0f;
    std::vector<toneblob::NoteBlob> dragInitNotes;
    struct WorldDrawPt {
        double timeSec = 0.0;
        float midi = 60.0f;
    };
    std::vector<WorldDrawPt> drawStrokeWorld;
    std::vector<toneblob::CurveNode> drawStroke;
    juce::String dragTooltipText;
    bool showDragTooltip = false;

    // Viewport state
    double viewStartSec = 0.0;
    double viewSpanSec = 6.5;
    float viewMinMidi = 46.0f;
    float viewMaxMidi = 72.0f;
    bool autoFitted = false;
    bool pendingAnalyze = true;
    int analyzeRetryCountdown = 0;
    ToneBlobARAAudioSource* lastPrimarySource = nullptr;

    // Undo / Redo snapshots
    std::vector<std::vector<toneblob::NoteBlob>> undoStack;
    std::vector<std::vector<toneblob::NoteBlob>> redoStack;

    // Remembered host BPM, audition dedupe & idle repaint guard
    double hostBpm = 120.0;
    float lastAuditionMidi = -999.0f;
    int64_t lastTimerPh = -2;
    int64_t lastTimerPrevPh = -2;
    int lastTimerBpm = -1;
    size_t lastTimerNoteCount = 0;
    bool lastTimerAudition = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ToneBlobAudioProcessorEditor)
};
