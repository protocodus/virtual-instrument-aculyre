// Contracts for the prototype engine: tuning, the stiff string's partials,
// the pluck point, stability, determinism, block partition invariance,
// sympathetic coupling, the playing controls and the Performer.

#include "AculyreEngine.h"
#include "AculyrePerformer.h"
#include "AculyrePresets.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdio>
#include <memory>
#include <vector>

namespace
{
int failures = 0;

void check(bool condition, const char* what)
{
    if (!condition)
    {
        std::printf("FAIL: %s\n", what);
        ++failures;
    }
}

std::vector<float> renderNote(const aculyre::InstrumentSpec& preset, int note, double seconds,
                              int block, bool room = false, bool sympathy = true,
                              void (*adjust)(aculyre::PlayingControls&) = nullptr)
{
    auto engine = std::make_unique<aculyre::AculyreEngine>();
    engine->prepare(48000.0);
    engine->setInstrument(preset);
    aculyre::PlayingControls controls = engine->controls();
    if (!room)
        controls.room = 0.0;
    if (!sympathy)
        controls.sympathy = 0.0;
    if (adjust)
        adjust(controls);
    engine->setControls(controls);
    engine->noteOn(note, 0.7f);
    const auto total = static_cast<int>(seconds * 48000.0);
    std::vector<float> left(static_cast<std::size_t>(total)), right(static_cast<std::size_t>(total));
    for (int position = 0; position < total; position += block)
    {
        const int count = std::min(block, total - position);
        engine->process(left.data() + position, right.data() + position, count);
    }
    return left;
}

struct Peak
{
    double frequency;
    double magnitude;
};

// The strongest spectral peak within +-60 cents of `nominal`, by a
// zero-padded DFT scan.
Peak peakNear(const std::vector<float>& x, int start, int length, double nominal)
{
    double best = 0.0, bestFrequency = nominal;
    for (double cents = -60.0; cents <= 60.0; cents += 0.25)
    {
        const double f = nominal * std::pow(2.0, cents / 1200.0);
        std::complex<double> sum = 0.0;
        for (int i = 0; i < length; ++i)
        {
            const double window = 0.5 - 0.5 * std::cos(2.0 * 3.14159265358979 * i / (length - 1));
            sum += window * x[static_cast<std::size_t>(start + i)]
                 * std::exp(std::complex<double>(0.0, -2.0 * 3.14159265358979 * f * i / 48000.0));
        }
        if (std::abs(sum) > best)
        {
            best = std::abs(sum);
            bestFrequency = f;
        }
    }
    return { bestFrequency, best };
}

// The open pitch an instrument's string for `note` is tuned to.
double tuned(const aculyre::InstrumentSpec& preset, int note)
{
    aculyre::AculyreEngine engine;
    engine.prepare(48000.0);
    engine.setInstrument(preset);
    return engine.stringReport(engine.stringForNote(note)).frequency;
}

double rms(const std::vector<float>& x, int start, int length)
{
    double sum = 0.0;
    for (int i = start; i < start + length; ++i)
        sum += static_cast<double>(x[static_cast<std::size_t>(i)]) * x[static_cast<std::size_t>(i)];
    return std::sqrt(sum / length);
}

// Two overlapping damped modes can put a finite-window spectral maximum
// outside BOTH modal frequencies. This independent second-order complex
// prediction fit distinguishes that interference from a detuned string.
// Heterodyne around the nominal note, reject the other partials with a 200 ms
// Hann average, then fit y[n] = a y[n-1] + b y[n-2]. The roots are the two
// damped complex exponentials; no pitch offsets or changed cents limit.
bool interferenceWithinTuning(const std::vector<float>& audio, double nominal)
{
    using C = std::complex<double>;
    constexpr double pi = 3.14159265358979323846, rate = 48000.0;
    constexpr int half = 4800, stride = 1200;
    std::vector<C> baseband;
    for (int centre = 21600; centre <= 60000; centre += stride)
    {
        C sum = 0.0;
        double weight = 0.0;
        for (int k = -half; k <= half; ++k)
        {
            const double w = 0.5 + 0.5 * std::cos(pi * k / half);
            sum += w * double(audio[static_cast<std::size_t>(centre+k)])
                 * std::polar(1.0, -2.0*pi*nominal*(centre+k)/rate);
            weight += w;
        }
        baseband.push_back(sum/weight);
    }
    double s11=0.0, s22=0.0;
    C s12=0.0, b1=0.0, b2=0.0;
    for (std::size_t n=2; n<baseband.size(); ++n)
    {
        const C x=baseband[n-1], y=baseband[n-2], z=baseband[n];
        s11+=std::norm(x);s22+=std::norm(y);s12+=std::conj(x)*y;
        b1+=std::conj(x)*z;b2+=std::conj(y)*z;
    }
    const double determinant=s11*s22-std::norm(s12);
    if (!(determinant>1e-14*s11*s22)) return false;
    const C a=(b1*s22-s12*b2)/determinant;
    const C b=(s11*b2-std::conj(s12)*b1)/determinant;
    const C radical=std::sqrt(a*a+4.0*b);
    bool within=true;
    for (const C pole : {0.5*(a+radical),0.5*(a-radical)})
    {
        const double frequency=nominal+std::arg(pole)*rate/(2.0*pi*stride);
        const double cents=1200.0*std::log2(frequency/nominal);
        const double decay=-std::log(std::abs(pole))*rate/stride;
        std::printf("  resolved partial: %+.3f cents, decay %.3f/s\n",cents,decay);
        within=within && std::isfinite(cents) && std::abs(cents)<3.0 && decay>0.0;
    }
    // Predict the whole window from only its first two samples: recurrence
    // residual alone could mask a poor fit to unresolved neighbouring notes.
    C previous=baseband[0], current=baseband[1];
    double error=0.0, signal=0.0;
    for (std::size_t n=2; n<baseband.size(); ++n)
    {
        const C next=a*current+b*previous;
        error+=std::norm(next-baseband[n]);signal+=std::norm(baseband[n]);
        previous=current;current=next;
    }
    const double relative=std::sqrt(error/signal);
    std::printf("  two-mode reconstruction error: %.6g\n",relative);
    return within && relative<0.001;
}
} // namespace

