#include "AraDocument.h"

namespace {
constexpr uint32_t kStreamMagic = 0x4D4C4432; // 'MLD2'
constexpr uint32_t kStreamVersion = 1;
} // namespace

void ToneBlobARAAudioSource::analyzeFromHost() {
    if (isAnalyzed || isAnalyzing) return;
    const auto numSamples = getSampleCount();
    const auto sr = getSampleRate();
    if (numSamples <= 0 || sr <= 0.0) return;

    isAnalyzing = true;
    // Limit single analysis pass to first 90 seconds so Cubase stays snappy on huge stems
    const auto samplesToRead = static_cast<int>(std::min<int64_t>(numSamples, static_cast<int64_t>(sr * 90.0)));
    juce::ARAAudioSourceReader reader(this);
    juce::AudioBuffer<float> clipBuf(1, samplesToRead);
    if (reader.read(&clipBuf, 0, samplesToRead, 0, true, false)) {
        detectedNotes = toneblob::OfflinePitchEngine::analyzeOfflineClip(
            clipBuf.getReadPointer(0), samplesToRead, sr);
        isAnalyzed = true;
        publishNotesSnapshot();
    }
    isAnalyzing = false;
}

void ToneBlobARAAudioSource::writeStateToStream(juce::ARAOutputStream& stream) const {
    juce::MemoryBlock mb;
    {
        juce::MemoryOutputStream out(mb, false);
        out.writeInt(static_cast<int>(kStreamMagic));
        out.writeInt(static_cast<int>(kStreamVersion));
        out.writeInt(static_cast<int>(detectedNotes.size()));
        for (const auto& b : detectedNotes) {
            out.writeInt64(b.startSample);
            out.writeInt64(b.endSample);
            out.writeInt64(b.origStartSample);
            out.writeInt64(b.origEndSample);
            out.writeFloat(b.origMidi);
            out.writeFloat(b.targetMidi);
            out.writeFloat(b.driftPct);
            out.writeFloat(b.modulationPct);
            out.writeFloat(b.formantShift);
            out.writeFloat(b.gainDb);
            out.writeFloat(b.transitionSmoothPct);
            out.writeFloat(b.attackPct);
            out.writeFloat(b.transitionMs);
            out.writeBool(b.isSibilant);
            out.writeBool(b.vibEnabled);
            out.writeFloat(b.vibDepthCents);
            out.writeFloat(b.vibOnsetPct);
            out.writeFloat(b.vibRateHz);
            out.writeFloat(b.vibNaturalPct);
            out.writeFloat(b.vibFadeInPct);
            out.writeFloat(b.vibTailDropCents);

            out.writeInt(static_cast<int>(b.customCurve.size()));
            for (const auto& nd : b.customCurve) {
                out.writeFloat(nd.t);
                out.writeFloat(nd.offset);
            }
            out.writeInt(static_cast<int>(b.contour.size()));
            for (float c : b.contour) out.writeFloat(c);
            out.writeInt(static_cast<int>(b.envPeaks.size()));
            for (float e : b.envPeaks) out.writeFloat(e);
        }
    }
    stream.writeInt64(static_cast<int64_t>(mb.getSize()));
    if (mb.getSize() > 0) stream.write(mb.getData(), mb.getSize());
}

