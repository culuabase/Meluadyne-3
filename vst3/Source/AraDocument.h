#pragma once
#include <atomic>
#include <memory>
#include <vector>
#include <JuceHeader.h>
#include "PitchEngine.h"

class ToneBlobARAAudioSource : public juce::ARAAudioSource {
public:
    using juce::ARAAudioSource::ARAAudioSource;
    using NotesPtr = std::shared_ptr<const std::vector<toneblob::NoteBlob>>;

    // UI-thread mutable copy (never read directly from audio thread!)
    std::vector<toneblob::NoteBlob> detectedNotes;
    bool isAnalyzed = false;
    bool isAnalyzing = false;
    std::atomic<int64_t> lastPlayheadSample { -1 };
    std::atomic<double> lastHostBpm { 120.0 };
    std::atomic<int> lastTimeSigNum { 4 };
    std::atomic<int> lastTimeSigDen { 4 };

    // Thread-safe immutable snapshot shared with audio thread
    void publishNotesSnapshot() {
        auto next = std::make_shared<std::vector<toneblob::NoteBlob>>(detectedNotes);
        const juce::SpinLock::ScopedLockType sl(snapshotLock);
        notesSnapshot = std::move(next);
    }

    NotesPtr tryGetNotesSnapshot() const noexcept {
        const juce::SpinLock::ScopedTryLockType sl(snapshotLock);
        if (sl.isLocked()) return notesSnapshot;
        return nullptr;
    }

    void analyzeFromHost();
    void writeStateToStream(juce::ARAOutputStream& stream) const;
    bool readStateFromStream(juce::ARAInputStream& stream);

private:
    mutable juce::SpinLock snapshotLock;
    NotesPtr notesSnapshot;
};

class ToneBlobARAAudioModification : public juce::ARAAudioModification {
public:
    using juce::ARAAudioModification::ARAAudioModification;
    std::vector<toneblob::NoteBlob> editedNotes;
    void ensureSyncedWithSource();
};

class ToneBlobARAPlaybackRenderer : public juce::ARAPlaybackRenderer {
public:
    using juce::ARAPlaybackRenderer::ARAPlaybackRenderer;

    void prepareToPlay(double sampleRate,
                       int maximumSamplesPerBlock,
                       int numChannels,
                       juce::AudioProcessor::ProcessingPrecision precision,
                       AlwaysNonRealtime alwaysNonRealtime) override;

    void releaseResources() override;

    bool processBlock(juce::AudioBuffer<float>& buffer,
                      juce::AudioProcessor::Realtime realtime,
                      const juce::AudioPlayHead::PositionInfo& positionInfo) noexcept override;

    void setGlobalParams(const toneblob::PitchParams& p) noexcept {
        const juce::SpinLock::ScopedTryLockType sl(paramsLock);
        if (sl.isLocked()) currentParams = p;
    }

    toneblob::OfflinePitchEngine pitchEngine;

private:
    double currentSampleRate = 48000.0;
    juce::SpinLock paramsLock;
    toneblob::PitchParams currentParams;
    juce::AudioBuffer<float> tempRegionBuffer;
    ToneBlobARAAudioSource::NotesPtr cachedNotes;
};

class ToneBlobARADocumentController : public juce::ARADocumentControllerSpecialisation {
public:
    using juce::ARADocumentControllerSpecialisation::ARADocumentControllerSpecialisation;

    juce::ARAPlaybackRenderer* doCreatePlaybackRenderer() noexcept override {
        return new ToneBlobARAPlaybackRenderer(getDocumentController());
    }

    juce::ARAAudioSource* doCreateAudioSource(juce::ARADocument* document,
                                              ARA::ARAAudioSourceHostRef hostRef) noexcept override {
        return new ToneBlobARAAudioSource(document, hostRef);
    }

    juce::ARAAudioModification* doCreateAudioModification(
        juce::ARAAudioSource* audioSource,
        ARA::ARAAudioModificationHostRef hostRef,
        const juce::ARAAudioModification* optionalModificationToClone) noexcept override {
        auto* mod = new ToneBlobARAAudioModification(audioSource, hostRef, optionalModificationToClone);
        if (auto* srcMod = dynamic_cast<const ToneBlobARAAudioModification*>(optionalModificationToClone)) {
            mod->editedNotes = srcMod->editedNotes;
        }
        return mod;
    }

    bool doRestoreObjectsFromStream(juce::ARAInputStream& stream, const juce::ARARestoreObjectsFilter* filter) noexcept override;
    bool doStoreObjectsToStream(juce::ARAOutputStream& stream, const juce::ARAStoreObjectsFilter* filter) noexcept override;
};
