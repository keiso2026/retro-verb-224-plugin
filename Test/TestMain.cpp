// Headless DSP sanity test for Retro Verb 224.
// Renders an impulse through the processor at 48 kHz and checks:
//  - Small Hall: -60 dB tail time follows Decay (0.5 s vs 2.0 s).
//  - Programs differ: Room and Large Hall renders of the same impulse
//    are measurably different from Small Hall (tank tuning switches).
//  - Chorus: Chorus 80 render differs measurably from Chorus 0
//    (modulation present); Chorus 0 render is finite and stable.
//  - All renders finite and bounded; stereo decorrelated; bypass is
//    dry-only with no tail.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
constexpr double sampleRate = 48000.0;
constexpr int impulseSample = 5120; // block 10

void setParam (RetroVerb224AudioProcessor& proc, const char* id, float plainValue)
{
    if (auto* param = proc.getValueTreeState().getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

struct RenderResult
{
    std::vector<float> left, right;
    double peak = 0.0;
    bool finite = true;
    double diffRms = 0.0, outRms = 0.0;

    double tailMinus60dB() const
    {
        const int win = 1200; // 25 ms
        std::vector<double> wins;
        for (int s = impulseSample; s + win <= (int) left.size(); s += win)
        {
            double sum = 0.0;
            for (int i = s; i < s + win; ++i)
                sum += 0.5 * ((double) left[(size_t) i] * left[(size_t) i]
                            + (double) right[(size_t) i] * right[(size_t) i]);
            wins.push_back (std::sqrt (sum / win));
        }
        double peakRms = 0.0; int peakIdx = 0;
        for (int i = 0; i < (int) wins.size(); ++i)
            if (wins[(size_t) i] > peakRms) { peakRms = wins[(size_t) i]; peakIdx = i; }
        const double thr = peakRms * 0.001;
        for (int i = peakIdx + 1; i < (int) wins.size(); ++i)
            if (wins[(size_t) i] < thr) return (i - peakIdx) * 0.025;
        return -1.0;
    }
};

// RMS of (a - b) over both channels, relative measure for render pairs.
double pairDiffRms (const RenderResult& a, const RenderResult& b)
{
    const size_t n = std::min (a.left.size(), b.left.size());
    if (n == 0) return 0.0;
    double sum = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        const double dl = (double) a.left[i] - b.left[i];
        const double dr = (double) a.right[i] - b.right[i];
        sum += 0.5 * (dl * dl + dr * dr);
    }
    return std::sqrt (sum / (double) n);
}

RenderResult renderImpulse (int program, float decaySeconds, float chorusPercent, bool bypass, double seconds)
{
    RetroVerb224AudioProcessor proc;
    proc.prepareToPlay (sampleRate, 512);
    setParam (proc, RetroVerb224AudioProcessor::mixParameterID, 100.0f);
    setParam (proc, RetroVerb224AudioProcessor::preDelayParameterID, 0.0f);
    setParam (proc, RetroVerb224AudioProcessor::programParameterID, (float) program);
    setParam (proc, RetroVerb224AudioProcessor::decayParameterID, decaySeconds);
    setParam (proc, RetroVerb224AudioProcessor::chorusParameterID, chorusPercent);
    if (bypass)
        setParam (proc, RetroVerb224AudioProcessor::bypassParameterID, 1.0f);

    const int blockSize = 512;
    const int numBlocks = (int) (seconds * sampleRate / blockSize);
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    RenderResult result;
    result.left.reserve ((size_t) numBlocks * blockSize);
    result.right.reserve ((size_t) numBlocks * blockSize);
    double diffSum = 0.0, outSum = 0.0;
    long long total = 0;
    bool impulseDone = false;
    for (int b = 0; b < numBlocks; ++b)
    {
        buffer.clear();
        if (! impulseDone && b >= 10)
        {
            buffer.setSample (0, 0, 1.0f);
            buffer.setSample (1, 0, 1.0f);
            impulseDone = true;
        }
        proc.processBlock (buffer, midi);
        for (int n = 0; n < blockSize; ++n)
        {
            const float l = buffer.getSample (0, n);
            const float r = buffer.getSample (1, n);
            if (! std::isfinite (l) || ! std::isfinite (r)) result.finite = false;
            result.peak = std::max (result.peak, (double) std::max (std::abs (l), std::abs (r)));
            result.left.push_back (l);
            result.right.push_back (r);
            diffSum += (double) (l - r) * (l - r);
            outSum += 0.5 * ((double) l * l + (double) r * r);
            ++total;
        }
    }
    result.diffRms = std::sqrt (diffSum / (double) std::max<long long> (1, total));
    result.outRms  = std::sqrt (outSum  / (double) std::max<long long> (1, total));
    proc.releaseResources();
    return result;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    int failures = 0;
    auto check = [&failures] (bool ok, const char* what)
    {
        std::printf ("%s: %s\n", ok ? "PASS" : "FAIL", what);
        if (! ok) ++failures;
    };

    // --- Small Hall: tail follows Decay ---
    auto short_ = renderImpulse (Verb224Reverb::SmallHall, 0.5f, 0.0f, false, 4.0);
    auto long_  = renderImpulse (Verb224Reverb::SmallHall, 2.0f, 0.0f, false, 8.0);
    const double shortTail = short_.tailMinus60dB();
    const double longTail  = long_.tailMinus60dB();
    std::printf ("SmallHall 0.5s: peak=%.3f tail-60dB=%.2fs finite=%d\n", short_.peak, shortTail, (int) short_.finite);
    std::printf ("SmallHall 2.0s: peak=%.3f tail-60dB=%.2fs diff/out=%.2f finite=%d\n",
                 long_.peak, longTail,
                 long_.outRms > 0.0 ? long_.diffRms / long_.outRms : 0.0, (int) long_.finite);
    check (short_.finite && long_.finite, "Small Hall renders finite (no NaN/inf)");
    check (short_.peak > 0.01 && short_.peak < 4.0 && long_.peak > 0.01 && long_.peak < 4.0,
           "Small Hall peaks audible and bounded");
    check (shortTail > 0.1 && shortTail < 1.8, "Decay 0.5 tail roughly 0.5 s");
    check (longTail > 1.0 && longTail < 4.5, "Decay 2.0 tail roughly 2 s");
    check (shortTail < longTail, "tail length follows Decay");
    check (long_.outRms > 0.0 && long_.diffRms > 0.5 * long_.outRms,
           "stereo output decorrelated (diff RMS > 0.5 x output RMS)");

    // --- Programs differ (same Decay 2.0, Chorus 0) ---
    auto room = renderImpulse (Verb224Reverb::Room, 2.0f, 0.0f, false, 6.0);
    auto large = renderImpulse (Verb224Reverb::LargeHall, 2.0f, 0.0f, false, 6.0);
    auto plate = renderImpulse (Verb224Reverb::VocalPlate, 2.0f, 0.0f, false, 6.0);
    auto base6 = renderImpulse (Verb224Reverb::SmallHall, 2.0f, 0.0f, false, 6.0);
    const double dRoom = pairDiffRms (base6, room);
    const double dLarge = pairDiffRms (base6, large);
    const double dPlate = pairDiffRms (base6, plate);
    std::printf ("Program diff vs SmallHall: Room=%.5f LargeHall=%.5f VocalPlate=%.5f (base outRms=%.5f)\n",
                 dRoom, dLarge, dPlate, base6.outRms);
    check (room.finite && large.finite && plate.finite, "all program renders finite");
    check (room.peak > 0.01 && large.peak > 0.01 && plate.peak > 0.01, "all programs audible");
    check (dRoom > 0.3 * base6.outRms, "Room render differs from Small Hall (diff > 0.3 x out RMS)");
    check (dLarge > 0.3 * base6.outRms, "Large Hall render differs from Small Hall (diff > 0.3 x out RMS)");
    check (dPlate > 0.3 * base6.outRms, "Vocal Plate render differs from Small Hall (diff > 0.3 x out RMS)");

    // --- Chorus: 80 vs 0 must differ (modulation present) ---
    auto chorusOn = renderImpulse (Verb224Reverb::SmallHall, 2.0f, 80.0f, false, 6.0);
    const double dChorus = pairDiffRms (base6, chorusOn);
    std::printf ("Chorus diff (80 vs 0): %.5f (base outRms=%.5f) chorusOn peak=%.3f finite=%d\n",
                 dChorus, base6.outRms, chorusOn.peak, (int) chorusOn.finite);
    check (chorusOn.finite && chorusOn.peak > 0.01 && chorusOn.peak < 4.0, "Chorus 80 render finite, audible, bounded");
    check (dChorus > 0.2 * base6.outRms, "Chorus 80 differs from Chorus 0 (modulation present, diff > 0.2 x out RMS)");

    // --- Bypass: dry only, no tail ---
    auto bypassed = renderImpulse (Verb224Reverb::SmallHall, 2.0f, 35.0f, true, 3.0);
    const double byTail = bypassed.tailMinus60dB();
    std::printf ("Bypass: peak=%.3f tail-60dB=%.2fs finite=%d\n", bypassed.peak, byTail, (int) bypassed.finite);
    check (bypassed.finite && bypassed.peak > 0.9 && bypassed.peak < 1.1, "bypass passes the dry impulse at unity");
    check (byTail >= 0.0 && byTail < 0.3, "bypass has no reverb tail");

    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
