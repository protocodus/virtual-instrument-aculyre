#include "AculyreEngine.h"
#include "AculyrePerformer.h"
#include "AculyrePresets.h"
#include "PhysicalRealismUpgrades.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdio>
#include <limits>
#include <memory>
#include <vector>

namespace
{

struct BandMetrics
{
    double rmsTotal { 0.0 };
    double lowHzPower { 0.0 };      // 60 - 220 Hz
    double midHzPower { 0.0 };      // 500 - 1500 Hz
    double high3to10kPower { 0.0 }; // 3000 - 10000 Hz
    double sparkle5to10kPower { 0.0 }; // 5000 - 10000 Hz
    double midChannelPower { 0.0 };
    double sideChannelPower { 0.0 };
    double meanDc { 0.0 };
    double peak { 0.0 };
};

// Exact Goertzel log-spaced band integration over [startFrame, endFrame).
double bandPowerGoertzel(const std::vector<float>& left, const std::vector<float>& right,
                         int startFrame, int endFrame, double sampleRate,
                         double fLow, double fHigh, int bins = 48)
{
    constexpr double pi = 3.14159265358979323846;
    const int n = std::max(1, endFrame - startFrame);
    double sumPower = 0.0;
    for (int b = 0; b < bins; ++b)
    {
        const double t = (b + 0.5) / static_cast<double>(bins);
        const double freq = fLow * std::pow(fHigh / fLow, t);
        if (freq >= 0.48 * sampleRate)
            continue;
        const double omega = 2.0 * pi * freq / sampleRate;
        const double coeff = 2.0 * std::cos(omega);
        double s1 = 0.0, s2 = 0.0;
        for (int i = startFrame; i < endFrame; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos(2.0 * pi * (i - startFrame) / std::max(1, n - 1));
            const double x = 0.5 * (static_cast<double>(left[static_cast<std::size_t>(i)])
                                  + static_cast<double>(right[static_cast<std::size_t>(i)])) * w;
            const double s0 = x + coeff * s1 - s2;
            s2 = s1;
            s1 = s0;
        }
        const double mag2 = (s1 * s1 + s2 * s2 - coeff * s1 * s2) / (static_cast<double>(n) * n);
        sumPower += mag2;
    }
    return sumPower / static_cast<double>(bins);
}

// The whole band's energy, every DFT bin of the window from fLow to fHigh:
// the tie bar's longitudinal modes are lines a few hertz wide, which a few
// dozen log-spaced probes either hit or miss.
double bandEnergyDense(const std::vector<float>& left, const std::vector<float>& right,
                       int frames, double sampleRate, double fLow, double fHigh)
{
    constexpr double pi = 3.14159265358979323846;
    const double seconds = frames / sampleRate;
    double sum = 0.0;
    for (int k = static_cast<int>(std::ceil(fLow * seconds)); k <= static_cast<int>(fHigh * seconds); ++k)
    {
        const double omega = 2.0 * pi * k / frames;
        const double coeff = 2.0 * std::cos(omega);
        double s1 = 0.0, s2 = 0.0;
        for (int i = 0; i < frames; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos(2.0 * pi * i / frames);
            const double x = 0.5 * (static_cast<double>(left[static_cast<std::size_t>(i)])
                                  + static_cast<double>(right[static_cast<std::size_t>(i)])) * w;
            const double s0 = x + coeff * s1 - s2;
            s2 = s1;
            s1 = s0;
        }
        sum += (s1 * s1 + s2 * s2 - coeff * s1 * s2) / (static_cast<double>(frames) * frames);
    }
    return sum;
}

BandMetrics analyzeStereo(const std::vector<float>& left, const std::vector<float>& right,
                          double sampleRate, int analysisFrames)
{
    BandMetrics m {};
    const int frames = static_cast<int>(std::min(left.size(), right.size()));
    if (frames <= 0)
        return m;
    double powerSum = 0.0, dcSum = 0.0, midSum = 0.0, sideSum = 0.0;
    for (int i = 0; i < frames; ++i)
    {
        const double l = left[static_cast<std::size_t>(i)];
        const double r = right[static_cast<std::size_t>(i)];
        m.peak = std::max(m.peak, std::max(std::abs(l), std::abs(r)));
        powerSum += 0.5 * (l * l + r * r);
        dcSum += 0.5 * (l + r);
        const double mid = 0.5 * (l + r);
        const double side = 0.5 * (l - r);
        midSum += mid * mid;
        sideSum += side * side;
    }
    m.rmsTotal = std::sqrt(powerSum / frames);
    m.meanDc = dcSum / frames;
    m.midChannelPower = midSum / frames;
    m.sideChannelPower = sideSum / frames;

    const int win = std::min(frames, analysisFrames);
    m.lowHzPower = bandPowerGoertzel(left, right, 0, win, sampleRate, 60.0, 220.0, 28);
    m.midHzPower = bandPowerGoertzel(left, right, 0, win, sampleRate, 500.0, 1500.0, 28);
    m.high3to10kPower = bandPowerGoertzel(left, right, 0, win, sampleRate, 3000.0, 10000.0, 40);
    m.sparkle5to10kPower = bandPowerGoertzel(left, right, 0, win, sampleRate, 5000.0, 10000.0, 40);
    return m;
}

std::pair<std::vector<float>, std::vector<float>> renderEngineChord(
    const aculyre::InstrumentSpec& spec,
    const aculyre::PhysicalRealismConfig& config,
    const std::vector<int>& notes,
    float velocity,
    aculyre::PlayingControls controls,
    int frames,
    double sampleRate = 48000.0,
    int blockSize = 64)
{
    aculyre::AculyreEngine engine;
    engine.setPhysicalRealism(config);
    engine.prepare(sampleRate);
    engine.setInstrument(spec);
    engine.setControls(controls);
    std::vector<float> dummyL(64), dummyR(64);
    engine.process(dummyL.data(), dummyR.data(), 64); // settle controls while idle
    for (int n : notes)
        engine.noteOn(n, velocity);
    std::vector<float> left(static_cast<std::size_t>(frames)), right(static_cast<std::size_t>(frames));
    for (int pos = 0; pos < frames;)
    {
        const int step = std::min(blockSize, frames - pos);
        engine.process(left.data() + pos, right.data() + pos, step);
        pos += step;
    }
    return { std::move(left), std::move(right) };
}

} // namespace

