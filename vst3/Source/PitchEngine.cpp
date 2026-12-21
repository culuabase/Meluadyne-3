#include "PitchEngine.h"

namespace toneblob {

namespace {
constexpr float kPi = 3.14159265358979323846f;

const std::vector<int>& getIntervals(ScaleType scale) {
    static const std::vector<int> kChromatic {0,1,2,3,4,5,6,7,8,9,10,11};
    static const std::vector<int> kMajor     {0,2,4,5,7,9,11};
    static const std::vector<int> kMinor     {0,2,3,5,7,8,10};
    static const std::vector<int> kPentMaj   {0,2,4,7,9};
    static const std::vector<int> kPentMin   {0,3,5,7,10};
    static const std::vector<int> kHarmMin   {0,2,3,5,7,8,11};
    static const std::vector<int> kDorian    {0,2,3,5,7,9,10};
    switch (scale) {
        case ScaleType::Major: return kMajor;
        case ScaleType::Minor: return kMinor;
        case ScaleType::PentatonicMajor: return kPentMaj;
        case ScaleType::PentatonicMinor: return kPentMin;
        case ScaleType::HarmonicMinor: return kHarmMin;
        case ScaleType::Dorian: return kDorian;
        default: return kChromatic;
    }
}

float calcMedianInPlace(std::vector<float>& vals) noexcept {
    if (vals.empty()) return 0.0f;
    const size_t mid = vals.size() / 2;
    std::nth_element(vals.begin(), vals.begin() + static_cast<std::ptrdiff_t>(mid), vals.end());
    float m = vals[mid];
    if (vals.size() % 2 == 0) {
        std::nth_element(vals.begin(), vals.begin() + static_cast<std::ptrdiff_t>(mid - 1), vals.end());
        m = 0.5f * (m + vals[mid - 1]);
    }
    return m;
}
} // namespace

float OfflinePitchEngine::freqToMidi(float hz) noexcept {
    if (hz <= 1.0f) return 0.0f;
    return 69.0f + 12.0f * std::log2(hz / 440.0f);
}

float OfflinePitchEngine::midiToFreq(float midi) noexcept {
    return 440.0f * std::pow(2.0f, (midi - 69.0f) / 12.0f);
}

bool OfflinePitchEngine::isMidiInScale(int midi, int keyRoot, ScaleType scale) noexcept {
    if (scale == ScaleType::Chromatic) return true;
    const int pc = (((midi - keyRoot) % 12) + 12) % 12;
    const auto& iv = getIntervals(scale);
    return std::find(iv.begin(), iv.end(), pc) != iv.end();
}

float OfflinePitchEngine::snapToScale(float midi, int keyRoot, ScaleType scale) {
    const int base = static_cast<int>(std::round(midi));
    if (scale == ScaleType::Chromatic) return static_cast<float>(base);
    int best = base;
    float bestDist = 999.0f;
    for (int d = -6; d <= 6; ++d) {
        const int cand = base + d;
        if (isMidiInScale(cand, keyRoot, scale)) {
            const float dist = std::abs(static_cast<float>(cand) - midi);
            if (dist < bestDist) {
                bestDist = dist;
                best = cand;
            }
        }
    }
    return static_cast<float>(best);
}

float OfflinePitchEngine::evaluateTailVibrato(const NoteBlob& b, float tNorm, double sampleRate) noexcept {
    if (!b.vibEnabled || b.vibDepthCents <= 0.1f) return 0.0f;
    const float onset = std::clamp(b.vibOnsetPct / 100.0f, 0.0f, 0.92f);
    if (tNorm <= onset) return 0.0f;
    const float span = std::max(0.05f, 1.0f - onset);
    const float localT = std::clamp((tNorm - onset) / span, 0.0f, 1.0f);
    const float durSec = std::max(0.12f, static_cast<float>(b.endSample - b.startSample) / static_cast<float>(std::max(8000.0, sampleRate)));
    const float elapsedSec = localT * span * durSec;
    const float nat = std::clamp(b.vibNaturalPct / 100.0f, 0.0f, 1.0f);
    const float fadeFrac = std::clamp(b.vibFadeInPct / 100.0f, 0.08f, 1.0f);
    const float rawIn = std::clamp(localT / fadeFrac, 0.0f, 1.0f);
    const float fadeEnv = 0.5f - 0.5f * std::cos(rawIn * kPi);
    const float rateMod = 1.0f + nat * 0.08f * (localT - 0.3f);
    const float phase = 2.0f * kPi * b.vibRateHz * elapsedSec * rateMod;
    const float tailDrop = (b.vibTailDropCents / 100.0f) * localT * localT;
    return (b.vibDepthCents / 100.0f) * fadeEnv * std::sin(phase) + tailDrop;
}

float OfflinePitchEngine::evaluateCustomCurve(const std::vector<CurveNode>& curve, float tNorm, bool& hit) noexcept {
    hit = false;
    if (curve.size() < 2) return 0.0f;
    if (tNorm < curve.front().t || tNorm > curve.back().t) return 0.0f;
    hit = true;
    for (size_t i = 0; i + 1 < curve.size(); ++i) {
        const auto& a = curve[i];
        const auto& b = curve[i + 1];
        if (tNorm >= a.t && tNorm <= b.t) {
            const float u = (tNorm - a.t) / std::max(1e-5f, b.t - a.t);
            const float s = 0.5f - 0.5f * std::cos(u * kPi);
            return a.offset + (b.offset - a.offset) * s;
        }
    }
    return curve.back().offset;
}

float OfflinePitchEngine::evaluateDisplayedMidi(const NoteBlob& b, float tNorm, double sampleRate,
                                                  const NoteBlob* prevNote, const NoteBlob* nextNote) noexcept {
    const float ct = std::clamp(tNorm, 0.0f, 1.0f);
    const double sr = std::max(8000.0, sampleRate);

    float origDelta = 0.0f;
    float slowDrift = 0.0f;
    if (b.contour.size() >= 2) {
        const float pos = ct * static_cast<float>(b.contour.size() - 1);
        const size_t i0 = static_cast<size_t>(pos);
        const size_t i1 = std::min(b.contour.size() - 1, i0 + 1);
        const float frac = pos - static_cast<float>(i0);
        origDelta = b.contour[i0] * (1.0f - frac) + b.contour[i1] * frac;
        const int hw = std::max(2, static_cast<int>(b.contour.size() * 0.22f));
        const int lo = std::max(0, static_cast<int>(i0) - hw);
        const int hi = std::min(static_cast<int>(b.contour.size()) - 1, static_cast<int>(i0) + hw);
        float sum = 0.0f;
        for (int k = lo; k <= hi; ++k) sum += b.contour[static_cast<size_t>(k)];
        slowDrift = sum / static_cast<float>(hi - lo + 1);
    }

    float pitchOffset = slowDrift * (b.driftPct / 100.0f) + (origDelta - slowDrift) * (b.modulationPct / 100.0f);
    pitchOffset = std::clamp(pitchOffset, -0.95f, 0.95f);

    bool curveHit = false;
    const float customOff = evaluateCustomCurve(b.customCurve, ct, curveHit);
    if (curveHit) {
        pitchOffset = std::clamp(customOff, -6.0f, 6.0f);
    } else {
        pitchOffset += evaluateTailVibrato(b, ct, sr);
    }

    // Smooth boundary glide only for genuinely connected vocal notes (<= 0.14s gap)
    float glide = 0.0f;
    if (prevNote != nullptr) {
        const double gapSec = static_cast<double>(b.startSample - prevNote->endSample) / sr;
        if (gapSec >= -0.05 && gapSec <= 0.14) {
            const float sm = std::clamp(b.transitionSmoothPct, 0.0f, 100.0f);
            if (sm > 1.0f) {
                const float span = 0.015f + (sm / 100.0f) * 0.16f;
                const float maxDiff = 1.6f + (sm / 100.0f) * 1.9f;
                if (ct < span) {
                    const float ease = 0.5f * (1.0f + std::cos((ct / span) * kPi));
                    const float diff = std::clamp((prevNote->targetMidi - b.targetMidi) * (0.28f + sm * 0.0022f), -maxDiff, maxDiff);
                    glide += diff * ease;
                }
            }
        }
    }
    if (nextNote != nullptr) {
        const double gapSec = static_cast<double>(nextNote->startSample - b.endSample) / sr;
        if (gapSec >= -0.05 && gapSec <= 0.14) {
            const float sm = std::clamp(nextNote->transitionSmoothPct, 0.0f, 100.0f);
            if (sm > 1.0f) {
                const float span = 0.015f + (sm / 100.0f) * 0.16f;
                const float maxDiff = 1.6f + (sm / 100.0f) * 1.9f;
                if (ct > 1.0f - span) {
                    const float ease = 0.5f * (1.0f + std::cos(((1.0f - ct) / span) * kPi));
                    const float diff = std::clamp((nextNote->targetMidi - b.targetMidi) * (0.28f + sm * 0.0022f), -maxDiff, maxDiff);
                    glide += diff * ease;
                }
            }
        }
    }

    return b.targetMidi + pitchOffset + glide;
}

float OfflinePitchEngine::evaluateNoteShiftSemitones(const NoteBlob& b, float tNorm, double sampleRate,
                                                     const NoteBlob* prevNote, const NoteBlob* nextNote) noexcept {
    if (b.isSibilant) return 0.0f;
    const float ct = std::clamp(tNorm, 0.0f, 1.0f);
    float origDelta = 0.0f;
    if (b.contour.size() >= 2) {
        const float pos = ct * static_cast<float>(b.contour.size() - 1);
        const size_t i0 = static_cast<size_t>(pos);
        const size_t i1 = std::min(b.contour.size() - 1, i0 + 1);
        const float frac = pos - static_cast<float>(i0);
        origDelta = b.contour[i0] * (1.0f - frac) + b.contour[i1] * frac;
    }
    const float desiredMidi = evaluateDisplayedMidi(b, ct, sampleRate, prevNote, nextNote);
    return std::clamp(desiredMidi - (b.origMidi + origDelta), -24.0f, 24.0f);
}

void OfflinePitchEngine::stitchConnectedNotes(std::vector<NoteBlob>& blobs, double sampleRate, bool syncOrigBounds) noexcept {
    if (blobs.size() < 2) return;
    const double sr = std::max(8000.0, sampleRate);
    std::sort(blobs.begin(), blobs.end(), [](const NoteBlob& a, const NoteBlob& b) {
        return a.startSample < b.startSample;
    });

    // Bridge overlapping or closely spaced syllables (<= 160ms) so notes sit flush edge-to-edge without micro-gaps!
    constexpr double kBridgeGapSec = 0.16;
    for (size_t i = 0; i + 1 < blobs.size(); ++i) {
        auto& a = blobs[i];
        auto& b = blobs[i + 1];
        if (a.endSample <= a.startSample) a.endSample = a.startSample + 64;
        if (b.endSample <= b.startSample) b.endSample = b.startSample + 64;
        const double gapSec = static_cast<double>(b.startSample - a.endSample) / sr;
        if (gapSec <= kBridgeGapSec) {
            int64_t seam = a.endSample + (b.startSample - a.endSample) / 2;
            seam = std::clamp(seam, a.startSample + 64, std::max(a.startSample + 64, b.endSample - 64));
            a.endSample = seam;
            b.startSample = seam;
            if (syncOrigBounds) {
                a.origEndSample = seam;
                b.origStartSample = seam;
            }
        }
    }
}

void OfflinePitchEngine::evaluateClipCorrectionAt(const std::vector<NoteBlob>& notes, int64_t samplePos, double sampleRate,
                                                  float& outShift, float& outFormant, float& outGain) noexcept {
    outShift = 0.0f;
    outFormant = 0.0f;
    outGain = 0.0f;
    if (notes.empty()) return;

    const double sr = std::max(8000.0, sampleRate);
    constexpr double kPhraseBridgeSec = 0.42;
    constexpr double kSilenceTaperSec = 0.08;

    auto evalEdge = [&](size_t idx, float tNorm, float& s, float& f, float& g) noexcept {
        const auto& blob = notes[idx];
        const auto* prev = idx > 0 ? &notes[idx - 1] : nullptr;
        const auto* next = idx + 1 < notes.size() ? &notes[idx + 1] : nullptr;
        s = evaluateNoteShiftSemitones(blob, tNorm, sr, prev, next);
        f = blob.formantShift;
        float gainDb = blob.gainDb;
        const float durSec = static_cast<float>(std::max<int64_t>(1, blob.endSample - blob.startSample)) / static_cast<float>(sr);
        const float tSec = tNorm * durSec;
        // Apply Attack Speed shaping over first 45ms when user adjusts Attack tool
        if (std::abs(blob.attackPct - 100.0f) >= 6.0f && tSec < 0.045f) {
            const float u = std::clamp(tSec / 0.045f, 0.0f, 1.0f);
            const float env = 1.0f - u;
            gainDb += ((blob.attackPct - 100.0f) / 100.0f) * 6.0f * env * env;
        }
        // Apply Fade / Transition edge shaping when user extends Fade beyond default 20ms
        if (blob.transitionMs > 30.0f) {
            const float fadeSec = std::min(durSec * 0.35f, blob.transitionMs * 0.001f);
            if (fadeSec > 0.004f) {
                if (tSec < fadeSec) {
                    const float u = std::clamp(tSec / fadeSec, 0.0f, 1.0f);
                    gainDb -= (1.0f - u) * 7.5f;
                } else if (durSec - tSec < fadeSec) {
                    const float u = std::clamp((durSec - tSec) / fadeSec, 0.0f, 1.0f);
                    gainDb -= (1.0f - u) * 7.5f;
                }
            }
        }
        g = std::clamp(gainDb, -18.0f, 12.0f);
    };

    // Before first note: gentle fade-in ramp from 0 into first note's onset
    if (samplePos < notes.front().startSample) {
        const double distSec = static_cast<double>(notes.front().startSample - samplePos) / sr;
        if (distSec <= kSilenceTaperSec) {
            float s1, f1, g1;
            evalEdge(0, 0.0f, s1, f1, g1);
            const float w = 0.5f * (1.0f + std::cos(static_cast<float>(distSec / kSilenceTaperSec) * kPi));
            outShift = s1 * w;
            outFormant = f1 * w;
            outGain = g1 * w;
        }
        return;
    }

    for (size_t i = 0; i < notes.size(); ++i) {
        const auto& blob = notes[i];
        if (samplePos >= blob.startSample && samplePos <= blob.endSample) {
            const float span = static_cast<float>(std::max<int64_t>(1, blob.endSample - blob.startSample));
            const float tNorm = std::clamp(static_cast<float>(samplePos - blob.startSample) / span, 0.0f, 1.0f);
            evalEdge(i, tNorm, outShift, outFormant, outGain);
            return;
        }
        if (i + 1 < notes.size() && samplePos > blob.endSample && samplePos < notes[i + 1].startSample) {
            const int64_t gapSamples = std::max<int64_t>(1, notes[i + 1].startSample - blob.endSample);
            const double gapSec = static_cast<double>(gapSamples) / sr;
            if (gapSec <= kPhraseBridgeSec) {
                // Smooth cosine glide across phrase gap — never slams shift/formant/gain back to 0!
                float s0, f0, g0, s1, f1, g1;
                evalEdge(i, 1.0f, s0, f0, g0);
                evalEdge(i + 1, 0.0f, s1, f1, g1);
                const float u = std::clamp(static_cast<float>(samplePos - blob.endSample) / static_cast<float>(gapSamples), 0.0f, 1.0f);
                const float w = 0.5f - 0.5f * std::cos(u * kPi);
                outShift = s0 + (s1 - s0) * w;
                outFormant = f0 + (f1 - f0) * w;
                outGain = g0 + (g1 - g0) * w;
            } else {
                const double distPrev = static_cast<double>(samplePos - blob.endSample) / sr;
                const double distNext = static_cast<double>(notes[i + 1].startSample - samplePos) / sr;
                if (distPrev <= kSilenceTaperSec) {
                    float s0, f0, g0;
                    evalEdge(i, 1.0f, s0, f0, g0);
                    const float w = 0.5f * (1.0f + std::cos(static_cast<float>(distPrev / kSilenceTaperSec) * kPi));
                    outShift = s0 * w; outFormant = f0 * w; outGain = g0 * w;
                } else if (distNext <= kSilenceTaperSec) {
                    float s1, f1, g1;
                    evalEdge(i + 1, 0.0f, s1, f1, g1);
                    const float w = 0.5f * (1.0f + std::cos(static_cast<float>(distNext / kSilenceTaperSec) * kPi));
                    outShift = s1 * w; outFormant = f1 * w; outGain = g1 * w;
                }
            }
            return;
        }
    }

    // After last note: gentle fade-out taper back to 0
    const double tailSec = static_cast<double>(samplePos - notes.back().endSample) / sr;
    if (tailSec >= 0.0 && tailSec <= kSilenceTaperSec) {
        float s0, f0, g0;
        evalEdge(notes.size() - 1, 1.0f, s0, f0, g0);
        const float w = 0.5f * (1.0f + std::cos(static_cast<float>(tailSec / kSilenceTaperSec) * kPi));
        outShift = s0 * w;
        outFormant = f0 * w;
        outGain = g0 * w;
    }
}

float OfflinePitchEngine::detectYinLinear(const float* data, int windowSize, double sampleRate, std::vector<float>& cmndf) {
    const int minLag = std::max(2, static_cast<int>(sampleRate / 1050.0));
    const int maxLag = std::min(windowSize / 2 - 1, static_cast<int>(sampleRate / 72.0));
    if (maxLag <= minLag) return 0.0f;

    float sumSq = 0.0f;
    for (int i = 0; i < windowSize; ++i) sumSq += data[i] * data[i];
    if (std::sqrt(sumSq / static_cast<float>(windowSize)) < 0.0018f) return 0.0f;

    if (static_cast<int>(cmndf.size()) <= maxLag) cmndf.resize(static_cast<size_t>(maxLag + 1), 1.0f);
    cmndf[0] = 1.0f;
    float runningSum = 0.0f;
    const int corrWin = windowSize / 2;
    for (int tau = 1; tau <= maxLag; ++tau) {
        float sum = 0.0f;
        for (int i = 0; i < corrWin; ++i) {
            const float d = data[i] - data[i + tau];
            sum += d * d;
        }
        runningSum += sum;
        cmndf[static_cast<size_t>(tau)] = runningSum > 1e-12f ? (sum * static_cast<float>(tau)) / runningSum : 1.0f;
    }

    // Prefer first clear harmonic valley below 0.16; otherwise pick deepest valley below 0.34 for soft/breathy vocals
    int tauEst = -1;
    for (int tau = minLag; tau <= maxLag; ++tau) {
        if (cmndf[static_cast<size_t>(tau)] < 0.16f) {
            while (tau + 1 <= maxLag && cmndf[static_cast<size_t>(tau + 1)] < cmndf[static_cast<size_t>(tau)]) ++tau;
            tauEst = tau;
            break;
        }
    }
    if (tauEst < 0) {
        float bestVal = 0.34f;
        for (int tau = minLag; tau < maxLag; ++tau) {
            const float v = cmndf[static_cast<size_t>(tau)];
            if (v < bestVal && v <= cmndf[static_cast<size_t>(tau - 1)] && v <= cmndf[static_cast<size_t>(tau + 1)]) {
                bestVal = v;
                tauEst = tau;
            }
        }
    }
    if (tauEst < 0) return 0.0f;

    float refined = static_cast<float>(tauEst);
    if (tauEst > 0 && tauEst < maxLag) {
        const float s0 = cmndf[static_cast<size_t>(tauEst - 1)];
        const float s1 = cmndf[static_cast<size_t>(tauEst)];
        const float s2 = cmndf[static_cast<size_t>(tauEst + 1)];
        const float denom = 2.0f * (2.0f * s1 - s2 - s0);
        if (std::abs(denom) > 1e-6f) refined += std::clamp((s2 - s0) / denom, -0.5f, 0.5f);
    }
    return refined > 0.0f ? static_cast<float>(sampleRate) / refined : 0.0f;
}

std::vector<NoteBlob> OfflinePitchEngine::analyzeOfflineClip(const float* samples, int64_t numSamples, double sampleRate) {
    std::vector<NoteBlob> blobs;
    if (samples == nullptr || numSamples < 2048 || sampleRate < 8000.0) return blobs;

    // Remove DC offset and low mic rumble (< 65 Hz) for cleaner vocal pitch detection
    const float hpR = std::exp(-2.0f * kPi * 65.0f / static_cast<float>(sampleRate));
    std::vector<float> clean(static_cast<size_t>(numSamples));
    float prevIn = samples[0];
    float prevOut = 0.0f;
    for (int64_t i = 0; i < numSamples; ++i) {
        const float x = samples[i];
        const float y = x - prevIn + hpR * prevOut;
        prevIn = x;
        prevOut = y;
        clean[static_cast<size_t>(i)] = y;
    }

    const int hop = std::max(128, static_cast<int>(sampleRate * 0.010));
    const int win = std::min(1536, std::max(1024, static_cast<int>(sampleRate * 0.032)));

    struct Frame {
        int64_t pos = 0;
        float midi = 0.0f;
        float rms = 0.0f;
        float zcr = 0.0f;
    };

    std::vector<Frame> frames;
    frames.reserve(static_cast<size_t>(numSamples / hop + 1));
    std::vector<float> activeRms;
    activeRms.reserve(static_cast<size_t>(numSamples / hop + 1));
    float maxRms = 0.0f;

    for (int64_t pos = 0; pos + win < numSamples; pos += hop) {
        float sumSq = 0.0f;
        int zc = 0;
        float prev = clean[static_cast<size_t>(pos)];
        for (int i = 0; i < win; ++i) {
            const float s = clean[static_cast<size_t>(pos + i)];
            sumSq += s * s;
            if ((s >= 0.0f && prev < 0.0f) || (s < 0.0f && prev >= 0.0f)) zc++;
            prev = s;
        }
        const float rms = std::sqrt(sumSq / static_cast<float>(win));
        if (rms > maxRms) maxRms = rms;
        if (rms > 0.0018f) activeRms.push_back(rms);
        frames.push_back({ pos, 0.0f, rms, static_cast<float>(zc) / static_cast<float>(win) });
    }

    // Sensitive adaptive vocal floor: preserves soft verses, breaths & quiet syllables instead of cutting them out
    float rmsThreshold = std::max(0.0018f, maxRms * 0.022f);
    if (activeRms.size() >= 10) {
        const size_t pIdx = activeRms.size() * 25 / 100;
        std::nth_element(activeRms.begin(), activeRms.begin() + static_cast<std::ptrdiff_t>(pIdx), activeRms.end());
        const float floorEst = activeRms[pIdx];
        rmsThreshold = std::clamp(floorEst * 0.22f, 0.0018f, std::max(0.0018f, maxRms * 0.032f));
    }

    std::vector<float> cmndf(static_cast<size_t>(win / 2 + 2), 1.0f);
    for (auto& f : frames) {
        if (f.rms < rmsThreshold * 0.85f) continue;
        const float hz = detectYinLinear(clean.data() + f.pos, win, sampleRate, cmndf);
        if (hz >= 72.0f && hz <= 1050.0f) {
            const float m = freqToMidi(hz);
            if (m >= 36.0f && m <= 88.0f) f.midi = m;
        }
    }

    // Pass 1: Explicit octave-fold correction over 9-frame window (eliminates +-12st glitches)
    std::vector<float> smoothMidi(frames.size(), 0.0f);
    std::vector<float> nb;
    nb.reserve(9);
    for (size_t i = 0; i < frames.size(); ++i) smoothMidi[i] = frames[i].midi;
    for (size_t i = 0; i < frames.size(); ++i) {
        if (frames[i].midi <= 0.0f) continue;
        nb.clear();
        const int lo = std::max(0, static_cast<int>(i) - 4);
        const int hi = std::min(static_cast<int>(frames.size()) - 1, static_cast<int>(i) + 4);
        for (int k = lo; k <= hi; ++k) {
            const float vm = frames[static_cast<size_t>(k)].midi;
            if (vm > 0.0f) nb.push_back(vm);
        }
        if (nb.size() >= 4) {
            const float med = calcMedianInPlace(nb);
            const float diff = frames[i].midi - med;
            if (diff > 9.0f && std::abs(diff - 12.0f) < 2.2f) smoothMidi[i] = frames[i].midi - 12.0f;
            else if (diff < -9.0f && std::abs(diff + 12.0f) < 2.2f) smoothMidi[i] = frames[i].midi + 12.0f;
            else if (std::abs(diff) > 2.2f) smoothMidi[i] = med;
        }
    }
    for (size_t i = 0; i < frames.size(); ++i) frames[i].midi = smoothMidi[i];

    std::vector<Frame> current;
    int gapCount = 0;

    auto commit = [&]() {
        if (current.size() >= 4) {
            const size_t tStart = std::min(current.size() - 1, static_cast<size_t>(current.size() * 0.14f));
            const size_t tEnd = std::max(tStart + 1, static_cast<size_t>(current.size() * 0.88f));
            std::vector<float> stableMidis;
            stableMidis.reserve(tEnd - tStart);
            float maxSegRms = 0.001f;
            float zcrSum = 0.0f;
            for (size_t i = tStart; i < tEnd; ++i) stableMidis.push_back(current[i].midi);
            for (const auto& f : current) {
                maxSegRms = std::max(maxSegRms, f.rms);
                zcrSum += f.zcr;
            }

            NoteBlob b;
            b.startSample = std::max<int64_t>(0, current.front().pos);
            b.endSample = std::min<int64_t>(numSamples, current.back().pos + win / 2);
            b.origStartSample = b.startSample;
            b.origEndSample = b.endSample;
            b.origMidi = calcMedianInPlace(stableMidis);
            b.targetMidi = b.origMidi;
            b.isSibilant = (zcrSum / static_cast<float>(current.size())) > 0.18f;

            const size_t numPts = std::clamp<size_t>(current.size(), 12, 48);
            std::vector<float> rawContour(numPts, 0.0f);
            b.envPeaks.reserve(numPts);
            for (size_t i = 0; i < numPts; ++i) {
                const size_t idx = (i * (current.size() - 1)) / std::max<size_t>(1, numPts - 1);
                rawContour[i] = std::clamp(current[idx].midi - b.origMidi, -0.85f, 0.85f);
                b.envPeaks.push_back(std::clamp(current[idx].rms / maxSegRms, 0.22f, 1.0f));
            }

            // Three-pass 3-tap smoothing so curve sits organically INSIDE blob without spikes
            b.contour.resize(numPts, 0.0f);
            for (int pass = 0; pass < 3; ++pass) {
                const std::vector<float>& srcVec = (pass == 0) ? rawContour : b.contour;
                std::vector<float> tmp(numPts, 0.0f);
                for (size_t i = 0; i < numPts; ++i) {
                    const float p0 = srcVec[i > 0 ? i - 1 : i];
                    const float p1 = srcVec[i];
                    const float p2 = srcVec[i + 1 < numPts ? i + 1 : i];
                    tmp[i] = 0.24f * p0 + 0.52f * p1 + 0.24f * p2;
                }
                b.contour = std::move(tmp);
            }

            // Ensure contour median sits strictly at 0 relative to origMidi
            std::vector<float> cCopy = b.contour;
            const float cMed = calcMedianInPlace(cCopy);
            for (float& v : b.contour) v = std::clamp(v - cMed, -0.85f, 0.85f);

            // Smooth amplitude envelope as well for clean Melodyne teardrop shape
            std::vector<float> smoothEnv(numPts, 0.5f);
            for (size_t i = 0; i < numPts; ++i) {
                const float e0 = b.envPeaks[i > 0 ? i - 1 : i];
                const float e1 = b.envPeaks[i];
                const float e2 = b.envPeaks[i + 1 < numPts ? i + 1 : i];
                smoothEnv[i] = 0.22f * e0 + 0.56f * e1 + 0.22f * e2;
            }
            b.envPeaks = std::move(smoothEnv);

            blobs.push_back(std::move(b));
        }
        current.clear();
        gapCount = 0;
    };

    std::vector<float> tail;
    tail.reserve(9);
    int jumpConfirm = 0;
    for (const auto& f : frames) {
        if (f.midi > 0.0f && f.rms >= rmsThreshold * 0.85f) {
            if (current.empty()) {
                current.push_back(f);
                gapCount = 0;
                jumpConfirm = 0;
            } else {
                tail.clear();
                const size_t tailCount = std::min<size_t>(9, current.size());
                for (size_t k = current.size() - tailCount; k < current.size(); ++k) tail.push_back(current[k].midi);
                const float recentMed = calcMedianInPlace(tail);
                if (std::abs(f.midi - recentMed) > 0.85f && current.size() >= 6) {
                    if (++jumpConfirm >= 2) {
                        commit();
                        current.push_back(f);
                        jumpConfirm = 0;
                    } else {
                        current.push_back(f);
                    }
                } else {
                    jumpConfirm = 0;
                    current.push_back(f);
                    gapCount = 0;
                }
            }
        } else if (!current.empty()) {
            if (++gapCount > 10) { jumpConfirm = 0; commit(); }
        }
    }
    commit();

    // Fill unvoiced / breathy / sibilant audio regions that have real energy so NO vocal sound gets dropped!
    auto isCovered = [&](int64_t pos) {
        for (const auto& b : blobs) {
            if (pos >= b.startSample - hop && pos <= b.endSample + hop) return true;
        }
        return false;
    };
    auto nearestMidi = [&](int64_t pos) -> float {
        if (blobs.empty()) return 60.0f;
        int64_t bestDist = std::abs(pos - (blobs[0].startSample + blobs[0].endSample) / 2);
        float bestMidi = blobs[0].origMidi;
        for (const auto& b : blobs) {
            const int64_t d = std::abs(pos - (b.startSample + b.endSample) / 2);
            if (d < bestDist) { bestDist = d; bestMidi = b.origMidi; }
        }
        return bestMidi;
    };
    std::vector<Frame> unvoiced;
    auto commitUnvoiced = [&]() {
        if (unvoiced.size() >= 4) {
            float maxSegRms = 0.001f;
            for (const auto& uf : unvoiced) maxSegRms = std::max(maxSegRms, uf.rms);
            NoteBlob b;
            b.startSample = std::max<int64_t>(0, unvoiced.front().pos);
            b.endSample = std::min<int64_t>(numSamples, unvoiced.back().pos + win / 2);
            b.origStartSample = b.startSample;
            b.origEndSample = b.endSample;
            b.origMidi = nearestMidi((b.startSample + b.endSample) / 2);
            b.targetMidi = b.origMidi;
            b.isSibilant = true;
            const size_t numPts = std::clamp<size_t>(unvoiced.size(), 8, 32);
            b.contour.assign(numPts, 0.0f);
            b.envPeaks.reserve(numPts);
            for (size_t i = 0; i < numPts; ++i) {
                const size_t idx = (i * (unvoiced.size() - 1)) / std::max<size_t>(1, numPts - 1);
                b.envPeaks.push_back(std::clamp(unvoiced[idx].rms / maxSegRms, 0.22f, 1.0f));
            }
            blobs.push_back(std::move(b));
        }
        unvoiced.clear();
    };
    const float unvoicedFloor = std::max(0.0018f, rmsThreshold * 0.72f);
    for (const auto& f : frames) {
        if (f.rms >= unvoicedFloor && !isCovered(f.pos + win / 2)) {
            unvoiced.push_back(f);
        } else if (!unvoiced.empty()) {
            commitUnvoiced();
        }
    }
    commitUnvoiced();

    stitchConnectedNotes(blobs, sampleRate, true);
    return blobs;
}

void OfflinePitchEngine::prepare(double sampleRate, int /*maxBlockSize*/) {
    sr = sampleRate > 8000.0 ? sampleRate : 44100.0;
    grainSize = static_cast<int>(std::clamp(sr * 0.028, 512.0, 1536.0));
    grainSize = std::max(512, (grainSize / 4) * 4);
    hopSize = std::max(128, grainSize / 4);
    const int maxAlignShift = std::min(static_cast<int>(sr * 0.004), hopSize);
    fixedCenterLag = grainSize + maxAlignShift + 8;
    fixedDryDelay = fixedCenterLag + grainSize / 2;
    ringSize = std::max(8192, fixedDryDelay + grainSize * 3);

    inputRing.assign(static_cast<size_t>(ringSize), 0.0f);
    outputRing.assign(static_cast<size_t>(ringSize), 0.0f);
    normRing.assign(static_cast<size_t>(ringSize), 0.0f);
    grainWindow.resize(static_cast<size_t>(grainSize));
    for (int i = 0; i < grainSize; ++i) {
        grainWindow[static_cast<size_t>(i)] = 0.5f * (1.0f - std::cos(2.0f * kPi * static_cast<float>(i) / static_cast<float>(grainSize - 1)));
    }
    midiHistory.assign(160, 0.0f);
    cmndfBuffer.assign(static_cast<size_t>(std::max(1024, grainSize * 2)), 1.0f);
    reset();
}

void OfflinePitchEngine::reset() {
    std::fill(inputRing.begin(), inputRing.end(), 0.0f);
    std::fill(outputRing.begin(), outputRing.end(), 0.0f);
    std::fill(normRing.begin(), normRing.end(), 0.0f);
    std::fill(midiHistory.begin(), midiHistory.end(), 0.0f);
    writePos = 0;
    hopCounter = 0;
    smoothedShiftSemitones = 0.0f;
    smoothedGainLin = 1.0f;
    smoothedWetMix = 0.0f;
    lastFormant = 999.0f;
    lastDetectedMidi = 0.0f;
    lastTargetMidi = 0.0f;
    x1 = x2 = y1 = y2 = 0.0f;
    lpState = 0.0f;
}

float OfflinePitchEngine::sampleRingCubic(const float* ring, float index) const noexcept {
    while (index < 0.0f) index += static_cast<float>(ringSize);
    while (index >= static_cast<float>(ringSize)) index -= static_cast<float>(ringSize);
    const int i1 = static_cast<int>(index);
    const float t = index - static_cast<float>(i1);
    const int i0 = (i1 - 1 + ringSize) % ringSize;
    const int i2 = (i1 + 1) % ringSize;
    const int i3 = (i1 + 2) % ringSize;

    const float v0 = ring[static_cast<size_t>(i0)];
    const float v1 = ring[static_cast<size_t>(i1)];
    const float v2 = ring[static_cast<size_t>(i2)];
    const float v3 = ring[static_cast<size_t>(i3)];

    const float c0 = v1;
    const float c1 = 0.5f * (v2 - v0);
    const float c2 = v0 - 2.5f * v1 + 2.0f * v2 - 0.5f * v3;
    const float c3 = 0.5f * (v3 - v0) + 1.5f * (v1 - v2);
    return ((c3 * t + c2) * t + c1) * t + c0;
}

int OfflinePitchEngine::findAlignedGrainOffset(int nominalCenter, int outBase, float pitchRatio, int maxShift) const noexcept {
    const int ovLen = std::min(96, hopSize);
    const float halfG = static_cast<float>(grainSize) * 0.5f;
    int bestOff = 0;
    float bestCorr = -1.0e9f;

    for (int off = -maxShift; off <= maxShift; off += 4) {
        float dot = 0.0f, eA = 0.0f, eB = 0.0f;
        for (int k = 0; k < ovLen; k += 4) {
            const int dst = (outBase + k) % ringSize;
            const float nrm = normRing[static_cast<size_t>(dst)];
            const float prevSample = nrm > 1.0e-4f ? outputRing[static_cast<size_t>(dst)] / nrm : 0.0f;
            const float candSample = sampleRingCubic(
                inputRing.data(),
                static_cast<float>(nominalCenter + off) + (static_cast<float>(k) - halfG) * pitchRatio
            );
            dot += prevSample * candSample;
            eA += prevSample * prevSample;
            eB += candSample * candSample;
        }
        const float denom = std::sqrt(eA * eB);
        const float corr = denom > 1.0e-9f ? dot / denom : 0.0f;
        if (corr > bestCorr) {
            bestCorr = corr;
            bestOff = off;
        }
    }
    return bestOff;
}

float OfflinePitchEngine::detectYin(const float* ring, int wIdx, int windowSize) {
    const int minLag = std::max(2, static_cast<int>(sr / 1000.0));
    const int maxLag = std::min(windowSize / 2 - 1, static_cast<int>(sr / 75.0));
    if (maxLag <= minLag) return 0.0f;
    if (maxLag >= static_cast<int>(cmndfBuffer.size())) return 0.0f;

    float runningSum = 0.0f;
    const int start = (wIdx - windowSize + ringSize) % ringSize;

    float sumSq = 0.0f;
    for (int i = 0; i < windowSize; i += 2) {
        const float s = ring[(start + i) % ringSize];
        sumSq += s * s;
    }
    if (std::sqrt(sumSq / (static_cast<float>(windowSize) * 0.5f)) < 0.01f) return 0.0f;

    cmndfBuffer[0] = 1.0f;
    for (int tau = 1; tau <= maxLag; ++tau) {
        float sum = 0.0f;
        for (int i = 0; i < windowSize - tau; i += 2) {
            const float a = ring[(start + i) % ringSize];
            const float b = ring[(start + i + tau) % ringSize];
            const float d = a - b;
            sum += d * d;
        }
        runningSum += sum;
        cmndfBuffer[static_cast<size_t>(tau)] = runningSum > 1e-12f ? (sum * static_cast<float>(tau)) / runningSum : 1.0f;
    }

    int tauEst = -1;
    for (int tau = minLag; tau <= maxLag; ++tau) {
        if (cmndfBuffer[static_cast<size_t>(tau)] < 0.16f) {
            while (tau + 1 <= maxLag && cmndfBuffer[static_cast<size_t>(tau + 1)] < cmndfBuffer[static_cast<size_t>(tau)]) ++tau;
            tauEst = tau;
            break;
        }
    }
    if (tauEst < 0) return 0.0f;

    float refined = static_cast<float>(tauEst);
    if (tauEst > 0 && tauEst < maxLag) {
        const float s0 = cmndfBuffer[static_cast<size_t>(tauEst - 1)];
        const float s1 = cmndfBuffer[static_cast<size_t>(tauEst)];
        const float s2 = cmndfBuffer[static_cast<size_t>(tauEst + 1)];
        const float denom = 2.0f * (2.0f * s1 - s2 - s0);
        if (std::abs(denom) > 1e-6f) refined += (s2 - s0) / denom;
    }
    return refined > 0.0f ? static_cast<float>(sr) / refined : 0.0f;
}

void OfflinePitchEngine::updateFormantFilter(float formantSemitones) {
    const float amt = std::clamp(formantSemitones / 12.0f, -1.0f, 1.0f);
    const float fc = amt >= 0.0f ? 1150.0f : 950.0f;
    const float w0 = 2.0f * kPi * fc / static_cast<float>(sr);
    const float A = std::pow(10.0f, (amt * 5.5f) / 20.0f);
    const float alpha = std::sin(w0) * 0.70710678f;
    const float cw = std::cos(w0);
    const float sqA = std::sqrt(A);

    const float a0 = (A + 1.0f) - (A - 1.0f) * cw + 2.0f * sqA * alpha;
    b0 = (A * ((A + 1.0f) + (A - 1.0f) * cw + 2.0f * sqA * alpha)) / a0;
    b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cw)) / a0;
    b2 = (A * ((A + 1.0f) + (A - 1.0f) * cw - 2.0f * sqA * alpha)) / a0;
    a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cw)) / a0;
    a2 = ((A + 1.0f) - (A - 1.0f) * cw - 2.0f * sqA * alpha) / a0;
}