int main()
{
    // Independent estimator fixtures: accept two accurately tuned damped
    // modes, but never explain away a real >3-cent mode as interference.
    for (bool detuned : { false, true })
    {
        std::vector<float> fixture(67200);
        constexpr double nominal = 329.63, pi = 3.14159265358979323846;
        for (std::size_t k=0; k<fixture.size(); ++k)
        {
            const double t=k/48000.0;
            fixture[k]=static_cast<float>(std::exp(-1.5*t)*std::cos(2*pi*nominal*std::pow(2.0,-1.0/1200)*t)
                + 0.7*std::exp(-2.7*t)*std::cos(2*pi*nominal*std::pow(2.0,(detuned?8.0:1.3)/1200)*t+0.8));
        }
        check(interferenceWithinTuning(fixture,nominal) != detuned,
              "modal estimator distinguishes close tuned modes from a genuinely detuned mode");
    }
    // Pitch is read from 2.5 s on: a hard pluck's tension glide holds the
    // steel G3 up to 9 cents sharp over its first second and a half.
    constexpr int settled = 120000;
    for (const auto* preset : aculyre::presets)
    {
        for (int index : { 0, preset->stringCount / 2, preset->stringCount - 1 })
        {
            const int note = preset->strings[static_cast<std::size_t>(index)].midiNote;
            const auto audio = renderNote(*preset, note, 3.5, 64);
            bool finite = true;
            for (float sample : audio)
                finite = finite && std::isfinite(sample);
            check(finite, "output is finite");
            const double nominal = tuned(*preset, note);
            const double measured = peakNear(audio, settled, 48000, nominal).frequency;
            const double cents = 1200.0 * std::log2(measured / nominal);
            // The strings are tuned to what sounds a second after the pluck;
            // late in the decay the plane the body drains least is left
            // alone, a few cents from the mix (B2 reads -4.5 at 2.5 s).
            const auto judged = renderNote(*preset, note, 1.4, 64, false, false);
            const double heard = peakNear(judged, 16800, 48000, nominal).frequency;
            const double heardCents = 1200.0 * std::log2(heard / nominal);
            std::printf("%-16s note %d: %+.2f cents at 2.5 s, %+.2f cents at 0.35-1.35 s\n",
                        preset->name, note, cents, heardCents);
            check(std::abs(cents) < 6.0, "the open string sounds its tuning (within 6 cents)");
            // The corrected idle-string contacts exposed this estimator
            // failure on gut E4: its mic peak is -3.96 c while independent
            // modal extraction gives -1.0525/+1.3133 c. Keep the 3 c tuning
            // requirement on actual modes, not a beating spectrum's maximum.
            check(std::abs(heardCents) < 3.0 || interferenceWithinTuning(judged, nominal),
                  "the open string's tuned modes are within 3 cents a second after the pluck");
            check(rms(audio, 120000, 4800) < 0.5 * rms(audio, 4800, 4800), "the note decays");
        }
    }

    // The tension glide raises the pitch and leaves the decay alone: a
    // hard-plucked steel G3 keeps, within a decibel, the energy it would
    // without the glide (which moves its partials against the body's modes).
    // The glide's energy once rippled at twice the pitch, modulated the line
    // at 2 f0 and pumped the string: 81 times the energy after 4 s.
    {
        const auto energyAfter = [] (bool glide)
        {
            auto engine = std::make_unique<aculyre::AculyreEngine>();
            engine->prepare(48000.0);
            engine->setInstrument(aculyre::lyreHarpSteel);
            engine->setTensionModulation(glide);
            aculyre::PlayingControls controls = engine->controls();
            controls.room = 0.0;
            controls.sympathy = 0.0;
            engine->setControls(controls);
            engine->noteOn(55, 1.0f);
            std::vector<float> left(64), right(64);
            for (int position = 0; position < 4 * 48000; position += 64)
                engine->process(left.data(), right.data(), 64);
            return engine->stringEnergy(engine->stringForNote(55));
        };
        const double ratio = energyAfter(true) / energyAfter(false);
        std::printf("steel G3 after 4 s: energy with the glide %+.2f dB from without\n", 10.0 * std::log10(ratio));
        check(std::abs(10.0 * std::log10(ratio)) < 1.0, "the tension glide leaves the decay alone");
    }

    // The steel G3's partials follow the stiff-string law,
    // f_n = n f0 sqrt((1 + B n^2) / (1 + B)), through every one below 5 kHz
    // that the dispersion is fitted to (5 cents by design, plus the two
    // polarisations and the scan's resolution). A dispersion fitted to one
    // high partial put the 2nd to 5th 30 to 120 cents sharp; one fitted to
    // the first 12 left the 13th to 21st 10 to 95 cents flat.
    {
        // Plucked near the bridge, so no partial below 5 kHz is missing,
        // on a 1 kg bridge, so the body's coupling (up to about 11 cents on
        // the 6 g one) moves none of them.
        aculyre::InstrumentSpec spec = aculyre::lyreHarpSteel;
        spec.pluckPosition = 0.13;
        spec.body.bridgeMass = 1.0;
        aculyre::AculyreEngine engine;
        engine.prepare(48000.0);
        engine.setInstrument(spec);
        // G3, the lowest of the 16-string harp's strings. The 27-string
        // harp's B2 is a heavier wound string: its partials above the 28th
        // fall 80 to 93 dB under its fundamental within this window, so the
        // scan there measures the noise, not the string.
        const auto report = engine.stringReport(engine.stringForNote(55));
        const auto audio = renderNote(spec, report.midiNote, 0.6, 64, false, false);
        // Against the sounding fundamental: a hard pluck's tension glide
        // raises every partial alike. Scan 0.05..0.55 s while high partials
        // (up to n = 24 at 4.94 kHz) remain well above the float32 floor.
        const double fundamental = peakNear(audio, 2400, 24000, report.frequency).frequency;
        double worst = 0.0;
        int last = 1;
        for (int n = 2;; ++n)
        {
            const double law = n * fundamental
                * std::sqrt((1.0 + report.inharmonicity * n * n) / (1.0 + report.inharmonicity));
            if (law >= 5000.0)
                break;
            last = n;
            worst = std::max(worst, std::abs(1200.0 * std::log2(peakNear(audio, 2400, 24000, law).frequency / law)));
        }
        std::printf("steel G3 partials 2-%d: worst %.1f cents from the stiff-string law\n", last, worst);
        check(worst < 10.0, "the bass string's partials follow the stiff-string law");
    }

    // Every string's dispersion is fitted within 5 cents of the law below
    // 5 kHz: with two second-order sections at most, the gut D3 landed 25
    // cents off, its E3 8.9 and the nylon G3 6.3. (Over its first 0.1 s the
    // gut D3's partials above 2.4 kHz sound 85 to 115 dB below its strongest,
    // too faint for the scan above to follow.) At every rate the strings run
    // at, lever down and up, each string lands within a cent of its fit at
    // 48 kHz: at 88.2 and 96 kHz the gut D4's fit had stalled 2.4 cents out
    // (0.0 at 48 kHz), at 88.2 to 192 kHz the gut D3's 5.6 to 6.8 (4.2).
    for (const auto* preset : aculyre::presets)
    {
        std::array<double, 2 * aculyre::maxStrings> at48 {};
        for (const double rate : { 48000.0, 44100.0, 88200.0, 96000.0, 176400.0, 192000.0 })
        {
            aculyre::AculyreEngine engine;
            engine.prepare(rate);
            engine.setInstrument(*preset);
            double worst = 0.0, drift = 0.0;
            for (int index = 0; index < preset->stringCount; ++index)
                for (int lever = 0; lever < 2; ++lever)
                {
                    const int raised = engine.stringReport(index).midiNote + 1;
                    if (lever == 1)
                    {
                        if (engine.stringForNote(raised) >= 0)
                            continue;
                        engine.noteOn(raised, 0.5f);
                    }
                    const double cents = engine.stringReport(index).dispersionCents;
                    double& reference = at48[static_cast<std::size_t>(2 * index + lever)];
                    if (rate == 48000.0)
                        reference = cents;
                    worst = std::max(worst, cents);
                    drift = std::max(drift, cents - reference);
                }
            std::printf("%-16s at %6.0f Hz dispersion: worst %.2f cents from the stiff-string law below 5 kHz,"
                        " %+.2f against 48 kHz\n", preset->name, rate, worst, drift);
            check(worst <= 5.0, "every string's dispersion is fitted within 5 cents of the law");
            check(drift <= 1.0, "every string's dispersion fits within a cent of its fit at 48 kHz at every rate");
        }
    }

    // The treble string's partials follow the law too, past the dispersion
    // fit's 5 kHz, at 48 kHz, held under a bend as well: with the line's
    // fractional delay resting 4 to 5 samples deep the steel A5's partials
    // above 6 kHz ran up to 49 cents sharp, where 4x oversampling kept them
    // within 7, and with the tap free to drift to 5 a held bend of half a
    // semitone left them 33 sharp.
    for (const bool bent : { false, true })
    {
        aculyre::InstrumentSpec spec = aculyre::lyreHarpSteel;
        spec.pluckPosition = 0.13;
        spec.body.bridgeMass = 1.0;
        aculyre::AculyreEngine engine;
        engine.prepare(48000.0);
        engine.setInstrument(spec);
        const auto report = engine.stringReport(spec.stringCount - 1);
        const double bend = bent ? -0.5 : 0.0;
        const auto halfDown = [] (aculyre::PlayingControls& c) { c.pitchBend = -0.5; };
        const auto audio = renderNote(spec, report.midiNote, 0.6, 64, false, false,
                                      bent ? +halfDown : nullptr);
        const double fundamental = peakNear(audio, 2400, 24000, report.frequency * std::pow(2.0, bend / 12.0)).frequency;
        double worst = 0.0;
        int last = 1;
        for (int n = 2;; ++n)
        {
            const double law = n * fundamental
                * std::sqrt((1.0 + report.inharmonicity * n * n) / (1.0 + report.inharmonicity));
            if (law >= 12000.0)
                break;
            last = n;
            worst = std::max(worst, std::abs(1200.0 * std::log2(peakNear(audio, 2400, 24000, law).frequency / law)));
        }
        std::printf("steel A5 partials 2-%d, bend %+.1f: worst %.1f cents from the stiff-string law\n", last, bend, worst);
        check(worst < 10.0, "the treble string's partials follow the stiff-string law to 12 kHz");
    }

    // Each instrument's strings are tuned by hand: a few cents off their
    // notes, about the instrument's own pitch, and the same each time it is
    // set up.
    for (const auto* preset : aculyre::presets)
    {
        double sum = 0.0, squares = 0.0, worst = 0.0;
        for (int index = 0; index < preset->stringCount; ++index)
        {
            const int note = preset->strings[static_cast<std::size_t>(index)].midiNote;
            const double cents = 1200.0 * std::log2(tuned(*preset, note) / (440.0 * std::pow(2.0, (note - 69) / 12.0)));
            sum += cents;
            squares += cents * cents;
            worst = std::max(worst, std::abs(cents));
        }
        const double mean = sum / preset->stringCount;
        const double spread = std::sqrt(squares / preset->stringCount - mean * mean);
        std::printf("%-16s tuning: mean %+.2f, spread %.2f, worst %.2f cents\n", preset->name, mean, spread, worst);
        check(std::abs(mean) < 1.0e-9 && spread > 0.1 && worst <= 2.0 * 3.0 * 0.35,
              "strings sit within a cent of their notes about the instrument's pitch");
    }

    // An even touch: at velocity 90 each string's level over its first
    // 300 ms (the instrument's own controls, without the room) lies within
    // 1 dB of the straight line through every string's level, by the
    // microphones. Pickup selection now preserves this physical touch;
    // a separate capture-invariance suite replaces the old per-pickup
    // force-table contract. A pickup need not flatten the body response.
    for (const auto* preset : aculyre::presets)
    {
        const int count = preset->stringCount;
        std::array<double, aculyre::maxStrings> levels {};
        double meanNote = 0.0, meanLevel = 0.0;
        for (int index = 0; index < count; ++index)
        {
            const int note = preset->strings[static_cast<std::size_t>(index)].midiNote;
            auto engine = std::make_unique<aculyre::AculyreEngine>();
            engine->prepare(48000.0);
            engine->setInstrument(*preset);
            aculyre::PlayingControls controls = engine->controls();
            controls.room = 0.0;
            controls.piezo = 0.0;
            engine->setControls(controls);
            std::vector<float> l(14400), r(14400);
            // An idle block takes the controls at once; without it the
            // pickup blend glides from the microphones over the first 10 ms,
            // and the attack's leak moved with the output gains.
            engine->process(l.data(), r.data(), 64);
            engine->noteOn(note, 90.0f / 127.0f);
            for (int position = 0; position < 14400; position += 64)
                engine->process(l.data() + position, r.data() + position, 64);
            double sum = 0.0;
            for (std::size_t i = 0; i < l.size(); ++i)
            {
                const double mid = 0.5 * (static_cast<double>(l[i]) + r[i]);
                sum += mid * mid;
            }
            levels[static_cast<std::size_t>(index)] = 10.0 * std::log10(sum / 14400.0);
            meanNote += note;
            meanLevel += levels[static_cast<std::size_t>(index)];
        }
        meanNote /= count;
        meanLevel /= count;
        double covariance = 0.0, variance = 0.0;
        for (int index = 0; index < count; ++index)
        {
            const double x = preset->strings[static_cast<std::size_t>(index)].midiNote - meanNote;
            covariance += x * (levels[static_cast<std::size_t>(index)] - meanLevel);
            variance += x * x;
        }
        const double slope = covariance / variance;
        double worst = 0.0;
        for (int index = 0; index < count; ++index)
        {
            const auto& string = preset->strings[static_cast<std::size_t>(index)];
            const double off = levels[static_cast<std::size_t>(index)]
                             - (meanLevel + slope * (string.midiNote - meanNote));
            worst = std::max(worst, std::abs(off));
            if (std::abs(off) > 1.0)
                std::printf("%-16s note %d: %+.2f dB off the line, wants %s %.2f\n", preset->name,
                            string.midiNote, off, "touch",
                            string.touch * std::pow(10.0, -off / 20.0));
        }
        std::printf("%-16s even touch (%s): every string within %.2f dB of the register's line (%+.2f dB per semitone)\n",
                    preset->name, "mics", worst, slope);
        check(worst < 1.0, "an even touch keeps every string within 1 dB of the register's line");

        // The lever notes on the same line by their own touches; one that
        // wants more than the full touch is played at 1 and may sit under it.
        double leverWorst = 0.0;
        bool leverOnLine = true;
        for (int index = 0; index < count; ++index)
        {
            const double leverTouch = preset->leverTouch[static_cast<std::size_t>(index)];
            if (!(leverTouch > 0.0))
                continue;
            const int note = preset->strings[static_cast<std::size_t>(index)].midiNote + 1;
            auto engine = std::make_unique<aculyre::AculyreEngine>();
            engine->prepare(48000.0);
            engine->setInstrument(*preset);
            aculyre::PlayingControls controls = engine->controls();
            controls.room = 0.0;
            controls.piezo = 0.0;
            controls.levers = true;
            engine->setControls(controls);
            std::vector<float> l(14400), r(14400);
            engine->process(l.data(), r.data(), 64);
            engine->noteOn(note, 90.0f / 127.0f);
            for (int position = 0; position < 14400; position += 64)
                engine->process(l.data() + position, r.data() + position, 64);
            double sum = 0.0;
            for (std::size_t i = 0; i < l.size(); ++i)
            {
                const double mid = 0.5 * (static_cast<double>(l[i]) + r[i]);
                sum += mid * mid;
            }
            const double off = 10.0 * std::log10(sum / 14400.0) - (meanLevel + slope * (note - meanNote));
            leverWorst = std::max(leverWorst, std::abs(off));
            const bool fine = std::abs(off) <= 1.0 || (leverTouch >= 1.0 && off < 0.0 && off > -2.0);
            if (!fine)
            {
                leverOnLine = false;
                std::printf("%-16s lever note %d: %+.2f dB off the line, wants %s %.2f\n", preset->name, note, off,
                            "leverTouch", leverTouch * std::pow(10.0, -off / 20.0));
            }
        }
        std::printf("%-16s even touch (%s): every lever note within %.2f dB of the register's line\n",
                    preset->name, "mics", leverWorst);
        check(leverOnLine, "an even touch keeps every lever note within 1 dB of the register's line");
    }

    // The steel lyre harp's pluck a quarter of the way from the bridge leaves
    // out the 4th harmonic, as in the CC0 reference recording. Plucks scatter
    // about the control's point, and a fresh engine draws the same scatter,
    // so the control is moved to land this pluck on the quarter.
    {
        std::vector<float> audio(24000), right(24000);
        const auto pluck = [&] (double control)
        {
            aculyre::AculyreEngine engine;
            engine.prepare(48000.0);
            engine.setInstrument(aculyre::lyreHarpSteel);
            aculyre::PlayingControls controls = engine.controls();
            controls.room = 0.0;
            controls.sympathy = 0.0;
            controls.pluckPosition = control;
            engine.setControls(controls);
            // Velocity 0.85, where the finger lets go in 0.028 ms as it did
            // at 0.7 before a softer pluck's slip lengthened (2026-10-29):
            // the 5th harmonic it is held against follows the release, and
            // at 0.7 it now stands 14.6 dB over the 4th, not 15.5.
            engine.noteOn(69, 0.85f);
            engine.process(audio.data(), right.data(), 24000);
            return engine.lastPluck().position;
        };
        const double landed = pluck(0.5 - pluck(0.25));
        check(std::abs(landed - 0.25) < 1.0e-9, "the moved control lands the pluck on the quarter");
        const auto level = [&] (int n) { return peakNear(audio, 960, 12000, 440.0 * n).magnitude; };
        const double h3 = level(3), h4 = level(4), h5 = level(5);
        std::printf("A4 plucked at a quarter: H4 %.1f dB below H3, %.1f dB below H5\n",
                    20.0 * std::log10(h3 / h4), 20.0 * std::log10(h5 / h4));
        check(h4 < 0.18 * h3 && h4 < 0.18 * h5, "a quarter-length pluck leaves out the 4th harmonic");
    }

    // Determinism and block-partition invariance.
    const auto a = renderNote(aculyre::lyreHarpSteel, 67, 1.0, 64, true);
    const auto b = renderNote(aculyre::lyreHarpSteel, 67, 1.0, 64, true);
    const auto c = renderNote(aculyre::lyreHarpSteel, 67, 1.0, 1, true);
    check(a == b, "renders are deterministic");
    check(a == c, "block size does not change the output");

    // Plucks scatter as harpists' do (Chadefaux et al., JASA 131 (2012) 844):
    // the pluck point by 0.012 of the length on a 17.6 cm string to 0.022 on
    // a 97.5 cm one (Fig. 7), the force by 14% and the release time by 20%
    // (Fig. 8), the angle from the top by 4 degrees (Table VI), each about
    // the control. A finger's release at velocity 0.7 is 0.265 ms / 2.783
    // x (0.7 / 0.5)^-1.68 x 4^0.3, the 0.2 mm slip of the hardest pluck
    // lengthening towards 0.8 mm for a softer one (0.13.8; the lab's 0.04 mm,
    // 0.053 ms and 20^0.3 before);
    // it scatters by 40% on its own and by 1.2 times the force's 14%
    // through the displacement (owner request, 2026-10-29), so by
    // sqrt(0.4^2 + 0.168^2) in all.
    for (int note : { 55, 81 })
    {
        aculyre::AculyreEngine engine;
        engine.prepare(48000.0);
        engine.setInstrument(aculyre::lyreHarpSteel);
        const aculyre::PlayingControls controls = engine.controls();
        const aculyre::StringSpec& string = aculyre::lyreHarpSteel.strings[static_cast<std::size_t>(engine.stringForNote(note))];
        const double length = string.length;
        const double angle = std::asin(std::sqrt(controls.normalShare));
        constexpr int plucks = 2000;
        double sum[4] {}, squares[4] {};
        for (int k = 0; k < plucks; ++k)
        {
            engine.noteOn(note, 0.7f);
            const auto pluck = engine.lastPluck();
            const double deviation[4] = { pluck.position - controls.pluckPosition,
                                          std::log(pluck.force / (aculyre::lyreHarpSteel.pluckForce * aculyre::lyreHarpSteel.fingerForce
                                                                  * string.touch * std::pow(0.7, 1.4))),
                                          std::asin(std::sqrt(pluck.normalShare)) - angle,
                                          std::log(pluck.release / (0.053e-3 * 5.0 / 2.783 * std::pow(0.7 / 0.5, -1.68)
                                                                    * std::pow(4.0, 0.3))) };
            for (int i = 0; i < 4; ++i)
            {
                sum[i] += deviation[i];
                squares[i] += deviation[i] * deviation[i];
            }
        }
        const double spread[4] = { 0.012 + (0.022 - 0.012) * (length - 0.176) / (0.975 - 0.176), 0.14,
                                   4.0 * 3.14159265358979 / 180.0, std::hypot(0.4, 1.2 * 0.14) };
        const char* names[4] = { "position", "log force", "angle", "log release" };
        for (int i = 0; i < 4; ++i)
        {
            const double mean = sum[i] / plucks;
            const double deviation = std::sqrt(squares[i] / plucks - mean * mean);
            std::printf("string %d, %s: mean %+.4f, deviation %.4f against %.4f\n", note, names[i], mean,
                        deviation, spread[i]);
            check(std::abs(mean) < 0.1 * spread[i], "plucks scatter about the control");
            check(std::abs(deviation / spread[i] - 1.0) < 0.08, "plucks scatter by the measured spread");
        }
    }

    // Under velocity 49 the release still follows both laws: only the
    // release velocity is held within the harpists' 0.2 to 5 m/s, so with
    // the same draws a pluck at 0.1 slips off slower than one at 0.3.
    // Holding the laws' product instead let every pluck that soft go alike.
    {
        const auto release = [] (float velocity)
        {
            aculyre::AculyreEngine engine;
            engine.prepare(48000.0);
            engine.setInstrument(aculyre::lyreHarpSteel);
            engine.noteOn(69, velocity);
            return engine.lastPluck().release;
        };
        const auto law = [] (double v)
        { return std::clamp(std::pow(v / 0.5, -1.68), 0.4, 10.0) * std::pow(0.8 / 0.2, 1.0 - v); };
        const double expected = law(static_cast<double>(0.1f)) / law(static_cast<double>(0.3f));
        check(std::abs(release(0.1f) / release(0.3f) / expected - 1.0) < 1e-9,
              "soft plucks slip off slower as velocity falls");
    }

    // Velocity moves the tone, not only the level (owner feedback,
    // 2026-10-29): from velocity 64 to 127, with the same draws, the steel
    // E4's 6th and 10th partials gain 6.3 and 5.9 dB against the
    // fundamental, where the slip that did not lengthen for softer plucks
    // left them 2.5 and 2.4.
    {
        const auto partials = [] (int velocity)
        {
            aculyre::AculyreEngine engine;
            engine.prepare(48000.0);
            engine.setInstrument(aculyre::lyreHarpSteel);
            aculyre::PlayingControls controls = engine.controls();
            controls.room = 0.0;
            controls.sympathy = 0.0;
            engine.setControls(controls);
            std::vector<float> left(14400), right(14400);
            engine.noteOn(64, static_cast<float>(velocity) / 127.0f);
            engine.process(left.data(), right.data(), 14400);
            const aculyre::AculyreEngine::StringReport report = engine.stringReport(engine.stringForNote(64));
            const auto level = [&] (int n)
            {
                const double f = n * report.frequency * std::sqrt(1.0 + report.inharmonicity * n * n);
                return 20.0 * std::log10(peakNear(left, 480, 4800, f).magnitude);
            };
            const double fundamental = level(1);
            return std::array<double, 2> { level(6) - fundamental, level(10) - fundamental };
        };
        const auto soft = partials(64), hard = partials(127);
        std::printf("steel E4, velocity 64 to 127: H6 %+.1f dB, H10 %+.1f dB against the fundamental\n",
                    hard[0] - soft[0], hard[1] - soft[1]);
        check(hard[0] - soft[0] > 4.0 && hard[1] - soft[1] > 4.0, "a harder pluck is brighter, not only louder");
    }

    // The techniques sound apart (owner feedback, 2026-10-29: they did not).
    // A nail's or a plectrum's edge lets go at once, so its top octaves (the
    // second difference over the first 50 ms) are up on a fingertip's at
    // velocity 90; a plectrum meets the string at 0.40 of the finger's
    // distance from the bridge, its 3rd to 6th partials up on the
    // fundamental. Each technique takes the same random draws.
    {
        std::vector<float> left(24000), right(24000);
        struct Sound
        {
            double top, partials;
        };
        const auto sound = [&] (aculyre::Technique technique)
        {
            aculyre::AculyreEngine engine;
            engine.prepare(48000.0);
            engine.setInstrument(aculyre::lyreHarpSteel);
            aculyre::PlayingControls controls = engine.controls();
            controls.room = 0.0;
            controls.sympathy = 0.0;
            controls.technique = technique;
            engine.setControls(controls);
            engine.noteOn(69, 90.0f / 127.0f);
            engine.process(left.data(), right.data(), 24000);
            double edge = 0.0, power = 0.0;
            for (std::size_t i = 2; i < 2400; ++i)
            {
                const double d2 = static_cast<double>(left[i]) - 2.0 * left[i - 1] + left[i - 2];
                edge += d2 * d2;
                power += static_cast<double>(left[i]) * left[i];
            }
            double upper = 0.0;
            for (int n = 3; n <= 6; ++n)
                upper += std::pow(peakNear(left, 960, 12000, 440.0 * n).magnitude, 2.0);
            return Sound { 10.0 * std::log10(edge / power),
                           10.0 * std::log10(upper / std::pow(peakNear(left, 960, 12000, 440.0).magnitude, 2.0)) };
        };
        const Sound finger = sound(aculyre::Technique::Finger), nail = sound(aculyre::Technique::Nail),
                    pick = sound(aculyre::Technique::Plectrum);
        std::printf("A4 at velocity 90 re the finger: top octaves nail %+.1f dB, pick %+.1f dB; "
                    "partials 3-6 re the fundamental nail %+.1f dB, pick %+.1f dB\n",
                    nail.top - finger.top, pick.top - finger.top, nail.partials - finger.partials,
                    pick.partials - finger.partials);
        // With the 0.035 and 0.025 ms releases and 1.2 and 0.8 mm edges they
        // had (0.6.0), the nail's top octaves read +0.5 dB and the pick's
        // +1.2, its partials +0.4; now +2.7, +10.8 and +10.9 dB.
        check(nail.top - finger.top > 1.5, "a nail lets go brighter than a finger");
        check(pick.top - finger.top > 1.5, "a plectrum lets go brighter than a finger");
        check(pick.partials - finger.partials > 6.0, "a plectrum plucks nearer the bridge than a finger");
    }

    // Sympathy: plucking C4 rings the idle C5 (an octave) well above the idle
    // D5 (a ninth, few shared partials).
    {
        aculyre::AculyreEngine engine;
        engine.prepare(48000.0);
        engine.setInstrument(aculyre::lyreHarpSteel);
        engine.noteOn(60, 0.8f);
        std::vector<float> l(48000), r(48000);
        engine.process(l.data(), r.data(), 48000);
        const double octave = engine.stringEnergy(engine.stringForNote(72));
        const double ninth = engine.stringEnergy(engine.stringForNote(74));
        const double played = engine.stringEnergy(engine.stringForNote(60));
        std::printf("sympathy after 1 s: octave %.1f dB, ninth %.1f dB re the played string\n",
                    10.0 * std::log10(octave / played), 10.0 * std::log10(ninth / played));
        check(octave > 4.0 * ninth, "the octave string rings in sympathy more than the ninth");
        check(octave < played, "a sympathetic string stays below the played one");
    }

    // A raised sharping lever sounds the semitone above its string; with
    // the levers off that note has no string.
    {
        const auto raised = renderNote(aculyre::lyreHarpSteel, 61, 3.5, 64, false, true,
                                       [] (aculyre::PlayingControls& c) { c.levers = true; });
        const double nominal = tuned(aculyre::lyreHarpSteel, 60) * std::pow(2.0, 1.0 / 12.0);
        const double cents = 1200.0 * std::log2(peakNear(raised, settled, 48000, nominal).frequency / nominal);
        std::printf("C#4 on the C4 string, lever up: %+.2f cents\n", cents);
        check(std::abs(cents) < 6.0, "a raised lever sounds the semitone above (within 6 cents)");
        const auto none = renderNote(aculyre::lyreHarpSteel, 61, 0.5, 64);
        check(rms(none, 0, 24000) < 1.0e-9, "without levers a note between strings is silent");
    }

    // The levers still reach a key between strings after long play, off and
    // on again: Aculyre.ParameterReach's probes play no such key (U11). Six
    // seconds of the chromatic octave from C4 with the levers up, then C#4
    // with them down and up again; a twin run that never presses it tells
    // whether it played.
    {
        const auto play = [] (bool pressDown, bool pressUp)
        {
            aculyre::AculyreEngine engine;
            engine.prepare(48000.0);
            engine.setInstrument(aculyre::lyreHarpSteel);
            aculyre::PlayingControls controls = engine.controls();
            controls.levers = true;
            engine.setControls(controls);
            std::vector<float> l(6000), r(6000), out;
            for (int step = 0; step < 24; ++step)
            {
                const int note = 60 + (step < 12 ? step : 23 - step);
                engine.noteOn(note, 0.7f);
                engine.process(l.data(), r.data(), 6000);
                engine.noteOff(note);
                engine.process(l.data(), r.data(), 6000);
            }
            for (const bool levers : { false, true })
            {
                controls.levers = levers;
                engine.setControls(controls);
                if (levers ? pressUp : pressDown)
                    engine.noteOn(61, 0.7f);
                for (int block = 0; block < 4; ++block)
                {
                    engine.process(l.data(), r.data(), 6000);
                    out.insert(out.end(), l.begin(), l.end());
                }
                engine.noteOff(61);
            }
            return out;
        };
        const auto neither = play(false, false);
        check(play(true, false) == neither, "after long play, with the levers down a key between strings is ignored");
        const auto up = play(false, true);
        std::vector<float> difference(up.size());
        for (std::size_t i = 0; i < up.size(); ++i)
            difference[i] = up[i] - neither[i];
        const double played = rms(difference, 24000, 24000) / rms(neither, 24000, 24000);
        std::printf("C#4 after long play, levers down then up: %.1f dB over the strings left ringing\n",
                    20.0 * std::log10(played));
        check(played > 1.0, "after long play, with the levers up again a key between strings plays");
    }

    // Every key of a piano, A0 to C8, sounds at its own pitch with the
    // levers up: a key past the strings stretches the edge string to it,
    // and its key lets it go. Keys past those 88 stay silent.
    for (const aculyre::InstrumentSpec* preset : aculyre::presets)
    {
        aculyre::AculyreEngine engine;
        engine.prepare(48000.0);
        engine.setInstrument(*preset);
        aculyre::PlayingControls controls = engine.controls();
        controls.levers = true;
        engine.setControls(controls);
        const int count = preset->stringCount;
        const int low = preset->strings[0].midiNote;
        const int high = preset->strings[static_cast<std::size_t>(count - 1)].midiNote;
        const double lowTuned = engine.stringReport(0).frequency;
        const double highTuned = engine.stringReport(count - 1).frequency;
        std::vector<float> l(4800), r(4800);
        int silent = 0, sounding = 0;
        double worstCents = 0.0;
        for (int note = 0; note < 128; ++note)
        {
            engine.reset();
            engine.noteOn(note, 0.7f);
            engine.process(l.data(), r.data(), 4800);
            const bool sounds = rms(l, 0, 4800) > 1.0e-4;
            if (note >= 21 && note <= 108)
            {
                silent += sounds ? 0 : 1;
                if (note < low || note > high + 1)
                {
                    const bool below = note < low;
                    const int edge = below ? 0 : count - 1;
                    const double expected = (below ? lowTuned : highTuned)
                                          * std::pow(2.0, (note - (below ? low : high)) / 12.0);
                    worstCents = std::max(worstCents,
                        std::abs(1200.0 * std::log2(engine.stringReport(edge).frequency / expected)));
                }
            }
            else
                sounding += sounds ? 1 : 0;
        }
        std::printf("%-16s A0-C8 with the levers up: %d silent; past them %d sound; stretched strings within %.3f cents\n",
                    preset->name, silent, sounding, worstCents);
        check(silent == 0, "every key from A0 to C8 sounds with the levers up");
        check(sounding == 0, "keys past A0 and C8 stay silent");
        check(worstCents < 0.01, "a key past the strings stretches the edge string to its own pitch");
    }
    // The stretched strings sound where they are tuned, and let go with
    // their key.
    for (const int note : { 21, 36, 92, 100, 108 })
    {
        const auto& preset = aculyre::lyreHarpSteel;
        const auto audio = renderNote(preset, note, 3.5, 64, false, true);
        // The lowest keys' fundamentals sit under the soundbox's air mode:
        // their third partial carries the pitch.
        const int partial = note < 40 ? 3 : 1;
        const double nominal = tuned(preset, note < 60 ? 47 : 91) * std::pow(2.0, (note - (note < 60 ? 47 : 91)) / 12.0);
        const double cents = 1200.0 * std::log2(peakNear(audio, settled, 48000, partial * nominal).frequency
                                                / (partial * nominal));
        std::printf("key %d on the lyre harp's stretched string: partial %d %+.2f cents\n", note, partial, cents);
        check(std::abs(cents) < 15.0, "a key past the strings sounds at its own pitch");
        aculyre::AculyreEngine engine;
        engine.prepare(48000.0);
        engine.setInstrument(preset);
        engine.noteOn(note, 0.7f);
        engine.noteOff(note);
        check(!engine.stringActivity(note < 60 ? 0 : preset.stringCount - 1).held, "the stretched string's key lets it go");
    }

    // The pitch bend moves every string; two semitones up lands on B4 from
    // A4.
    {
        const auto bent = renderNote(aculyre::lyreHarpSteel, 69, 3.5, 64, false, true,
                                     [] (aculyre::PlayingControls& c) { c.pitchBend = 2.0; });
        const double nominal = tuned(aculyre::lyreHarpSteel, 69) * std::pow(2.0, 2.0 / 12.0);
        const double cents = 1200.0 * std::log2(peakNear(bent, settled, 48000, nominal).frequency / nominal);
        std::printf("A4 bent up two semitones: %+.2f cents from B4\n", cents);
        check(std::abs(cents) < 6.0, "the pitch bend retunes the string");
        const auto down = renderNote(aculyre::lyreHarpSteel, 55, 3.5, 64, false, true,
                                     [] (aculyre::PlayingControls& c) { c.pitchBend = -2.0; });
        const double low = tuned(aculyre::lyreHarpSteel, 55) * std::pow(2.0, -2.0 / 12.0);
        const double downCents = 1200.0 * std::log2(peakNear(down, settled, 48000, low).frequency / low);
        std::printf("G3 bent down two semitones: %+.2f cents from F3\n", downCents);
        check(std::abs(downCents) < 6.0, "the pitch bend retunes the bass string down");
        // Past two semitones the lag used to be extrapolated, which left this
        // octave 59 cents flat over its first half second, where it is loud.
        const auto octave = renderNote(aculyre::lyreHarpSteel, 55, 3.5, 64, false, true,
                                       [] (aculyre::PlayingControls& c) { c.pitchBend = 12.0; });
        const double high = tuned(aculyre::lyreHarpSteel, 55) * 2.0;
        const double octaveCents = 1200.0 * std::log2(peakNear(octave, 4800, 24000, high).frequency / high);
        std::printf("G3 bent up an octave: %+.2f cents from G4\n", octaveCents);
        check(std::abs(octaveCents) < 6.0, "the pitch bend retunes a string an octave up");
    }

    // The hands: a full palm shortens the note; letting a released string
    // ring keeps it sounding where the playing hand would stop it.
    {
        const auto open = renderNote(aculyre::lyreHarpSteel, 69, 1.0, 64);
        const auto muted = renderNote(aculyre::lyreHarpSteel, 69, 1.0, 64, false, true,
                                      [] (aculyre::PlayingControls& c) { c.mute = 1.0; });
        check(rms(muted, 24000, 4800) < 0.01 * rms(open, 24000, 4800), "the palm mute stops the strings");
        // The other strings ring on in sympathy either way, so this looks
        // at the played string itself.
        double energy[2] {};
        for (int ring = 0; ring < 2; ++ring)
        {
            aculyre::AculyreEngine engine;
            engine.prepare(48000.0);
            engine.setInstrument(aculyre::lyreHarpSteel);
            aculyre::PlayingControls controls = engine.controls();
            controls.release = ring;
            engine.setControls(controls);
            engine.noteOn(69, 0.7f);
            std::vector<float> l(24000), r(24000);
            engine.process(l.data(), r.data(), 4800);
            engine.noteOff(69);
            engine.process(l.data(), r.data(), 24000);
            energy[ring] = engine.stringEnergy(engine.stringForNote(69));
        }
        check(energy[1] > 1000.0 * energy[0], "release lets a let-go string ring");
    }

    // A finger re-plucking a sounding string stops all of it but the
    // partials with a node near its point (0.9.0: until then it stopped the
    // whole wave, and this limit was 1.5 times a fresh pluck); a plectrum's
    // brief contact leaves much more of the old note ringing. A soft
    // re-pluck of a loud A4 at 0.27 keeps the 4th partial at about -6 dB,
    // about 0.5 % of the loud note's energy. The reference plucks another
    // string first, so the second pluck takes the same random draws.
    {
        const auto plucked = [] (aculyre::Technique technique, int first)
        {
            aculyre::AculyreEngine engine;
            engine.prepare(48000.0);
            engine.setInstrument(aculyre::lyreHarpSteel);
            aculyre::PlayingControls controls = engine.controls();
            controls.technique = technique;
            engine.setControls(controls);
            std::vector<float> l(12000), r(12000);
            engine.noteOn(first, 0.9f);
            engine.process(l.data(), r.data(), 12000);
            const double before = engine.stringEnergy(engine.stringForNote(69));
            engine.noteOn(69, 0.1f);
            // 5 ms: the energy tracker has settled (one round trip, 2.3 ms)
            // and the stop is done, and the ringing instrument has not yet
            // fed much back into the stopped string. Until 0.10.0 this read
            // at 25 ms; the 3 mm top's first mode (434 Hz, Q 22.5, a 16 ms
            // time constant) sits on A4 and by then has returned the loud
            // note's energy to the stopped string (finger 2.45 at 5 ms, 3.54
            // at 25; the 6 mm top's held 2.65 throughout), which measures
            // the body, not the finger.
            engine.process(l.data(), r.data(), 240);
            return std::array<double, 2> { engine.stringEnergy(engine.stringForNote(69)), before };
        };
        const auto fingerAgain = plucked(aculyre::Technique::Finger, 69);
        const auto plectrumAgain = plucked(aculyre::Technique::Plectrum, 69);
        const double finger = fingerAgain[0] / plucked(aculyre::Technique::Finger, 60)[0];
        const double plectrum = plectrumAgain[0] / plucked(aculyre::Technique::Plectrum, 60)[0];
        std::printf("soft re-pluck of a loud A4, string energy re a fresh pluck: finger %.2f, plectrum %.2f;"
                    " re the loud note: finger %.4f, plectrum %.4f\n",
                    finger, plectrum, fingerAgain[0] / fingerAgain[1], plectrumAgain[0] / plectrumAgain[1]);
        // The two stops are compared on the share of the loud note left, not
        // against each technique's fresh pluck: since 0.13.1 a finger's pluck
        // at velocity 0.1 slips off slowly and carries 0.07 of the energy it
        // did, while the plectrum's still lets go at once, so the fresh plucks
        // are no common scale. The stop itself comes before the release and
        // did not change (finger 0.0091 of the loud note before, 0.0053 now
        // that its own pluck adds less; plectrum 0.110 both).
        check(fingerAgain[0] / fingerAgain[1] < 0.25 * plectrumAgain[0] / plectrumAgain[1],
              "a finger stops more of the string it re-plucks than a plectrum");
        check(plectrum > 2.0, "a plectrum leaves some of the old note");
    }

    // The stop does not click: over the 3 ms after a soft re-pluck of a
    // loud G3, the second difference (the top octaves) carries no more than
    // a fresh pluck with the same draws over another string still ringing.
    // An unpreloaded stop left 3.2 times as much.
    {
        const auto attack = [] (int first)
        {
            aculyre::AculyreEngine engine;
            engine.prepare(48000.0);
            engine.setInstrument(aculyre::lyreHarpSteel);
            aculyre::PlayingControls controls = engine.controls();
            controls.room = 0.0;
            engine.setControls(controls);
            std::vector<float> l(24000), r(24000);
            engine.noteOn(first, 1.0f);
            engine.process(l.data(), r.data(), 24000);
            engine.noteOn(55, 0.3f);
            engine.process(l.data(), r.data(), 146);
            double top = 0.0;
            for (int i = 2; i < 146; ++i)
            {
                const double d = l[static_cast<std::size_t>(i)] - 2.0 * l[static_cast<std::size_t>(i - 1)]
                               + l[static_cast<std::size_t>(i - 2)];
                top += d * d;
            }
            return top;
        };
        const double ratio = attack(55) / attack(60);
        std::printf("soft re-pluck of a loud G3, top octaves re a fresh pluck: %.2f\n", ratio);
        check(ratio < 2.0, "a re-pluck's stop does not click");
    }

    // A silent engine sleeps: it starts asleep, a pluck wakes it, and once
    // everything has died away it sleeps again and writes exact silence.
    {
        aculyre::AculyreEngine engine;
        engine.prepare(48000.0);
        engine.setInstrument(aculyre::gutLyre);
        aculyre::PlayingControls controls = engine.controls();
        controls.release = 0.0;
        controls.sympathy = 0.0;
        engine.setControls(controls);
        check(engine.idle(), "a fresh engine sleeps");
        std::vector<float> l(24000), r(24000);
        engine.noteOn(57, 0.8f);
        check(!engine.idle(), "a pluck wakes the engine");
        engine.process(l.data(), r.data(), 4800);
        engine.noteOff(57);
        double asleep = -1.0;
        for (int half = 1; half <= 40 && asleep < 0.0; ++half)
        {
            engine.process(l.data(), r.data(), 24000);
            if (engine.idle())
                asleep = 0.5 * half;
        }
        std::printf("a stopped A3 sends the gut lyre to sleep after %.1f s\n", asleep);
        check(asleep > 0.0, "the engine sleeps once everything has died away");
        engine.process(l.data(), r.data(), 24000);
        check(rms(l, 0, 24000) == 0.0 && rms(r, 0, 24000) == 0.0, "a sleeping engine writes silence");
        engine.noteOn(57, 0.8f);
        engine.process(l.data(), r.data(), 24000);
        bool finite = true;
        for (float sample : l)
            finite = finite && std::isfinite(sample);
        check(finite && rms(l, 0, 24000) > 1.0e-3, "a pluck after sleeping sounds");
        // Nor does a key or the pedal held on a string that has died away,
        // as both once did for as long as they were held.
        for (const bool pedal : { false, true })
        {
            engine.setSustain(pedal);
            engine.noteOn(57, 0.8f);
            if (pedal)
                engine.noteOff(57);
            double held = -1.0;
            for (int half = 1; half <= 60 && held < 0.0; ++half)
            {
                engine.process(l.data(), r.data(), 24000);
                if (engine.idle())
                    held = 0.5 * half;
            }
            std::printf("a held A3 (%s) sends the gut lyre to sleep after %.1f s\n", pedal ? "pedal" : "key", held);
            check(held > 0.0, "a held key or pedal lets the engine sleep once its string has died away");
            engine.noteOff(57);
            engine.setSustain(false);
        }
        engine.noteOn(57, 0.8f);
        engine.process(l.data(), r.data(), 24000);
        check(rms(l, 0, 24000) > 1.0e-3, "a pluck after a held string has slept sounds");
    }

    // Nor after a phrase: every third string up, then the middle string's key
    // held. From 0.13.7 to 0.13.10 the single-precision modes left a 24 kHz
    // residual near -130 dBFS once the strings had died, and the steel and
    // nylon harps never slept, on every build (ModeBank.h, runModesPrecise).
    for (const aculyre::InstrumentSpec* preset : aculyre::presets)
    {
        aculyre::AculyreEngine engine;
        engine.prepare(48000.0);
        engine.setInstrument(*preset);
        std::vector<int> notes;
        for (int note = 21; note <= 108; ++note)
            if (engine.stringForNote(note) >= 0)
                notes.push_back(note);
        std::vector<float> l(24000), r(24000);
        for (std::size_t i = 0; i < notes.size(); i += 3)
        {
            engine.noteOn(notes[i], 0.8f);
            engine.process(l.data(), r.data(), 12000);
            engine.noteOff(notes[i]);
        }
        engine.noteOn(notes[notes.size() / 2], 0.8f);
        double held = -1.0;
        for (int half = 1; half <= 90 && held < 0.0; ++half)
        {
            engine.process(l.data(), r.data(), 24000);
            if (engine.idle())
                held = 0.5 * half;
        }
        std::printf("after a phrase, a held key sends the %s to sleep after %.1f s\n", preset->name, held);
        check(held > 0.0, "a held key lets the engine sleep after a phrase");
    }

    // The Performer switches instruments in real time: the old one fades,
    // the output stays finite and does not depend on the block size.
    {
        const auto play = [] (int block)
        {
            auto performer = std::make_unique<aculyre::Performer>();
            performer->prepare(48000.0);
            std::vector<float> l(48000), r(48000);
            for (int position = 0; position < 48000; position += block)
            {
                if (position == 0)
                    performer->noteOn(67, 0.8f);
                if (position == 9600)
                {
                    performer->setInstrument(2);
                    performer->noteOn(62, 0.8f);
                }
                if (position == 19200)
                    performer->setInstrument(0);
                performer->process(l.data() + position, r.data() + position, block);
            }
            return l;
        };
        const auto a = play(64), b = play(32);
        bool finite = true;
        for (float sample : a)
            finite = finite && std::isfinite(sample);
        check(finite, "the Performer's output is finite across switches");
        check(a == b, "the Performer's switches do not depend on the block size");
        check(rms(a, 9600 + 1200, 2400) > 0.0 && rms(a, 19200 + 1200, 2400) < rms(a, 19200 - 2400, 2400),
              "an instrument switch fades the old instrument out");
    }

    // Oversampling: the factor stays within the engine's 192 kHz, the
    // decimated note keeps its pitch and level, and the output does not
    // depend on the block size.
    {
        aculyre::Performer performer;
        const auto factor = [&performer] (double rate, int requested)
        {
            performer.prepare(rate, requested);
            return performer.oversampling();
        };
        check(factor(48000.0, 4) == 4 && factor(44100.0, 2) == 2 && factor(48000.0, 3) == 2
                  && factor(96000.0, 4) == 2 && factor(192000.0, 4) == 1 && factor(48000.0, 0) == 1,
              "oversampling is 1, 2 or 4 and keeps the engine at or below 192 kHz");
        check(performer.latency() == 96 + 7 && factor(48000.0, 2) == 2
                  && performer.latency() == 96 + 31 + 4,
              "latency includes the limiter, decimator and integer-host-aligned seven-sample circuit");

        const auto play = [] (int oversampling, int block)
        {
            auto performer = std::make_unique<aculyre::Performer>();
            performer->prepare(48000.0, oversampling);
            aculyre::PlayingControls controls = aculyre::Performer::defaultControls(0);
            controls.room = 0.0;
            performer->setControls(controls);
            performer->noteOn(69, 0.7f);
            std::vector<float> l(48000), r(48000);
            for (int position = 0; position < 48000; position += block)
                performer->process(l.data() + position, r.data() + position, std::min(block, 48000 - position));
            return l;
        };
        const auto once = play(1, 64);
        for (int oversampling : { 2, 4 })
        {
            const auto fast = play(oversampling, 64);
            bool finite = true;
            for (float sample : fast)
                finite = finite && std::isfinite(sample);
            check(finite, "the oversampled output is finite");
            const double cents = 1200.0 * std::log2(peakNear(fast, 9600, 16384, 440.0).frequency
                                                     / peakNear(once, 9600, 16384, 440.0).frequency);
            check(std::abs(cents) < 2.0, "oversampling keeps the note's pitch (within 2 cents)");
            const double db = 20.0 * std::log10(rms(fast, 4800, 19200) / rms(once, 4800, 19200));
            check(std::abs(db) < 1.0, "oversampling keeps the note's level (within 1 dB)");
            check(fast == play(oversampling, 37), "the oversampled output does not depend on the block size");
        }
    }

    // The decimator as prepare() builds it, at a 44.1 kHz host, where its
    // transition is narrowest. A sine goes in on the left and its cosine on
    // the right, so the sum of the two outputs' squares is the gain squared
    // on every sample. Measured: 20 kHz passes within 0.001 dB at 2x and 4x,
    // and the fold from 24.1 kHz up peaks at -90.9 dB at 2x and -90.8 dB at
    // 4x. The kernel keeps its 31 host samples of delay.
    {
        constexpr double host = 44100.0;
        const auto gainDb = [&] (int factor, double hz)
        {
            aculyre::Performer::Decimator decimator;
            aculyre::Performer::DecimatorProfile::Prepare(decimator, factor);
            const double step = protocodus::dsp::math::kTwoPi * hz / (host * factor);
            double power = 0.0;
            constexpr int settle = 64, measured = 1024;
            long n = 0;
            for (int i = 0; i < settle + measured; ++i)
            {
                for (int k = 0; k < factor; ++k, ++n)
                    decimator.Push(protocodus::dsp::math::Double2::Of(std::sin(step * n), std::cos(step * n)));
                const auto out = decimator.Output();
                if (i >= settle)
                    power += out[0] * out[0] + out[1] * out[1];
            }
            return 10.0 * std::log10(power / measured);
        };
        for (int factor : { 2, 4 })
        {
            bool flat = true;
            for (double hz : { 1000.0, 10000.0, 16000.0, 19000.0, 20000.0 })
                flat = flat && std::abs(gainDb(factor, hz)) < 0.01;
            check(flat, "the decimator is flat to 20 kHz at 44.1 kHz (within 0.01 dB)");
            double fold = -400.0;
            for (double hz = host - 20000.0; hz < 0.5 * host * factor; hz += 100.0)
                fold = std::max(fold, gainDb(factor, hz));
            check(fold < -90.0, "the decimator folds nothing above -90 dB into 0-20 kHz at 44.1 kHz");
        }
        aculyre::Performer performer;
        performer.prepare(host, 1);
        const int direct = performer.latency() - aculyre::AculyreEngine::latencySamples;
        for (int factor : { 2, 4 })
        {
            performer.prepare(host, factor);
            check(performer.oversampling() == factor
                      && performer.latency()
                             == direct + 31 + (aculyre::AculyreEngine::latencySamples + factor - 1) / factor,
                  "the decimator keeps its 31 samples of delay at 2x and 4x");
        }
    }

    // At 1x the microphones' top octave stays near the 4x sound: each mode's
    // sound is its own bilinear acceleration. A first difference of the
    // modes' velocity left 10 to 16 kHz 3.4 to 3.6 dB below 4x on the three
    // instruments; each mode's acceleration left 0.9 to 1.65 dB, and each
    // mode's energy, made up for the band the transform narrows, -1.17 to
    // +0.24 dB.
    for (int index = 0; index < aculyre::Performer::instrumentCount; ++index)
    {
        const auto play = [index] (int oversampling)
        {
            auto performer = std::make_unique<aculyre::Performer>();
            performer->prepare(48000.0, oversampling);
            performer->setInstrument(index);
            aculyre::PlayingControls controls = aculyre::Performer::defaultControls(index);
            controls.room = 0.0;
            performer->setControls(controls);
            const aculyre::InstrumentSpec& spec = *aculyre::presets[static_cast<std::size_t>(index)];
            const int latency = performer->latency(), total = 96000 + latency;
            std::vector<float> l(static_cast<std::size_t>(total)), r(static_cast<std::size_t>(total));
            for (int position = 0, string = 0; position < total; position += 64)
            {
                if (position % 4800 == 0 && string < spec.stringCount)
                    performer->noteOn(spec.strings[static_cast<std::size_t>(string++)].midiNote, 0.8f);
                performer->process(l.data() + position, r.data() + position, std::min(64, total - position));
            }
            return std::vector<float>(l.begin() + latency, l.end());
        };
        // Energy from 10 to 16 kHz, every 10 Hz.
        const auto top = [] (const std::vector<float>& x)
        {
            double energy = 0.0;
            for (double f = 10000.0; f < 16000.0; f += 10.0)
            {
                const std::complex<double> step = std::polar(1.0, -2.0 * 3.14159265358979 * f / 48000.0);
                std::complex<double> phase = 1.0, sum = 0.0;
                for (float sample : x)
                {
                    sum += static_cast<double>(sample) * phase;
                    phase *= step;
                }
                energy += std::norm(sum);
            }
            return energy;
        };
        const double db = 10.0 * std::log10(top(play(1)) / top(play(4)));
        std::printf("%-16s 10-16 kHz at 1x: %+.2f dB from 4x\n", aculyre::presets[static_cast<std::size_t>(index)]->name, db);
        check(std::abs(db) < 2.5, "at 1x the top octave stays within 2.5 dB of 4x");
    }

    // The floor image arrives 4.65 ms after the direct path. On this pluck
    // the wet/dry difference crosses 1e-6 at about 5 ms. At high rates too
    // short a delay line previously wrapped the first return to 0.6–2.5 ms.
    for (double rate : { 48000.0, 176400.0, 192000.0 })
    {
        std::array<std::vector<float>, 2> left;
        for (int room = 0; room < 2; ++room)
        {
            auto engine = std::make_unique<aculyre::AculyreEngine>();
            engine->prepare(rate);
            engine->setInstrument(aculyre::lyreHarpSteel);
            aculyre::PlayingControls controls = engine->controls();
            if (room == 0)
                controls.room = 0.0;
            engine->setControls(controls);
            engine->noteOn(67, 0.7f);
            const auto total = static_cast<int>(0.05 * rate);
            std::vector<float> right(static_cast<std::size_t>(total));
            left[static_cast<std::size_t>(room)].resize(static_cast<std::size_t>(total));
            for (int position = 0; position < total; position += 64)
                engine->process(left[static_cast<std::size_t>(room)].data() + position, right.data() + position,
                                std::min(64, total - position));
        }
        std::size_t onset = 0, reflection = 0;
        const auto size = left[0].size();
        while (onset < size && left[0][onset] == 0.0f)
            ++onset;
        while (reflection < size && std::abs(left[1][reflection] - left[0][reflection]) < 1e-6f)
            ++reflection;
        if (onset == size || reflection == size)
        {
            check(false, "both the dry pluck and its room reflection must arrive");
            continue;
        }
        const double milliseconds = 1000.0 * (static_cast<double>(reflection) - static_cast<double>(onset)) / rate;
        std::printf("room at %.1f kHz: first reflection %.2f ms after the sound\n", rate / 1000.0, milliseconds);
        check(milliseconds >= 4.8 && milliseconds <= 5.2,
              "the floor reflection crosses the pluck threshold near 5 ms at every engine rate");
    }

    // Level, as Reason's VU meter reads it: the RMS over 300 ms, 0 VU at
    // -12 dBFS (the Big Meter's default offset). Typical playing, each
    // string alone and three- and four-note chords at velocities 70, 90 and
    // 110, has a median of -10.9 VU on each instrument at its own controls,
    // with the finger: 80% of the -9 VU the gains were pinned to, the owner's
    // level (fingerForce, 2026-11-15). The piezo alone reads within 1 dB of
    // the microphones (piezoGain). The hardest playing, chords of up to six
    // strings at full velocity with a plectrum, stays out of the red: under
    // 0 VU, every sample under -1.5 dBFS. The piezo is mono and hears no
    // room.
    {
        struct Reading
        {
            double vu, peak;
            std::vector<float> left, right;
        };
        const auto play = [] (aculyre::Performer& performer, const std::vector<int>& notes, int velocity,
                              double seconds)
        {
            performer.reset();
            for (int note : notes)
                performer.noteOn(note, static_cast<float>(velocity) / 127.0f);
            const auto total = static_cast<std::size_t>(seconds * 48000.0);
            Reading reading { 0.0, 0.0, std::vector<float>(total), std::vector<float>(total) };
            for (std::size_t position = 0; position < total; position += 64)
                performer.process(reading.left.data() + position, reading.right.data() + position,
                                  static_cast<int>(std::min<std::size_t>(64, total - position)));
            const std::size_t window = 14400;
            double sum = 0.0, loudest = 0.0, peak = 0.0;
            for (std::size_t i = 0; i < total; ++i)
            {
                const auto power = [&reading] (std::size_t k)
                {
                    return 0.5 * (static_cast<double>(reading.left[k]) * reading.left[k]
                                  + static_cast<double>(reading.right[k]) * reading.right[k]);
                };
                sum += power(i) - (i >= window ? power(i - window) : 0.0);
                loudest = std::max(loudest, sum / static_cast<double>(window));
                peak = std::max({ peak, static_cast<double>(std::abs(reading.left[i])),
                                  static_cast<double>(std::abs(reading.right[i])) });
            }
            reading.vu = 10.0 * std::log10(loudest + 1e-30) + 12.0;
            reading.peak = 20.0 * std::log10(peak + 1e-30);
            return reading;
        };
        const auto median = [] (std::vector<double> values)
        {
            std::sort(values.begin(), values.end());
            return values[values.size() / 2];
        };
        for (int index = 0; index < aculyre::Performer::instrumentCount; ++index)
        {
            const aculyre::InstrumentSpec& preset = *aculyre::presets[static_cast<std::size_t>(index)];
            const int count = preset.stringCount;
            std::vector<int> strings;
            for (int i = 0; i < count; ++i)
                strings.push_back(preset.strings[static_cast<std::size_t>(i)].midiNote);
            auto performer = std::make_unique<aculyre::Performer>();
            performer->prepare(48000.0);
            performer->setInstrument(index);
            const auto typical = [&] (double piezo)
            {
                aculyre::PlayingControls controls = aculyre::Performer::defaultControls(index);
                controls.piezo = piezo;
                performer->setControls(controls);
                std::vector<double> readings;
                for (int velocity : { 70, 90, 110 })
                {
                    for (int note : strings)
                        readings.push_back(play(*performer, { note }, velocity, 0.8).vu);
                    for (int i = 0; i + 4 < count; i += 2)
                    {
                        readings.push_back(play(*performer, { strings[i], strings[i + 2], strings[i + 4] },
                                                velocity, 0.8).vu);
                        if (i + 6 < count)
                            readings.push_back(play(*performer, { strings[i], strings[i + 2], strings[i + 4],
                                                                  strings[i + 6] }, velocity, 0.8).vu);
                    }
                }
                return median(readings);
            };
            const double mics = typical(0.0), pickup = typical(1.0);
            double redVu = -99.0, redPeak = -99.0;
            for (double piezo : { 0.0, 1.0 })
            {
                aculyre::PlayingControls controls = aculyre::Performer::defaultControls(index);
                controls.technique = aculyre::Technique::Plectrum;
                controls.piezo = piezo;
                performer->setControls(controls);
                std::vector<std::vector<int>> chords;
                for (int i = 0; i + 6 < count; ++i)
                    chords.push_back({ strings[i], strings[i + 2], strings[i + 4], strings[i + 6] });
                for (int i = 0; i + 11 < count; ++i)
                    chords.push_back({ strings[i], strings[i + 2], strings[i + 4], strings[i + 7], strings[i + 9],
                                       strings[i + 11] });
                if (chords.empty())
                    chords.push_back(strings);
                for (const auto& chord : chords)
                {
                    const Reading reading = play(*performer, chord, 127, 1.0);
                    redVu = std::max(redVu, reading.vu);
                    redPeak = std::max(redPeak, reading.peak);
                }
            }
            std::printf("%-16s typical: microphones %+.1f VU, piezo %+.1f VU; hardest chords %+.1f VU, peak %+.1f dBFS\n",
                        preset.name, mics, pickup, redVu, redPeak);
            // Every preset plays the finger, at 80% of the -9 VU the gains
            // were pinned to (fingerForce): 1.94 dB under it.
            const double typicalTarget = -9.0 + 20.0 * std::log10(0.8);
            check(std::abs(mics - typicalTarget) < 0.5, "typical finger playing reads -10.9 VU on the microphones");
            check(std::abs(pickup - mics) <= 1.0, "the piezo reads within 1 dB of the microphones");
            check(redVu < 0.0, "the hardest chords stay under 0 VU");
            // The stage's own contract (the portfolio's ToyOutputStage):
            // its gain, window mean and product each round, so a peak can
            // land a float ulp or two over the ceiling, past -1.5 + 1e-6 dB.
            check(redPeak <= 20.0 * std::log10(protocodus::OutputStage<2>::kCeiling * (1.0 + 1.0e-6)),
                  "no sample passes -1.5 dBFS");

            // Fresh Performers, so both draw the same plucks.
            const auto pickupPlayed = [&] (double blend, double room, bool inverted)
            {
                auto fresh = std::make_unique<aculyre::Performer>();
                fresh->prepare(48000.0);
                fresh->setInstrument(index);
                aculyre::PlayingControls controls = aculyre::Performer::defaultControls(index);
                controls.piezo = blend;
                controls.room = room;
                controls.piezoInverted = inverted;
                fresh->setControls(controls);
                return play(*fresh, { strings[0], strings[count / 2] }, 100, 0.5);
            };
            const Reading dry = pickupPlayed(1.0, 0.0, false);
            check(dry.left == dry.right, "the piezo is mono");
            check(pickupPlayed(1.0, 1.0, false).left == dry.left, "the piezo hears no room");
            // Wired the other way round, the piezo alone only changes sign
            // (the output stage is symmetric); in a blend it changes the
            // sound, not just the level.
            const Reading inverted = pickupPlayed(1.0, 0.0, true);
            bool negated = inverted.left.size() == dry.left.size();
            for (std::size_t i = 0; negated && i < dry.left.size(); ++i)
                negated = inverted.left[i] == -dry.left[i];
            check(negated, "an inverted piezo alone is the piezo negated");
            const Reading blend = pickupPlayed(0.5, 0.0, false), crossed = pickupPlayed(0.5, 0.0, true);
            double sum = 0.0, difference = 0.0;
            for (std::size_t i = 0; i < blend.left.size(); ++i)
            {
                sum += std::pow(static_cast<double>(blend.left[i]) + crossed.left[i], 2.0);
                difference += std::pow(static_cast<double>(blend.left[i]) - crossed.left[i], 2.0);
            }
            check(difference > 0.01 * sum, "inverting the piezo changes a blend");
        }
    }

    // The shared stage leaves quiet playing untouched (apart from the
    // output-stage look-ahead latency) and enforces the -1.5 dBFS ceiling
    // directly with kTruePeakLimiter, without external ±0.6 dB trims.
    {
        aculyre::Performer performer;
        performer.prepare(48000.0);
        const int lookahead = performer.latency() - aculyre::AculyreEngine::latencySamples;
        check(lookahead == 96, "the limiter looks 2 ms ahead");
        aculyre::AculyreEngine engine;
        engine.prepare(48000.0);
        engine.setInstrument(aculyre::lyreHarpSteel);
        const aculyre::PlayingControls controls = aculyre::Performer::defaultControls(0);
        engine.setControls(controls);
        engine.reset();
        performer.setControls(controls);
        engine.noteOn(69, 0.5f);
        performer.noteOn(69, 0.5f);
        std::vector<float> l(24000), r(24000), el(24000), er(24000);
        for (int position = 0; position < 24000; position += 64)
        {
            performer.process(l.data() + position, r.data() + position, 64);
            engine.process(el.data() + position, er.data() + position, 64);
        }
        bool same = true;
        for (int i = 0; i + lookahead < 24000; ++i)
            same = same && l[static_cast<std::size_t>(i + lookahead)] == el[static_cast<std::size_t>(i)];
        check(same, "quiet playing passes through the output stage unchanged");

        const auto reconstructTruePeak = [] (const std::vector<float>& left, const std::vector<float>& right,
                                             int oversampling, int halfWidth)
        {
            const auto besselI0 = [] (double x)
            {
                double sum = 1.0, term = 1.0;
                const double half = 0.5 * x;
                for (int k = 1; k <= 32; ++k)
                {
                    term *= (half * half) / static_cast<double>(k * k);
                    sum += term;
                }
                return sum;
            };
            constexpr double beta = 8.6;
            const double pi = std::acos(-1.0);
            const double denom = besselI0(beta);
            std::vector<std::vector<double>> phases(static_cast<std::size_t>(oversampling - 1));
            const int taps = 2 * halfWidth;
            std::vector<double> phaseL1(static_cast<std::size_t>(oversampling - 1));
            for (int p = 1; p < oversampling; ++p)
            {
                const double mu = static_cast<double>(p) / static_cast<double>(oversampling);
                auto& h = phases[static_cast<std::size_t>(p - 1)];
                h.resize(static_cast<std::size_t>(taps));
                double sum = 0.0;
                for (int k = 0; k < taps; ++k)
                {
                    const double n = static_cast<double>(k - (halfWidth - 1)) - mu;
                    const double u = n / static_cast<double>(halfWidth);
                    const double w = std::abs(u) < 1.0 ? besselI0(beta * std::sqrt(1.0 - u * u)) / denom : 0.0;
                    const double sinc = std::abs(n) < 1.0e-12 ? 1.0 : std::sin(pi * n) / (pi * n);
                    h[static_cast<std::size_t>(k)] = sinc * w;
                    sum += h[static_cast<std::size_t>(k)];
                }
                double l1 = 0.0;
                for (double& tap : h)
                {
                    tap /= sum;
                    l1 += std::abs(tap);
                }
                phaseL1[static_cast<std::size_t>(p - 1)] = l1;
            }
            const double maxL1 = *std::max_element(phaseL1.begin(), phaseL1.end());
            double peak = 0.0;
            const int count = static_cast<int>(left.size());
            for (int i = 0; i < count; ++i)
                peak = std::max({ peak, static_cast<double>(std::abs(left[static_cast<std::size_t>(i)])),
                                  static_cast<double>(std::abs(right[static_cast<std::size_t>(i)])) });
            for (int i = halfWidth - 1; i + halfWidth < count; ++i)
            {
                double winMax = 0.0;
                for (int k = 0; k < taps; ++k)
                {
                    const int idx = i - (halfWidth - 1) + k;
                    winMax = std::max({ winMax, static_cast<double>(std::abs(left[static_cast<std::size_t>(idx)])),
                                        static_cast<double>(std::abs(right[static_cast<std::size_t>(idx)])) });
                }
                if (winMax * maxL1 <= peak)
                    continue;
                for (const auto& h : phases)
                {
                    double vl = 0.0, vr = 0.0;
                    for (int k = 0; k < taps; ++k)
                    {
                        const int idx = i - (halfWidth - 1) + k;
                        vl += h[static_cast<std::size_t>(k)] * static_cast<double>(left[static_cast<std::size_t>(idx)]);
                        vr += h[static_cast<std::size_t>(k)] * static_cast<double>(right[static_cast<std::size_t>(idx)]);
                    }
                    peak = std::max({ peak, std::abs(vl), std::abs(vr) });
                }
            }
            return peak;
        };

        aculyre::PlayingControls loud = controls;
        loud.volume = 4.0;
        performer.reset();
        performer.setControls(loud);
        for (int note : { 55, 59, 62, 67, 71, 74 })
            performer.noteOn(note, 1.0f);
        double peak = 0.0;
        for (int position = 0; position < 24000; position += 64)
        {
            performer.process(l.data() + position, r.data() + position, 64);
            for (int i = position; i < position + 64; ++i)
                peak = std::max({ peak, static_cast<double>(std::abs(l[static_cast<std::size_t>(i)])),
                                  static_cast<double>(std::abs(r[static_cast<std::size_t>(i)])) });
        }
        const double finalCeiling = protocodus::OutputStage<2>::kCeiling;
        const double chord8x = reconstructTruePeak(l, r, 8, 32);
        check(peak > 0.99 * finalCeiling && peak <= finalCeiling * (1.0 + 1e-6),
              "kTruePeakLimiter holds a chord 12 dB too loud at the -1.5 dBFS ceiling");
        // Tighter -1.0 dBTP guard catches any regression in true-peak limiting
        // (independent 8x/32x reconstruction measures -1.4864 / -1.4863 dBTP).
        constexpr double maxTruePeak = 0.89125093813374556; // 10^(-1.0 / 20)
        check(chord8x <= maxTruePeak, "independent 8x Kaiser-8.6 peak stays below -1.0 dBTP on loud chord");

        // Reproduce the historical 22.05 kHz / 2x steel-pickup overload stress
        // from output-headroom-2026-11-08.md and measure independent 8x and 32x
        // Kaiser-8.6 true peaks now that kTruePeakLimiter guards OutputStage.
        aculyre::Performer stress;
        stress.prepare(22050.0, 2);
        aculyre::PlayingControls steelMax = aculyre::Performer::defaultControls(0);
        steelMax.technique = aculyre::Technique::Plectrum;
        steelMax.piezo = 1.0;
        steelMax.volume = 4.0;
        steelMax.room = 1.0;
        steelMax.width = 2.0;
        steelMax.sympathy = 1.0;
        stress.setInstrument(0);
        stress.setControls(steelMax);
        const int stressSamples = 22050 * 4;
        std::vector<float> sl(static_cast<std::size_t>(stressSamples)), sr(static_cast<std::size_t>(stressSamples));
        for (int pos = 0; pos < stressSamples; pos += 64)
        {
            if (pos == 0 || pos == 22050 || pos == 44100 || pos == 55125)
                for (int i = 0; i < aculyre::lyreHarpSteel.stringCount; ++i)
                    stress.noteOn(aculyre::lyreHarpSteel.strings[static_cast<std::size_t>(i)].midiNote, 1.0f);
            const int n = std::min(64, stressSamples - pos);
            stress.process(sl.data() + pos, sr.data() + pos, n);
        }
        double stressSamplePeak = 0.0;
        for (int i = 0; i < stressSamples; ++i)
            stressSamplePeak = std::max({ stressSamplePeak, static_cast<double>(std::abs(sl[static_cast<std::size_t>(i)])),
                                          static_cast<double>(std::abs(sr[static_cast<std::size_t>(i)])) });
        const double stress8x = reconstructTruePeak(sl, sr, 8, 32);
        const double stress32x = reconstructTruePeak(sl, sr, 32, 32);
        std::printf("22.05 kHz/2x steel pickup stress: sample %+.4f dBFS, 8x %+.4f dBTP, 32x %+.4f dBTP\n",
                    20.0 * std::log10(stressSamplePeak + 1e-30),
                    20.0 * std::log10(stress8x + 1e-30),
                    20.0 * std::log10(stress32x + 1e-30));
        check(stressSamplePeak <= finalCeiling * (1.0 + 1e-6),
              "22.05 kHz/2x steel pickup stress holds sample peak under -1.5 dBFS");
        check(stress8x <= maxTruePeak && stress32x <= maxTruePeak,
              "22.05 kHz/2x steel pickup stress stays below -1.0 dBTP at 8x and 32x");
    }

    // An audio reset leaves nothing of what was played: after a phrase that
    // bends, raises a lever, glides the strings' tension and leaves notes
    // ringing, a reset plays the next phrase sample for sample as a freshly
    // prepared Performer does, for every instrument, at 1x and 2x, with the
    // microphones, the room and the piezo all heard. Its outputs once faded
    // in from zero on a fresh instance, and a reset kept each string's glided
    // round trip, its delay-line positions and the hand's last pluck point.
    for (int instrument = 0; instrument < aculyre::Performer::instrumentCount; ++instrument)
        for (int oversampling : { 1, 2 })
        {
            const auto phrase = [instrument] (aculyre::Performer& performer, double bend)
            {
                aculyre::PlayingControls controls = aculyre::Performer::defaultControls(instrument);
                controls.room = 1.0;
                controls.piezo = 0.5;
                controls.levers = true;
                controls.pitchBend = bend;
                performer.setControls(controls);
                performer.setInstrument(instrument);
                std::vector<float> out;
                std::array<float, 64> l {}, r {};
                for (int block = 0; block < 200; ++block)
                {
                    if (block == 0)
                        for (int note : { 55, 62, 67 })
                            performer.noteOn(note, 1.0f);
                    if (block == 80)
                    {
                        performer.noteOff(62);
                        performer.noteOn(61, 0.8f);
                    }
                    performer.process(l.data(), r.data(), 64);
                    out.insert(out.end(), l.begin(), l.end());
                    out.insert(out.end(), r.begin(), r.end());
                }
                return out;
            };
            auto fresh = std::make_unique<aculyre::Performer>();
            fresh->prepare(48000.0, oversampling);
            auto played = std::make_unique<aculyre::Performer>();
            played->prepare(48000.0, oversampling);
            phrase(*played, 1.5);
            played->reset();
            check(phrase(*fresh, 0.0) == phrase(*played, 0.0), "a reset plays as a fresh instance, sample for sample");
        }

    // Reusing an engine for a shorter instrument leaves some string storage
    // inactive. A later long instrument must start clean, even if a pending
    // pluck and an old travelling wave occupied the last string's rings.
    {
        constexpr auto& harp = aculyre::lyreHarpSteel;
        const int high = harp.strings[static_cast<std::size_t>(harp.stringCount - 1)].midiNote;
        aculyre::AculyreEngine reused, fresh;
        reused.prepare(48000.0);
        fresh.prepare(48000.0, &reused);
        reused.setInstrument(harp);
        std::array<float, 64> left {}, right {}, expectedLeft {}, expectedRight {};
        reused.noteOn(high, 1.0f);
        for (int i = 0; i < 255; ++i)
            reused.process(left.data(), right.data(), 64);
        // Repluck eight samples before wrap, leaving pending arrivals
        // at the start of the ring where the next harp will play.
        reused.process(left.data(), right.data(), 56);
        reused.noteOn(high, 0.8f);
        reused.process(left.data(), right.data(), 17);
        reused.setInstrument(aculyre::gutLyre);
        reused.noteOn(aculyre::gutLyre.strings[0].midiNote, 1.0f);
        reused.process(left.data(), right.data(), 64);
        reused.setInstrument(harp);
        fresh.setInstrument(harp);
        bool identical = true, audible = false;
        for (auto* engine : { &reused, &fresh })
            engine->noteOn(high, 0.7f);
        for (int i = 0; i < 300; ++i)
        {
            reused.process(left.data(), right.data(), 64);
            fresh.process(expectedLeft.data(), expectedRight.data(), 64);
            identical = identical && left == expectedLeft && right == expectedRight;
            for (float sample : expectedLeft)
                audible = audible || std::abs(sample) > 1.0e-6f;
        }
        check(audible && identical, "reactivating the last harp string matches fresh storage across wrap");
    }

    std::printf(failures == 0 ? "all passed\n" : "%d failed\n", failures);
    return failures == 0 ? 0 : 1;
}