int main()
{
    int failures = 0;
    const auto check = [&](bool ok, const char* msg)
    {
        if (!ok)
        {
            std::printf("FAIL: %s\n", msg);
            ++failures;
        }
    };

    const auto cfgA = aculyre::PhysicalRealismConfig::baseline();
    const auto cfgB = aculyre::PhysicalRealismConfig::allEnabled();
    const auto cfgC = aculyre::PhysicalRealismConfig { true, false, false, false };
    const auto cfgD = aculyre::PhysicalRealismConfig { false, true, false, false };
    const auto cfgE = aculyre::PhysicalRealismConfig { false, false, true, false };
    const auto cfgF = aculyre::PhysicalRealismConfig { false, false, false, true };

    // 1. Mechanism C: Chadefaux PickRelease + nonlinear tie-bar axial/arch drive
    //    lifts 5-10 kHz sparkle naturally across Finger (ff), Nail, and Plectrum
    //    without DC offset or late energy growth.
    {
        for (aculyre::Technique tech : { aculyre::Technique::Finger,
                                         aculyre::Technique::Nail,
                                         aculyre::Technique::Plectrum })
        {
            auto controls = aculyre::Performer::defaultControls(0);
            controls.technique = tech;
            controls.room = 0.0;
            const std::vector<int> chord { 60, 64, 67, 72 };
            const auto [lA, rA] = renderEngineChord(aculyre::lyreHarpSteel, cfgA, chord, 0.92f, controls, 24000);
            const auto [lC, rC] = renderEngineChord(aculyre::lyreHarpSteel, cfgC, chord, 0.92f, controls, 24000);
            const auto mA = analyzeStereo(lA, rA, 48000.0, 9600);
            const auto mC = analyzeStereo(lC, rC, 48000.0, 9600);
            const double lift5to10kDb = 10.0 * std::log10((mC.sparkle5to10kPower + 1e-30)
                                                        / (mA.sparkle5to10kPower + 1e-30));
            std::printf("Mechanism C (tech=%d): 5-10 kHz lift = %+.2f dB, DC = %+.2e\n",
                        static_cast<int>(tech), lift5to10kDb, mC.meanDc);
            check(lift5to10kDb >= 1.2, "Mechanism C lifts 5-10 kHz harmonic sparkle across techniques");
            check(std::abs(mC.meanDc) < 1.0e-4, "Mechanism C introduces no DC offset");

            // Passivity check: 0.35..0.50 s tail RMS is strictly lower than 0.0..0.15 s attack RMS.
            double early = 0.0, late = 0.0;
            for (int i = 0; i < 7200; ++i)
                early += 0.5 * (double(lC[i]) * lC[i] + double(rC[i]) * rC[i]);
            for (int i = 16800; i < 24000; ++i)
                late += 0.5 * (double(lC[i]) * lC[i] + double(rC[i]) * rC[i]);
            check(late < 0.25 * early, "Mechanism C decays passively without late blowup");

            // The same lift at every rate: the tie bar's pull is a force, and
            // the string's stretch does not depend on how finely it is
            // sampled. At 192 kHz the finger's and the nail's had stood 1.3 dB
            // over 48 kHz's (2026-12-19), the stretch counted once more per
            // decimation step of its ring.
            double lift48 = 0.0;
            for (const double rate : { 48000.0, 96000.0, 192000.0 })
            {
                const int frames = static_cast<int>(0.25 * rate);
                const auto [lAr, rAr] = renderEngineChord(aculyre::lyreHarpSteel, cfgA, chord, 0.92f, controls, frames, rate);
                const auto [lCr, rCr] = renderEngineChord(aculyre::lyreHarpSteel, cfgC, chord, 0.92f, controls, frames, rate);
                const double lift = 10.0 * std::log10(bandEnergyDense(lCr, rCr, frames, rate, 5000.0, 10000.0)
                                                      / bandEnergyDense(lAr, rAr, frames, rate, 5000.0, 10000.0));
                std::printf("Mechanism C (tech=%d) at %.0f Hz: 5-10 kHz lift = %+.2f dB\n",
                            static_cast<int>(tech), rate, lift);
                if (rate == 48000.0)
                    lift48 = lift;
                else
                    check(std::abs(lift - lift48) <= 1.0, "Mechanism C lifts 5-10 kHz alike at 96 and 192 kHz");
            }
        }
    }

    // 2. Mechanism D: 27-string scaled harp soundbox + physical compliance pp slip law.
    {
        aculyre::AculyreEngine harpA, harpD, gutA, gutD;
        harpA.setPhysicalRealism(cfgA); harpA.prepare(48000.0); harpA.setInstrument(aculyre::lyreHarpSteel);
        harpD.setPhysicalRealism(cfgD); harpD.prepare(48000.0); harpD.setInstrument(aculyre::lyreHarpSteel);
        gutA.setPhysicalRealism(cfgA);  gutA.prepare(48000.0);  gutA.setInstrument(aculyre::gutLyre);
        gutD.setPhysicalRealism(cfgD);  gutD.prepare(48000.0);  gutD.setInstrument(aculyre::gutLyre);

        double airFreqA = 0.0, airFreqD = 0.0;
        for (int m = 0; m < harpA.modeCount(); ++m)
            if (harpA.modeReport(m).airShare > 0.35) { airFreqA = harpA.modeReport(m).frequency; break; }
        for (int m = 0; m < harpD.modeCount(); ++m)
            if (harpD.modeReport(m).airShare > 0.35) { airFreqD = harpD.modeReport(m).frequency; break; }
        std::printf("Mechanism D: 27-string harp Helmholtz air mode %.1f Hz -> %.1f Hz\n", airFreqA, airFreqD);
        check(airFreqD > 140.0 && airFreqD < airFreqA - 15.0,
              "Mechanism D physically lowers 27-string harp cavity resonance vs 16-string box");

        // 16-string Gut Lyre soundbox must stay 100% untouched.
        check(gutA.modeCount() == gutD.modeCount(), "Mechanism D keeps 16-string Gut Lyre mode count unchanged");
        bool gutIdenticalModes = (gutA.modeCount() == gutD.modeCount());
        for (int m = 0; m < gutA.modeCount() && gutIdenticalModes; ++m)
        {
            gutIdenticalModes = (gutA.modeReport(m).frequency == gutD.modeReport(m).frequency)
                             && (gutA.modeReport(m).q == gutD.modeReport(m).q);
        }
        check(gutIdenticalModes, "Mechanism D leaves 16-string Gut Lyre body modes bit-identical");

        // Velocity-32 pp treble 6-neighbour spread & treble clarity check on Steel Harp:
        auto controls = aculyre::Performer::defaultControls(0);
        controls.room = 0.0;
        std::array<double, 6> ppDbA {}, ppDbD {};
        double hiSumA = 0.0, hiSumD = 0.0;
        for (int k = 0; k < 6; ++k)
        {
            const int note = aculyre::lyreHarpSteel.strings[static_cast<std::size_t>(18 + k)].midiNote;
            const auto [lA, rA] = renderEngineChord(aculyre::lyreHarpSteel, cfgA, { note }, 32.0f / 127.0f, controls, 14400);
            const auto [lD, rD] = renderEngineChord(aculyre::lyreHarpSteel, cfgD, { note }, 32.0f / 127.0f, controls, 14400);
            const auto mA = analyzeStereo(lA, rA, 48000.0, 9600);
            const auto mD = analyzeStereo(lD, rD, 48000.0, 9600);
            ppDbA[static_cast<std::size_t>(k)] = 20.0 * std::log10(mA.rmsTotal + 1e-30);
            ppDbD[static_cast<std::size_t>(k)] = 20.0 * std::log10(mD.rmsTotal + 1e-30);
            hiSumA += mA.high3to10kPower / std::max(mA.rmsTotal * mA.rmsTotal, 1e-30);
            hiSumD += mD.high3to10kPower / std::max(mD.rmsTotal * mD.rmsTotal, 1e-30);
        }
        const auto maxAdjStep = [](const std::array<double, 6>& v)
        {
            double w = 0.0;
            for (std::size_t i = 0; i + 1 < v.size(); ++i)
                w = std::max(w, std::abs(v[i + 1] - v[i]));
            return w;
        };
        const double spreadA = *std::max_element(ppDbA.begin(), ppDbA.end())
                             - *std::min_element(ppDbA.begin(), ppDbA.end());
        const double spreadD = *std::max_element(ppDbD.begin(), ppDbD.end())
                             - *std::min_element(ppDbD.begin(), ppDbD.end());
        const double ppHighLiftDb = 10.0 * std::log10((hiSumD + 1e-30) / (hiSumA + 1e-30));
        std::printf("Mechanism D (vel 32 treble 6-neighbour): range %.2f -> %.2f dB (max step %.2f -> %.2f dB), 3-10k clarity %+.2f dB\n",
                    spreadA, spreadD, maxAdjStep(ppDbA), maxAdjStep(ppDbD), ppHighLiftDb);
        check(ppHighLiftDb > 1.0, "Mechanism D restores pp velocity-32 treble harmonic clarity");
    }

    // 3. Mechanism E: Engaged sharping-lever UnilateralFretObstacle contact.
    {
        auto controls = aculyre::Performer::defaultControls(0);
        controls.room = 0.0;
        controls.levers = true;

        // Open unlevered strings must be 100% bit-identical to baseline A!
        const std::vector<int> openChord { 55, 60, 64, 67, 72 };
        const auto [openLA, openRA] = renderEngineChord(aculyre::lyreHarpSteel, cfgA, openChord, 1.0f, controls, 12000);
        const auto [openLE, openRE] = renderEngineChord(aculyre::lyreHarpSteel, cfgE, openChord, 1.0f, controls, 12000);
        check(openLA == openLE && openRA == openRE,
              "Mechanism E has exact zero effect (bit-identical) on open unlevered strings");

        // Soft pp levered note clears the lever pin cleanly (bit-identical to A).
        const auto [ppLA, ppRA] = renderEngineChord(aculyre::lyreHarpSteel, cfgA, { 61 }, 0.25f, controls, 9600);
        const auto [ppLE, ppRE] = renderEngineChord(aculyre::lyreHarpSteel, cfgE, { 61 }, 0.25f, controls, 9600);
        check(ppLA == ppLE && ppRA == ppRE,
              "Mechanism E clears the lever pin cleanly at pp velocity without buzz");

        // The regulation the design states: a lever note clears the pin up
        // to velocity 0.83, so mf stays even. E must leave C#4 within
        // 0.1 dB of E off at or below it (it took 1.3 dB at 0.75 and
        // 0.4 dB at 0.60 when the clearance was a guessed share of an
        // ideal wave, 2026-12-19).
        for (const float velocity : { 0.5f, 0.6f, 0.75f, 0.83f })
        {
            const auto [lA, rA] = renderEngineChord(aculyre::lyreHarpSteel, cfgA, { 61 }, velocity, controls, 19200);
            const auto [lE, rE] = renderEngineChord(aculyre::lyreHarpSteel, cfgE, { 61 }, velocity, controls, 19200);
            const double offDb = 20.0 * std::log10(analyzeStereo(lE, rE, 48000.0, 9600).rmsTotal
                                                   / analyzeStereo(lA, rA, 48000.0, 9600).rmsTotal);
            std::printf("Mechanism E C#4 v%.2f: E - off = %+.3f dB\n", velocity, offDb);
            check(std::abs(offDb) <= 0.1, "Mechanism E leaves lever notes at or below velocity 0.83 untouched");
        }

        // The pin is passive: the string's two planes only lose to it, and
        // what it launches into the frame toward the bridge carries no more
        // power than they lost, at every sample of a hard graze.
        {
            using Pin = aculyre::detail::SharpingLeverPinModel;
            constexpr double fs = 48000.0, impedance = 0.35, tension = 70.0, length = 0.30;
            const double waveSpeed = tension / impedance;
            const int period = static_cast<int>(fs / (waveSpeed / (2.0 * length)));
            std::vector<double> wave(static_cast<std::size_t>(period));
            const int pluck = period / 8;
            for (int k = 0; k < period; ++k)
                wave[static_cast<std::size_t>(k)] = k < pluck ? 1.2 : -1.2 * pluck / (period - pluck);
            protocodus::dsp::physics::UnilateralFretObstacle pin;
            Pin::configureForPitch(pin, true, fs, impedance, length, tension);
            Pin::Regulation regulation;
            Pin::armForPluck(pin, regulation, fs, impedance, length, tension, wave.data(), period, 0.0, 1.0);
            check(pin.Enabled(), "a velocity 1.0 pluck arms the pin");
            const double hpG = std::tan(3.14159265358979323846 * Pin::kPinReboundCornerHz / fs);
            double hpState = 0.0, lost = 0.0, launched = 0.0;
            bool lossy = true, passive = true, touched = false;
            for (int n = 0; n < 6 * period; ++n)
            {
                const double decay = std::exp(-n / (8.0 * period));
                const double u = wave[static_cast<std::size_t>(n % period)] * decay;
                // The other plane: the same pluck's wave at 1.7 times the
                // size (normal share 0.25), half a period on, so the planes
                // meet the tilt in and out of phase.
                const double p = 1.7 * wave[static_cast<std::size_t>((n + period / 2) % period)] * decay;
                const double dv = pin.Step(u, Pin::track(regulation, u, pin.LeakCoefficient(), pin.SamplePeriod()));
                touched = touched || dv < 0.0;
                const auto out = Pin::scatter(u, p, dv, hpState, hpG);
                // Differences of squares as products, which a fused
                // multiply-add cannot round below zero; what is left is the
                // rounding of the tilt's two components, 1e-15 of the
                // sample's energy at most.
                const double loss = (u - out.normal) * (u + out.normal) + (p - out.parallel) * (p + out.parallel);
                lossy = lossy && loss >= -1.0e-15 * (u * u + p * p);
                lost += loss;
                launched += out.bridge * out.bridge;
                passive = passive && launched <= lost * (1.0 + 1.0e-9);
            }
            std::printf("Mechanism E junction: lost %.4g, launched %.4g (m/s)^2 samples\n", lost, launched);
            check(touched && lost > 0.0, "the graze takes energy from the string");
            check(lossy, "the pin never adds to the string's waves");
            check(passive, "the pin launches no more power than the string loses to it");
        }

        // In the engine: over a hard lever chord the strings end with no
        // more energy, and the body has radiated no more, than with E off.
        {
            aculyre::AculyreEngine off, on;
            for (auto* engine : { &off, &on })
            {
                engine->setPhysicalRealism(engine == &off ? cfgA : cfgE);
                engine->prepare(48000.0);
                engine->setInstrument(aculyre::lyreHarpSteel);
                engine->setControls(controls);
                std::vector<float> l(64), r(64);
                engine->process(l.data(), r.data(), 64);
                for (const int note : { 61, 66, 68 })
                    engine->noteOn(note, 1.0f);
            }
            std::vector<float> lOff(64), rOff(64), lOn(64), rOn(64);
            double radiatedOff = 0.0, radiatedOn = 0.0;
            for (int block = 0; block < 72000 / 64; ++block)
            {
                off.process(lOff.data(), rOff.data(), 64);
                on.process(lOn.data(), rOn.data(), 64);
                for (int k = 0; k < 64; ++k)
                {
                    radiatedOff += static_cast<double>(lOff[k]) * lOff[k] + static_cast<double>(rOff[k]) * rOff[k];
                    radiatedOn += static_cast<double>(lOn[k]) * lOn[k] + static_cast<double>(rOn[k]) * rOn[k];
                }
            }
            double stringsOff = 0.0, stringsOn = 0.0;
            for (int string = 0; string < off.stringCount(); ++string)
            {
                stringsOff += off.stringEnergy(string);
                stringsOn += on.stringEnergy(string);
            }
            std::printf("Mechanism E ff lever chord, E - off over 1.5 s: radiated %+.3f dB, strings %+.3f dB\n",
                        10.0 * std::log10(radiatedOn / radiatedOff), 10.0 * std::log10(stringsOn / stringsOff));
            check(radiatedOn <= radiatedOff && stringsOn <= stringsOff,
                  "the lever pin adds no energy to the strings and the body");
        }

        // Hard ff engaged-lever notes (C#4=61, F#4=66, G#4=68) graze the pin.
        // This had asked for a 3-10 kHz lift above 0.4 dB (+3.79 dB measured).
        // That lift was the energy the pin made: it drove the bridge with 1.2
        // times its rebound, twenty times what the loop lost, and the parallel
        // plane with 0.56 times it, on a clearance the plucks overran even at
        // velocity 0.5. A passive pin regulated to clear 0.83 only takes: the
        // graze at velocity 1.0 moves 3-10 kHz by -0.01 dB (2026-12-19). The
        // check is now that it acts at all; the energy checks above bound it.
        const std::vector<int> leverChord { 61, 66, 68 };
        const auto [ffLA, ffRA] = renderEngineChord(aculyre::lyreHarpSteel, cfgA, leverChord, 1.0f, controls, 12000);
        const auto [ffLE, ffRE] = renderEngineChord(aculyre::lyreHarpSteel, cfgE, leverChord, 1.0f, controls, 12000);
        const auto mLevA = analyzeStereo(ffLA, ffRA, 48000.0, 9600);
        const auto mLevE = analyzeStereo(ffLE, ffRE, 48000.0, 9600);
        const double leverHighLiftDb = 10.0 * std::log10((mLevE.high3to10kPower + 1e-30)
                                                       / (mLevA.high3to10kPower + 1e-30));
        std::printf("Mechanism E (ff engaged levers C#4/F#4/G#4): 3-10 kHz lift = %+.2f dB\n", leverHighLiftDb);
        check(ffLA != ffLE, "Mechanism E grazes on ff engaged-lever notes");

        // Multi-sample-rate invariance across 44.1, 48, 96, 192 kHz:
        double ref48Rms = 0.0;
        for (double sr : { 48000.0, 44100.0, 96000.0, 192000.0 })
        {
            const int n = static_cast<int>(0.20 * sr);
            const auto [lSr, rSr] = renderEngineChord(aculyre::lyreHarpSteel, cfgE, { 61 }, 1.0f, controls, n, sr);
            const auto mSr = analyzeStereo(lSr, rSr, sr, n);
            check(std::isfinite(mSr.rmsTotal) && mSr.rmsTotal > 1e-4 && mSr.peak < 2.0,
                  "Mechanism E remains finite and bounded across 44.1-192 kHz");
            if (sr == 48000.0)
                ref48Rms = mSr.rmsTotal;
            else
                check(std::abs(20.0 * std::log10(mSr.rmsTotal / ref48Rms)) < 1.5,
                      "Mechanism E level stays consistent across 44.1-192 kHz");
        }
    }

    // 4. Mechanism F: Studio cardioid stereo capsules + proximity + near-field cues.
    {
        // Pure piezo path must be 100% dry of mic capsule (bit-identical to A)!
        auto piezoControls = aculyre::Performer::defaultControls(0);
        piezoControls.piezo = 1.0;
        piezoControls.room = 0.5;
        const auto [pzLA, pzRA] = renderEngineChord(aculyre::lyreHarpSteel, cfgA, { 55, 62, 67 }, 0.85f, piezoControls, 12000);
        const auto [pzLF, pzRF] = renderEngineChord(aculyre::lyreHarpSteel, cfgF, { 55, 62, 67 }, 0.85f, piezoControls, 12000);
        check(pzLA == pzLF && pzRA == pzRF,
              "Mechanism F leaves pure piezo pickup path 100% untouched (bit-identical)");

        // Stereo mic path exhibits proximity low-end warmth & near-field ILD stereo width:
        auto micControls = aculyre::Performer::defaultControls(0);
        micControls.piezo = 0.0;
        micControls.room = 0.0;
        const auto [mLA, mRA] = renderEngineChord(aculyre::lyreHarpSteel, cfgA, { 48, 55, 62, 69 }, 0.8f, micControls, 16000);
        const auto [mLF, mRF] = renderEngineChord(aculyre::lyreHarpSteel, cfgF, { 48, 55, 62, 69 }, 0.8f, micControls, 16000);
        const auto metA = analyzeStereo(mLA, mRA, 48000.0, 12000);
        const auto metF = analyzeStereo(mLF, mRF, 48000.0, 12000);
        const double lowToMidLiftDb = 10.0 * std::log10((metF.lowHzPower / std::max(metF.midHzPower, 1e-30))
                                                      / (metA.lowHzPower / std::max(metA.midHzPower, 1e-30)));
        const double sideToMidLiftDb = 10.0 * std::log10((metF.sideChannelPower / std::max(metF.midChannelPower, 1e-30))
                                                       / (metA.sideChannelPower / std::max(metA.midChannelPower, 1e-30)));
        std::printf("Mechanism F (stereo mics): low/mid proximity = %+.2f dB, side/mid near-field ILD = %+.2f dB\n",
                    lowToMidLiftDb, sideToMidLiftDb);
        // Why 0.3 dB: a floor on the direction of F's low/mid tilt, set with the
        // mechanism (60914b2), not a fitted value. On a flat spectrum the
        // proximity shelf alone (0.51 m against 1.2 m, cardioid at 25 deg,
        // unity at kLevelPivotHz) lifts 60-220 Hz against 500-1500 Hz by
        // +0.78 dB, the capsule's 27 Hz high-pass takes about 1.0 dB of that
        // back (-0.23 dB together), and this chord's weighting (its 131 and
        // 196 Hz fundamentals sit just under the 210 Hz pivot) with the
        // near-field cue bring it to the measured +0.31 dB (2026-12-19). The margin is small because the
        // effect is: the check asks that the shelf lifts the lows at all.
        check(mLA != mLF && lowToMidLiftDb > 0.3 && sideToMidLiftDb > 0.2,
              "Mechanism F adds physical cardioid proximity warmth and near-field stereo ILD");

        // The capsules keep the microphones' polarity. PlayingControls::piezo
        // and piezoInverted are wired against the free-field microphone path
        // (README, How it works: a Normal blend adds in the low mids, Inverted
        // cancels there), so a capsule that flipped the sign would swap the
        // two. Each preset, one note in each register, room off: the studio
        // capture and the plain pressure path must stay in phase (measured
        // +0.99 or more on every note when in phase, -0.99 when inverted).
        for (std::size_t preset = 0; preset < aculyre::presets.size(); ++preset)
            for (int note : { 55, 67, 79 })
            {
                auto controls = aculyre::Performer::defaultControls(static_cast<int>(preset));
                controls.piezo = 0.0;
                controls.room = 0.0;
                const auto [plainL, plainR] = renderEngineChord(*aculyre::presets[preset], cfgA, { note }, 0.8f,
                                                                controls, 24000);
                const auto [studioL, studioR] = renderEngineChord(*aculyre::presets[preset], cfgF, { note }, 0.8f,
                                                                  controls, 24000);
                double cross = 0.0, plainPower = 0.0, studioPower = 0.0;
                for (std::size_t i = 0; i < plainL.size(); ++i)
                {
                    const double p = 0.5 * (static_cast<double>(plainL[i]) + plainR[i]);
                    const double q = 0.5 * (static_cast<double>(studioL[i]) + studioR[i]);
                    cross += p * q;
                    plainPower += p * p;
                    studioPower += q * q;
                }
                const double correlation = cross / std::sqrt(plainPower * studioPower + 1e-300);
                if (!(correlation > 0.9))
                    std::printf("preset %zu note %d: studio vs plain microphone correlation %.3f\n",
                                preset, note, correlation);
                check(correlation > 0.9, "Mechanism F keeps the microphones' polarity (piezo blend sense unchanged)");
            }
    }

    // 4b. Mechanism C's slip pulse is designed on the 48 kHz reference grid
    //     (its energy fit runs there at every rate), so what it adds to a
    //     string must not depend on the engine's rate: 2x and 4x oversampling
    //     change how finely it is sampled, not how loud it is. Steel C4,
    //     velocity 0.92, the nominal 0.27 pluck: harmonics 1-30 of the added
    //     velocity wave, per technique, against 48 kHz. The nail's and the
    //     plectrum's narrow edges had their width floored on each rate's own
    //     grid, which left them 3.0 and 7.7 dB weaker at 96 and 192 kHz.
    {
        constexpr double pi = 3.14159265358979323846;
        const double f0 = 261.6, length = 0.396, amplitude = 1.0e-3, position = 0.27;
        const double waveSpeed = 2.0 * length * f0;
        static std::array<double, 8192> wave {};
        std::array<float, 256> dispScratch {}, velScratch {};
        const auto harmonics = [&](aculyre::Technique technique, double fs)
        {
            const double period = fs / f0;
            const int count = static_cast<int>(std::ceil(period));
            wave.fill(0.0);
            const double tau = aculyre::detail::computeTipSlipTauSamples(
                technique, 0.02e-3 * fs, fs, waveSpeed, amplitude, position * length, length);
            aculyre::detail::addChadefauxVelocityPulse(wave, count, period, 48000.0 / f0, fs, technique, 0.92,
                                                       position, length, amplitude, tau, 2.0e-4,
                                                       dispScratch, velScratch);
            std::array<double, 30> level {};
            for (int n = 1; n <= 30; ++n)
            {
                std::complex<double> sum {};
                for (int i = 0; i < count; ++i)
                    sum += wave[static_cast<std::size_t>(i)]
                         * std::exp(std::complex<double>(0.0, -2.0 * pi * n * i / period));
                level[static_cast<std::size_t>(n - 1)] = 20.0 * std::log10(std::abs(sum) / fs + 1e-30);
            }
            return level;
        };
        for (aculyre::Technique technique : { aculyre::Technique::Finger, aculyre::Technique::Nail,
                                              aculyre::Technique::Plectrum })
        {
            const auto reference = harmonics(technique, 48000.0);
            for (double fs : { 44100.0, 96000.0, 192000.0 })
            {
                const auto level = harmonics(technique, fs);
                double worst = 0.0;
                for (std::size_t n = 0; n < level.size(); ++n)
                    worst = std::max(worst, std::abs(level[n] - reference[n]));
                if (!(worst < 0.5))
                    std::printf("Mechanism C pulse, technique %d at %.0f Hz: worst harmonic %.2f dB from 48 kHz\n",
                                static_cast<int>(technique), fs, worst);
                check(worst < 0.5, "Mechanism C's slip pulse adds the same harmonics at every engine rate");
            }
        }
    }

    // 5. Combined B + Lifecycle & Adversarial Input Safety (NaN/Inf, Set before Prepare,
    //    O(1) Reset bit-equivalence, block invariance, sleep/idle re-entry).
    {
        // SetPhysicalRealism before prepare():
        aculyre::Performer perf1, perf2;
        perf1.setPhysicalRealism(cfgB);
        perf1.prepare(48000.0, 1);
        perf1.setInstrument(0);

        perf2.prepare(48000.0, 1);
        perf2.setPhysicalRealism(cfgB);
        perf2.setInstrument(0);

        auto c = aculyre::Performer::defaultControls(0);
        c.levers = true;
        perf1.setControls(c);
        perf2.setControls(c);

        // Adversarial NaN / Inf / negative notes and controls on perf1 before reset:
        perf1.noteOn(61, std::numeric_limits<float>::quiet_NaN());
        perf1.noteOn(61, -1.0f);
        aculyre::PlayingControls bad = c;
        bad.pluckPosition = std::numeric_limits<double>::quiet_NaN();
        bad.volume = std::numeric_limits<double>::infinity();
        perf1.setControls(bad);
        std::vector<float> scratchL(256), scratchR(256);
        perf1.noteOn(61, 1.0f);
        perf1.process(scratchL.data(), scratchR.data(), 256);
        for (int i = 0; i < 256; ++i)
            check(std::isfinite(scratchL[i]) && std::isfinite(scratchR[i]),
                  "Performer stays finite under adversarial NaN/Inf control inputs");

        // After reset() + restoring valid controls, perf1 matches fresh perf2 bit-for-bit,
        // and block=37 matches block=64 bit-for-bit!
        perf1.reset();
        perf2.reset();
        perf1.setControls(c);
        perf2.setControls(c);
        for (int n : { 55, 61, 66, 72 })
        {
            perf1.noteOn(n, 0.95f);
            perf2.noteOn(n, 0.95f);
        }
        std::vector<float> out1L(4096), out1R(4096), out2L(4096), out2R(4096);
        for (int pos = 0; pos < 4096; pos += 64)
            perf1.process(out1L.data() + pos, out1R.data() + pos, 64);
        for (int pos = 0; pos < 4096;)
        {
            const int step = std::min(37, 4096 - pos);
            perf2.process(out2L.data() + pos, out2R.data() + pos, step);
            pos += step;
        }
        check(out1L == out2L && out1R == out2R,
              "Combined B after reset() matches fresh Performer bit-for-bit across 64 vs 37 block partitions");
    }

    std::printf(failures == 0 ? "all passed\n" : "%d failed\n", failures);
    return failures == 0 ? 0 : 1;
}