float OfflinePitchEngine::processFormantSample(float x) {
    const float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
    x2 = x1; x1 = x;
    y2 = y1; y1 = y;
    return y;
}

void OfflinePitchEngine::process(float* buffer, int numSamples, const PitchParams& params,
                                 bool useOverrideShift, float overrideShiftSemitones,
                                 float overrideFormant, float overrideGainDb) {
    if (buffer == nullptr || numSamples <= 0 || inputRing.empty()) return;

    const float smoothAlpha = std::exp(-static_cast<float>(hopSize) / static_cast<float>(std::max(1.0, sr * params.retuneMs * 0.001)));
    const float targetGainLin = params.bypassed ? 1.0f : std::pow(10.0f, std::clamp(overrideGainDb, -18.0f, 12.0f) / 20.0f);
    const float targetFormant = params.bypassed ? 0.0f : (params.formantShift + overrideFormant);
    const bool needPitch = !params.bypassed && (
        (!useOverrideShift) ||
        (std::abs(overrideShiftSemitones) > 0.01f) ||
        (std::abs(smoothedShiftSemitones) > 0.02f) ||
        (std::abs(targetFormant) > 0.05f)
    );
    const float desiredWet = needPitch ? params.mix : 0.0f;
    const bool fastBypass = !needPitch && smoothedWetMix < 0.001f && std::abs(smoothedShiftSemitones) < 0.02f;

    if (fastBypass) {
        // Output delay-matched dry sample so entering/exiting pitch shifting has ZERO time jump or stutter!
        for (int i = 0; i < numSamples; ++i) {
            const float inDry = buffer[i];
            inputRing[static_cast<size_t>(writePos)] = inDry;
            const float dryDelayed = inputRing[static_cast<size_t>((writePos - fixedDryDelay + ringSize) % ringSize)];
            outputRing[static_cast<size_t>(writePos)] = 0.0f;
            normRing[static_cast<size_t>(writePos)] = 0.0f;
            smoothedGainLin += (targetGainLin - smoothedGainLin) * 0.008f;
            smoothedWetMix = 0.0f;
            smoothedShiftSemitones = 0.0f;
            float out = dryDelayed * smoothedGainLin;
            if (!std::isfinite(out)) out = 0.0f;
            buffer[i] = std::clamp(out, -1.5f, 1.5f);
            writePos = (writePos + 1) % ringSize;
        }
        return;
    }

    for (int i = 0; i < numSamples; ++i) {
        const float inDry = buffer[i];
        inputRing[static_cast<size_t>(writePos)] = inDry;
        const float dryDelayed = inputRing[static_cast<size_t>((writePos - fixedDryDelay + ringSize) % ringSize)];

        if (++hopCounter >= hopSize) {
            hopCounter = 0;
            if (params.bypassed) {
                smoothedShiftSemitones *= 0.7f;
            } else if (useOverrideShift) {
                const float targetShift = std::clamp(overrideShiftSemitones, -24.0f, 24.0f);
                smoothedShiftSemitones = smoothAlpha * smoothedShiftSemitones + (1.0f - smoothAlpha) * targetShift;
            } else {
                const float hz = detectYin(inputRing.data(), writePos, std::min(1536, grainSize * 2));
                if (hz >= 75.0f && hz <= 1050.0f) {
                    const float detected = freqToMidi(hz);
                    const float snapped = snapToScale(detected, params.keyRoot, params.scale);
                    const float rawShift = (snapped - detected) * params.pitchCenter;
                    const float targetShift = rawShift * (0.35f + 0.65f * (1.0f - params.pitchDrift * 0.5f));
                    smoothedShiftSemitones = smoothAlpha * smoothedShiftSemitones + (1.0f - smoothAlpha) * targetShift;
                    lastDetectedMidi = detected;
                    lastTargetMidi = detected + smoothedShiftSemitones;
                } else {
                    smoothedShiftSemitones *= 0.90f;
                }
                midiHistory[static_cast<size_t>(historyPos)] = lastDetectedMidi;
                historyPos = (historyPos + 1) % static_cast<int>(midiHistory.size());
            }

            const float clampedShift = std::clamp(smoothedShiftSemitones, -24.0f, 24.0f);
            const float pitchRatio = std::pow(2.0f, clampedShift / 12.0f);
            const int maxAlignShift = std::min(static_cast<int>(sr * 0.004), hopSize);
            // Constant fixedCenterLag ensures wet grains stay sample-locked to dryDelayed at every pitchRatio!
            const int nominalCenter = (writePos - fixedCenterLag + ringSize) % ringSize;
            const int outBase = writePos;
            const int alignedOff = (std::abs(clampedShift) >= 0.08f)
                ? findAlignedGrainOffset(nominalCenter, outBase, pitchRatio, maxAlignShift)
                : 0;
            const int srcCenter = (nominalCenter + alignedOff + ringSize) % ringSize;
            const float maxSafeAhead = static_cast<float>(std::max(0, fixedCenterLag - alignedOff - 8));
            const float halfG = static_cast<float>(grainSize) * 0.5f;

            for (int g = 0; g < grainSize; ++g) {
                const float srcOff = std::min((static_cast<float>(g) - halfG) * pitchRatio, maxSafeAhead);
                const float sample = sampleRingCubic(inputRing.data(), static_cast<float>(srcCenter) + srcOff);
                const float w = grainWindow[static_cast<size_t>(g)];
                const int dst = (outBase + g) % ringSize;
                outputRing[static_cast<size_t>(dst)] += sample * w;
                normRing[static_cast<size_t>(dst)] += w;
            }
        }

        const int readPos = writePos;
        const float nrm = normRing[static_cast<size_t>(readPos)];
        float wet = nrm > 0.35f ? outputRing[static_cast<size_t>(readPos)] / nrm : dryDelayed;
        outputRing[static_cast<size_t>(readPos)] = 0.0f;
        normRing[static_cast<size_t>(readPos)] = 0.0f;

        const float autoComp = smoothedShiftSemitones < -4.0f
            ? std::clamp((-smoothedShiftSemitones - 4.0f) * 0.35f, 0.0f, 4.5f)
            : 0.0f;
        const float totalFormant = targetFormant + autoComp;
        if (std::abs(totalFormant) > 0.05f) {
            if (std::abs(totalFormant - lastFormant) > 0.05f) {
                updateFormantFilter(totalFormant);
                lastFormant = totalFormant;
            }
            wet = processFormantSample(wet);
        }

        // Smooth anti-aliasing blend for extreme downward/upward pitch shifts
        const float lpMix = std::clamp((std::abs(smoothedShiftSemitones) - 4.0f) / 4.0f, 0.0f, 1.0f);
        if (lpMix > 0.001f) {
            lpState = lpState + 0.72f * (wet - lpState);
            wet = wet * (1.0f - lpMix) + lpState * lpMix;
        } else {
            lpState = wet;
        }

        smoothedGainLin += (targetGainLin - smoothedGainLin) * 0.008f;
        smoothedWetMix += (desiredWet - smoothedWetMix) * 0.008f;

        float out = (dryDelayed * (1.0f - smoothedWetMix) + wet * smoothedWetMix) * smoothedGainLin;
        if (!std::isfinite(out)) out = 0.0f;
        buffer[i] = std::clamp(out, -1.5f, 1.5f);
        writePos = (writePos + 1) % ringSize;
    }
}

} // namespace toneblob