bool ToneBlobARAAudioSource::readStateFromStream(juce::ARAInputStream& stream) {
    if (stream.isExhausted()) return false;
    const int64_t byteSize = stream.readInt64();
    if (byteSize <= 0 || byteSize > 64 * 1024 * 1024) return false;
    juce::MemoryBlock mb(static_cast<size_t>(byteSize));
    if (stream.read(mb.getData(), static_cast<int>(byteSize)) != static_cast<int>(byteSize)) return false;

    juce::MemoryInputStream in(mb, false);
    const uint32_t magic = static_cast<uint32_t>(in.readInt());
    const uint32_t ver = static_cast<uint32_t>(in.readInt());
    if (magic != kStreamMagic || ver != kStreamVersion) return false;

    const int count = in.readInt();
    if (count < 0 || count > 20000) return false;
    std::vector<toneblob::NoteBlob> loaded;
    loaded.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        toneblob::NoteBlob b;
        b.startSample = in.readInt64();
        b.endSample = in.readInt64();
        b.origStartSample = in.readInt64();
        b.origEndSample = in.readInt64();
        b.origMidi = in.readFloat();
        b.targetMidi = in.readFloat();
        b.driftPct = in.readFloat();
        b.modulationPct = in.readFloat();
        b.formantShift = in.readFloat();
        b.gainDb = in.readFloat();
        b.transitionSmoothPct = in.readFloat();
        b.attackPct = in.readFloat();
        b.transitionMs = in.readFloat();
        b.isSibilant = in.readBool();
        b.vibEnabled = in.readBool();
        b.vibDepthCents = in.readFloat();
        b.vibOnsetPct = in.readFloat();
        b.vibRateHz = in.readFloat();
        b.vibNaturalPct = in.readFloat();
        b.vibFadeInPct = in.readFloat();
        b.vibTailDropCents = in.readFloat();

        const int cc = std::clamp(in.readInt(), 0, 2000);
        b.customCurve.resize(static_cast<size_t>(cc));
        for (int k = 0; k < cc; ++k) {
            b.customCurve[static_cast<size_t>(k)].t = in.readFloat();
            b.customCurve[static_cast<size_t>(k)].offset = in.readFloat();
        }
        const int cn = std::clamp(in.readInt(), 0, 512);
        b.contour.resize(static_cast<size_t>(cn));
        for (int k = 0; k < cn; ++k) b.contour[static_cast<size_t>(k)] = in.readFloat();
        const int en = std::clamp(in.readInt(), 0, 512);
        b.envPeaks.resize(static_cast<size_t>(en));
        for (int k = 0; k < en; ++k) b.envPeaks[static_cast<size_t>(k)] = in.readFloat();
        loaded.push_back(std::move(b));
    }
    detectedNotes = std::move(loaded);
    isAnalyzed = true;
    publishNotesSnapshot();
    return true;
}

void ToneBlobARAAudioModification::ensureSyncedWithSource() {
    if (!editedNotes.empty()) return;
    if (auto* src = dynamic_cast<ToneBlobARAAudioSource*>(getAudioSource())) {
        if (!src->isAnalyzed) src->analyzeFromHost();
        editedNotes = src->detectedNotes;
    }
}

void ToneBlobARAPlaybackRenderer::prepareToPlay(double sampleRate,
                                                int maximumSamplesPerBlock,
                                                int numChannels,
                                                juce::AudioProcessor::ProcessingPrecision /*precision*/,
                                                AlwaysNonRealtime /*alwaysNonRealtime*/) {
    currentSampleRate = sampleRate > 8000.0 ? sampleRate : 48000.0;
    pitchEngine.prepare(currentSampleRate, maximumSamplesPerBlock);
    tempRegionBuffer.setSize(std::max(1, numChannels), std::max(1024, maximumSamplesPerBlock * 2));
}

void ToneBlobARAPlaybackRenderer::releaseResources() {
    pitchEngine.reset();
    tempRegionBuffer.setSize(0, 0);
    cachedNotes.reset();
}

bool ToneBlobARAPlaybackRenderer::processBlock(juce::AudioBuffer<float>& buffer,
                                               juce::AudioProcessor::Realtime /*realtime*/,
                                               const juce::AudioPlayHead::PositionInfo& positionInfo) noexcept {
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    const auto timeInSamples = positionInfo.getTimeInSamples();
    if (!timeInSamples.hasValue()) return true;
    const int64_t blockStart = *timeInSamples;
    const int64_t blockEnd = blockStart + numSamples;

    toneblob::PitchParams localParams;
    {
        const juce::SpinLock::ScopedTryLockType sl(paramsLock);
        if (sl.isLocked()) localParams = currentParams;
    }

    const auto bpmOpt = positionInfo.getBpm();
    const auto tsOpt = positionInfo.getTimeSignature();

    for (auto* region : getPlaybackRegions()) {
        if (region == nullptr) continue;
        const auto regionRange = region->getSampleRange(currentSampleRate);
        const int64_t regStart = regionRange.getStart();
        const int64_t regEnd = regionRange.getEnd();

        if (regEnd <= blockStart || regStart >= blockEnd) continue;

        auto* mod = region->getAudioModification();
        if (mod == nullptr) continue;
        auto* source = mod->getAudioSource();
        if (source == nullptr) continue;

        const int64_t overlapStart = std::max(blockStart, regStart);
        const int64_t overlapEnd = std::min(blockEnd, regEnd);
        const int count = static_cast<int>(overlapEnd - overlapStart);
        if (count <= 0) continue;

        if (count > tempRegionBuffer.getNumSamples()) continue;

        const int dstOffset = static_cast<int>(overlapStart - blockStart);
        const int64_t srcSamplePos = region->getStartInAudioModificationSamples() + (overlapStart - regStart);

        juce::ARAAudioSourceReader reader(source);
        const int numCh = std::max(1, std::min(buffer.getNumChannels(), tempRegionBuffer.getNumChannels()));
        tempRegionBuffer.clear(0, count);

        if (reader.read(&tempRegionBuffer, 0, count, srcSamplePos, true, numCh > 1)) {
            float noteShift = 0.0f;
            float noteFormant = 0.0f;
            float noteGain = 0.0f;

            if (auto* tbSrc = dynamic_cast<ToneBlobARAAudioSource*>(source)) {
                tbSrc->lastPlayheadSample.store(srcSamplePos, std::memory_order_relaxed);
                if (bpmOpt.hasValue() && *bpmOpt > 20.0) {
                    tbSrc->lastHostBpm.store(*bpmOpt, std::memory_order_relaxed);
                }
                if (tsOpt.hasValue()) {
                    tbSrc->lastTimeSigNum.store(tsOpt->numerator, std::memory_order_relaxed);
                    tbSrc->lastTimeSigDen.store(tsOpt->denominator, std::memory_order_relaxed);
                }
                if (auto fresh = tbSrc->tryGetNotesSnapshot()) {
                    cachedNotes = std::move(fresh);
                }
                if (cachedNotes != nullptr && !localParams.bypassed) {
                    const auto& notes = *cachedNotes;
                    const int64_t midSample = srcSamplePos + count / 2;
                    for (size_t ni = 0; ni < notes.size(); ++ni) {
                        const auto& blob = notes[ni];
                        if (midSample >= blob.startSample && midSample <= blob.endSample) {
                            const float span = static_cast<float>(std::max<int64_t>(1, blob.endSample - blob.startSample));
                            const float tNorm = std::clamp(static_cast<float>(midSample - blob.startSample) / span, 0.0f, 1.0f);
                            const auto* prev = ni > 0 ? &notes[ni - 1] : nullptr;
                            const auto* next = ni + 1 < notes.size() ? &notes[ni + 1] : nullptr;
                            noteShift = toneblob::OfflinePitchEngine::evaluateNoteShiftSemitones(blob, tNorm, currentSampleRate, prev, next);
                            noteFormant = blob.formantShift;
                            noteGain = blob.gainDb;
                            break;
                        }
                    }
                }
            }

            // Always use override shift in ARA mode so gaps/breaths stay pristine dry audio!
            pitchEngine.process(tempRegionBuffer.getWritePointer(0), count, localParams,
                                true, noteShift, noteFormant, noteGain);

            for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
                const int srcCh = (ch == 0 || numCh == 1) ? 0 : 0; // mono pitch-processed signal
                buffer.addFrom(ch, dstOffset, tempRegionBuffer, srcCh, 0, count);
            }
        }
    }

    return true;
}

bool ToneBlobARADocumentController::doRestoreObjectsFromStream(juce::ARAInputStream& stream,
                                                               const juce::ARARestoreObjectsFilter* /*filter*/) noexcept {
    if (auto* doc = getDocument()) {
        for (auto* src : doc->getAudioSources()) {
            if (auto* tbSrc = dynamic_cast<ToneBlobARAAudioSource*>(src)) {
                tbSrc->readStateFromStream(stream);
            }
        }
    }
    return true;
}

bool ToneBlobARADocumentController::doStoreObjectsToStream(juce::ARAOutputStream& stream,
                                                           const juce::ARAStoreObjectsFilter* /*filter*/) noexcept {
    if (auto* doc = getDocument()) {
        for (auto* src : doc->getAudioSources()) {
            if (auto* tbSrc = dynamic_cast<ToneBlobARAAudioSource*>(src)) {
                tbSrc->writeStateToStream(stream);
            }
        }
    }
    return true;
}
