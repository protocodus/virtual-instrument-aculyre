// Physical-realism upgrades for Aculyre (A/B listening evaluation C..F & B):
//   - Mechanism C: Chadefaux rolling stick-slip PickRelease apex velocity pulse
//     (ProtocodusDSP/Pickups/PickRelease.h) + passive nonlinear acute-angle
//     tie-bar longitudinal tension coupling (ProtocodusDSP/Filters/AxialStretch.h,
//     Filters/AxialWave.h, Physics/SavOscillator.h).
//   - Mechanism D: Physically scaled 27-string harp soundbox & bridge-bar span
//     at setup time (keeping the 16-string Gut Lyre box unchanged) + physical
//     string-compliance/tension pp finger slip law below velocity 64.
//   - Mechanism E: Engaged sharping-lever cam/pin unilateral Hunt-Crossley
//     compliance & subtle ff grazing (ProtocodusDSP/Physics/HertzContact.h,
//     UnilateralFretObstacle), active strictly when a string's lever is raised.
//   - Mechanism F: Physical 17 cm stereo studio cardioid microphone capsules +
//     relative proximity & rigid-sphere near-field diffraction cues
//     (ProtocodusDSP/Microphones/Microphone.h, Microphones/ProximityMotion.h,
//     Spatial/NearField.h) on the stereo microphone path, keeping piezo dry.
//
// Freestanding C++17 invariants: zero cmath/cstring/vector includes, alignof <= 8,
// zero load-time globals, O(1) Reset(), subnormal-free, IsSilent() re-entry.

#pragma once

#include "AculyreEngine.h"
#include "DspMath.h"
#include "ProtocodusDSP/Filters/AxialStretch.h"
#include "ProtocodusDSP/Filters/AxialWave.h"
#include "ProtocodusDSP/Math/Builtins.h"
#include "ProtocodusDSP/Math/FastMath.h"
#include "ProtocodusDSP/Microphones/Microphone.h"
#include "ProtocodusDSP/Microphones/ProximityMotion.h"
#include "ProtocodusDSP/Modal/ModalBank.h"
#include "ProtocodusDSP/Physics/HertzContact.h"
#include "ProtocodusDSP/Physics/SavOscillator.h"
#include "ProtocodusDSP/Pickups/PickRelease.h"
#include "ProtocodusDSP/Spatial/NearField.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace aculyre::detail
{

// ============================================================================
// Mechanism C1: Chadefaux rolling stick-slip PickRelease velocity pulse
// ============================================================================
struct ChadefauxReleaseConstants
{
    // [sibling] Acustra 1.9.47 Shop-approved bevelled plectrum tip-slip radius
    // (0.1162109375 mm, FittedPhysicalData.h).
    static constexpr double kPlectrumEdgeRadiusMetres = 0.1162109375e-3;
    // [estimate] Beveled free-edge half-thickness radius (~0.10 mm) of a ~0.35 mm
    // human fingernail plate meeting the string.
    static constexpr double kNailEdgeRadiusMetres = 0.10e-3;

    // [estimate] 1.2 mm contact chord across a rounded 0.7 mm plectrum bevel,
    // placing the spatial Gaussian aperture cutoff above 10 kHz.
    static constexpr double kPlectrumContactWidthMetres = 1.2e-3;
    // [estimate] 1.6 mm curved keratin free-edge contact arc of a fingernail.
    static constexpr double kNailContactWidthMetres = 1.6e-3;
    // [estimate] 2.8 mm Hertzian pulp contact chord 2*sqrt(2 * R_tip * delta_pulp)
    // for distal phalanx radius R_tip = 6.0 mm ([reported] Chadefaux, Le Carrou &
    // Fabre, JASA 133(4), 2013, Sec. II.B) at pulp indentation ~0.33 mm
    // ([reported] Serina et al., J. Biomech. 30, 1997, p. 1035).
    static constexpr double kFingerRollingContactWidthMetres = 2.8e-3;

    // [sibling] Acustra 1.9.47 Shop-approved bevelled plectrum release velocity share
    // (0.58203125) and velocity exponent (0.85859375).
    static constexpr double kPlectrumVelocityShare = 0.58203125;
    static constexpr double kPickVelocityExponent = 0.85859375;
    // [estimate] Keratin fingernail free-edge velocity share, intermediate between
    // fingertip pulp roll and rigid bevelled plectrum snap.
    static constexpr double kNailVelocityShare = 0.44;

    // [estimate] Ratio of localized rolling-apex kinetic energy (0.5 * mu * w_c * V^2)
    // to static pluck potential energy (0.5 * F * A) during firm fingertip stick-slip
    // breakaway at 1.5-3.5 m/s ([reported] Chadefaux et al., JASA 133, 2013, Table V).
    static constexpr double kFingerFirmVelocityShare = 0.22;
    // [estimate] Normalized velocity (~45/127, pp-mp boundary) below which a soft
    // fingertip pluck unloads quasistatically along its 0.8 mm slip without snap.
    static constexpr double kFingerRollingThresholdVelocity = 0.35;
};

// Computes tip-edge slip time tau (in samples) for Nail and Plectrum via
// PickRelease::SlipPole; returns `existingTauSamples` for Finger.
inline double computeTipSlipTauSamples(Technique technique, double existingTauSamples,
                                       double sampleRate, double waveSpeed,
                                       double amplitudeMetres, double pluckDistanceMetres,
                                       double lengthMetres) noexcept
{
    namespace math = protocodus::dsp::math;
    using protocodus::dsp::pickups::PickRelease;
    if (technique == Technique::Finger)
        return existingTauSamples;
    const double edgeRadius = technique == Technique::Plectrum
        ? ChadefauxReleaseConstants::kPlectrumEdgeRadiusMetres
        : ChadefauxReleaseConstants::kNailEdgeRadiusMetres;
    const double pole = PickRelease::SlipPole(
        sampleRate,
        static_cast<float>(waveSpeed),
        static_cast<float>(math::Abs(amplitudeMetres)),
        static_cast<float>(pluckDistanceMetres),
        static_cast<float>(lengthMetres),
        static_cast<float>(edgeRadius));
    if (pole > 0.0 && pole < 1.0)
    {
        const double tau = -1.0 / math::Log(pole);
        if (math::IsFinite(tau) && tau > 0.0)
            return existingTauSamples + tau;
    }
    return existingTauSamples;
}

// Evaluates and adds the rate-invariant Chadefaux slipped-apex velocity pulse
// (solved on the 48 kHz reference grid via ProtocodusDSP::pickups::PickRelease)
// directly into Aculyre's bridge-frame first-round-trip velocity cells `wave[0..count-1]`.
// Preserves exact zero DC sum (Phi(1) - Phi(0) == 0), exact d'Alembert causal silence
// at t = 0 before arrival t1 = 0.5 * position * period, and sin(n * pi * position) nodes.
template <std::size_t WaveCapacity, std::size_t ScratchCapacity>
inline void addChadefauxVelocityPulse(std::array<double, WaveCapacity>& wave,
                                      int count,
                                      double period,
                                      double tuned48kPeriod,
                                      double sampleRate,
                                      Technique technique,
                                      double normVelocity,
                                      double position,
                                      double lengthMetres,
                                      double amplitudeMetres,
                                      double tauSamples,
                                      double inharmonicity,
                                      std::array<float, ScratchCapacity>& dispScratch,
                                      std::array<float, ScratchCapacity>& velScratch) noexcept
{
    namespace math = protocodus::dsp::math;
    using protocodus::dsp::pickups::PickRelease;

    if (count < 2 || !(period >= 2.0) || !(sampleRate > 0.0) || !(lengthMetres > 1.0e-3)
        || !math::IsFinite(amplitudeMetres) || math::Abs(amplitudeMetres) <= 1.0e-18)
        return;

    const double v = math::IsFinite(normVelocity) ? math::Clamp(normVelocity, 0.0, 1.0) : 0.0;
    double releaseShare = 0.0;
    double contactWidth = ChadefauxReleaseConstants::kFingerRollingContactWidthMetres;
    if (technique == Technique::Plectrum)
    {
        contactWidth = ChadefauxReleaseConstants::kPlectrumContactWidthMetres;
        releaseShare = ChadefauxReleaseConstants::kPlectrumVelocityShare
                     * math::Pow(math::Max(v, 1.0e-4), ChadefauxReleaseConstants::kPickVelocityExponent);
    }
    else if (technique == Technique::Nail)
    {
        contactWidth = ChadefauxReleaseConstants::kNailContactWidthMetres;
        releaseShare = ChadefauxReleaseConstants::kNailVelocityShare
                     * math::Pow(math::Max(v, 1.0e-4), ChadefauxReleaseConstants::kPickVelocityExponent);
    }
    else
    {
        if (v <= ChadefauxReleaseConstants::kFingerRollingThresholdVelocity)
            return;
        const double ramp = (v - ChadefauxReleaseConstants::kFingerRollingThresholdVelocity)
                          / (1.0 - ChadefauxReleaseConstants::kFingerRollingThresholdVelocity);
        releaseShare = ChadefauxReleaseConstants::kFingerFirmVelocityShare * ramp * ramp;
    }
    if (!(releaseShare > 0.0))
        return;

    // Spatial aperture as fraction of the round-trip length 2*L, floored so extreme
    // short loops keep >= 0.45 samples of smoothing and cannot alias. The floor
    // counts samples of the 48 kHz reference grid the energy fit below runs on,
    // at every rate (0.45 * fs / 48 kHz of the engine's own): floored on each
    // rate's own grid, the nail's and the plectrum's narrow edges widened only
    // at 44.1 and 48 kHz, and the fit left their pulse 3.0 and 7.7 dB weaker at
    // 96 and 192 kHz than at 48 kHz (Aculyre.PhysicalRealismUpgrades). At 48 kHz
    // this is the same floor as before.
    const double physicalAperture = contactWidth / (2.0 * lengthMetres);
    const double minGridAperture = 0.45 * (sampleRate / 48000.0) / period;
    const float aperture = static_cast<float>(math::Clamp(math::Max(physicalAperture, minGridAperture), 2.0e-4, 0.08));

    PickRelease profile(static_cast<float>(position), aperture, 1);
    const double slipPole = (math::IsFinite(tauSamples) && tauSamples > 1.0e-3)
        ? math::Exp(-1.0 / tauSamples)
        : 0.0;

    const int maxRef = static_cast<int>(ScratchCapacity);
    int refGrid = std::clamp(count, 8, maxRef);
    if (sampleRate != 48000.0)
    {
        const auto mapped = profile.ReferenceAt48k(
            sampleRate, count, slipPole,
            static_cast<float>(period),
            static_cast<float>(tuned48kPeriod),
            maxRef);
        if (mapped.length >= 8)
        {
            refGrid = mapped.length;
            profile.SetApex(mapped.position);
        }
    }

    const auto energies = profile.EnergiesOn(refGrid, dispScratch, velScratch, PickRelease::RestLine::Folded);
    if (!(energies.velocity > 0.0 && energies.displacement > 0.0))
        return;

    const double ratio = PickRelease::VelocityRatio(
        releaseShare * energies.displacement,
        energies.cross,
        energies.velocity,
        PickRelease::VelocityLaw::Kinetic);
    if (!(ratio > 0.0) || !math::IsFinite(ratio))
        return;

    // Woodhouse stiff-string static screening 1 / (1 + B * n_eff^2) at the contact
    // wavenumber n_eff = 1 / (4 * aperture) ([reported] Woodhouse, Acta Acustica 90, 2004, §3.1)
    // so heavy wound bass wires do not over-spike above their bending stiffness corner.
    const double safeB = (math::IsFinite(inharmonicity) && inharmonicity > 0.0) ? inharmonicity : 0.0;
    const double nEff = 0.25 / static_cast<double>(aperture);
    const double stiffScreen = 1.0 / (1.0 + safeB * nEff * nEff);

    // Convert from PickRelease unit-displacement potential difference to Aculyre's
    // cell-integrated bridge velocity wave (m/s): unit displacement corresponds to
    // amplitudeMetres * sampleRate, normalized by period / refGrid when periods are short.
    const double pulseScale = amplitudeMetres * sampleRate * ratio * stiffScreen;
    if (!math::IsFinite(pulseScale) || math::Abs(pulseScale) <= 1.0e-18)
        return;

    const double pos = math::Clamp(position, 0.01, 0.95);
    const double a = 0.5 * pos;
    const double b = 1.0 - a;
    const double stepWidth = static_cast<double>(aperture) * math::kSqrt2;

    // Bridge-frame 1-periodic integrated velocity potential Phi(phi) using
    // PickRelease::Step: steps UP at phi = a (direct arrival t1 = 0.5 * p * P)
    // and steps DOWN at phi = b (yoke-reflected inverted arrival t2 = (1 - 0.5 * p) * P).
    // Fast-exit at |z| >= 4.2 (0.5 * erfc(4.2) = 1.4e-9 < -176 dB, well below
    // 24-bit PCM and DBL_MIN) so noteOn evaluates Erfc only on the ~6 transition
    // cells around phi = a and phi = b rather than across the entire loop period.
    const auto safeStep = [](double z) noexcept -> double
    {
        return z >= 4.2 ? 0.0 : (z <= -4.2 ? 1.0 : PickRelease::Step(z));
    };
    const auto potentialAt = [&](double phase) noexcept -> double
    {
        const double wrapped = phase - math::Floor(phase);
        const double left = wrapped - a;
        const double right = wrapped - b;
        double sum = 0.0;
        for (int img = -1; img <= 1; ++img)
        {
            const double shift = static_cast<double>(img);
            sum += safeStep(-(left + shift) / stepWidth)
                 - safeStep(-(right + shift) / stepWidth);
        }
        return sum;
    };

    const double phi0 = potentialAt(0.0);
    double prevPhi = phi0;
    const int limit = std::min(count, static_cast<int>(WaveCapacity));
    for (int cell = 0; cell < limit; ++cell)
    {
        const double endSample = math::Min(static_cast<double>(cell + 1), period);
        // At endSample == period, wrap exactly to phi0 so sum_{cell} (nextPhi - prevPhi) == 0.0 identically.
        const double nextPhi = (cell + 1 >= limit || endSample >= period)
            ? phi0
            : potentialAt(endSample / period);
        wave[static_cast<std::size_t>(cell)] += pulseScale * (nextPhi - prevPhi);
        prevPhi = nextPhi;
    }
}

// ============================================================================
// Mechanism C2: Passive nonlinear acute-angle tie-bar longitudinal tension drive
// (ProtocodusDSP/Filters/AxialStretch.h, AxialWave.h, Physics/SavOscillator.h)
// ============================================================================
struct TieBarAxialConstants
{
    // Power-of-two per-plane displacement ring for AxialStretch::SlopeIntegral
    // (1024 samples at 48 kHz base rate, decimated 2x/4x at 96/192 kHz; keeps
    // per-string rings compact in L1/L2 cache).
    static constexpr int kHistorySize = 1024;
    static constexpr int kCellTableCapacity = 128;
    // [estimate] 75 ms post-arrival nonlinear longitudinal attack window during
    // which high-slope transverse pluck kinks actively pump 5-10 kHz axial waves
    // before AxialWave rings out freely in O(1).
    static constexpr double kAttackDriveSeconds = 0.075;

    // [reported] Plain steel wire longitudinal loss angle 1/Q_L ~ 1.5e-3 (Q_L ~ 670;
    // Bank & Sujbert, JASA 117, 2005, Sec. III).
    static constexpr float kPlainSteelAxialLoss = 1.5e-3f;
    // [sibling] Acustra FittedPhysicalData.h (steelWoundAxialLoss = 0.0175f).
    static constexpr float kWoundSteelAxialLoss = 0.0175f;

    // [estimate] 15 Hz leaky-integrator high-pass corner converting travelling velocity
    // (m/s) into bounded transverse displacement (m) without DC wander.
    static constexpr double kDisplacementLeakHz = 15.0;

    // [estimate] Acute string break angle across the arched bridge bar to the tail
    // eyelet/hitch: sin(22 deg) on box lyre harps (10 mm bar height over ~25 mm tail
    // setback; Woodhouse, JSV 523, 2021, Sec. 2.2 & 4.3), sin(15 deg) on shallow-hitch
    // Anglo-Saxon gut lyres (12 mm bridge over ~45 mm tail loop).
    static constexpr double kHarpBreakSine = 0.374606593415912; // sin(22 deg)
    static constexpr double kLyreBreakSine = 0.258819045102521; // sin(15 deg)

    // [estimate] Fraction of arched-bar longitudinal pull coupling into symmetric even
    // beam-bending modes (bends 1 & 3, 2.2-10.6 kHz) via the lower-bout arch curvature
    // x(u) = x0 + 0.12*a*(u^2 - 1/3) ([sibling] AculyreEngine.cpp bridgeArch).
    static constexpr double kArchBendCoupling = 0.28;

    // [sibling] Under-saddle top/seat contact stiffness per unit bar length (7.5e7 N/m^2,
    // AculyreEngine.cpp piezoMount & Acustra PiezoDesign; Zollner 2005 ch. 6), setting
    // the maple tie-bar's supported torsional/arch resonance in 5.5-7.5 kHz.
    static constexpr double kSeatStiffnessPerMetre = 7.5e7;

    // [sibling] Wooden yoke, tuning-pin and soundboard-bridge series frame stiffness
    // (25 kN/m, AculyreEngine.cpp:2214), setting the fraction of wire axial stretch
    // transmitted into the wooden tie-bar rather than absorbed by frame compliance.
    static constexpr double kFrameStiffnessNewtonsPerMetre = 2.5e4;

    // [estimate] Squared string-velocity threshold (6.0e-5 (m/s)^2, ~-65 dB below
    // hard pluck velocity -> -130 dB quadratic axial tension) below which quadratic
    // longitudinal stretch is completely inaudible and StringAxialCoupler retires.
    static constexpr double kActiveEnergyThreshold = 6.0e-5;

    // [reported] Risse, Helie & Bilbao (DAFx25, 2025) power-balanced SAV drift regulation
    // rate (25 s^-1) and [sibling] positive SAV shift energy C0 = 1e-6 J.
    static constexpr double kSavDriftRegRate = 25.0;
    static constexpr double kSavShiftEnergy = 1.0e-6;
};

struct StringAxialCoupler
{
    protocodus::dsp::filters::AxialWave wave {};
    std::array<protocodus::dsp::filters::AxialStretch, 2> stretch {};
    std::array<protocodus::dsp::filters::AxialCellTable<TieBarAxialConstants::kCellTableCapacity>, 2> tables {};
    double dt { 1.0 / 48000.0 };
    double frameTransmission { 1.0 };
    float dispLeak { 0.998f };
    float dispState[2] { 0.0f, 0.0f };
    float heldIncrement { 0.0f };
    double lastStretch { 0.0 };
    int dispDecim { 1 };
    int decimPhase { 0 };
    int maxDriveSteps { 3600 };
    int driveStepsLeft { 0 };
    int writeCursor { 0 };
    int validAge { 0 };
    int arrivalCountdown { 0 };
    int quietSamples { 0 };
    bool subStep { false };
    bool wavesEnabled { false };
    bool active { false };
    bool rereference { true };

    void configure(double sampleRate, double lengthMetres, double tensionNewtons,
                   double linearMassKgPerM, double rigidityNewtons, float lossAngle) noexcept
    {
        namespace math = protocodus::dsp::math;
        const double fs = (math::IsFinite(sampleRate) && sampleRate > 0.0) ? sampleRate : 48000.0;
        dispDecim = fs > 130000.0 ? 4 : (fs > 65000.0 ? 2 : 1);
        const double ringFs = fs / static_cast<double>(dispDecim);
        dt = 1.0 / ringFs;
        dispLeak = static_cast<float>(math::Exp(-math::kTwoPi * TieBarAxialConstants::kDisplacementLeakHz * dt));
        maxDriveSteps = std::max(32, static_cast<int>(TieBarAxialConstants::kAttackDriveSeconds * ringFs));

        protocodus::dsp::filters::AxialString spec {};
        spec.length = static_cast<float>(math::Clamp(lengthMetres, 0.04, 4.0));
        spec.tension = static_cast<float>(math::Max(tensionNewtons, 1.0));
        spec.linearMass = math::Max(linearMassKgPerM, 1.0e-6);
        spec.rigidity = math::Max(rigidityNewtons, spec.tension * 2.0);
        spec.excursion = 1.0f; // displacement ring is integrated directly in SI metres
        spec.loss = math::Clamp(lossAngle, 1.0e-4f, 0.25f);

        const double frameSpring = TieBarAxialConstants::kFrameStiffnessNewtonsPerMetre * spec.length;
        frameTransmission = frameSpring / (frameSpring + spec.rigidity);

        // Use travelling longitudinal waves when mode 1 fits cleanly below 0.45 * fs;
        // fall back to passive uniform stretch at low rates or very short extension strings.
        const double speed = math::Sqrt(spec.rigidity / spec.linearMass);
        const double fLong1 = speed / (2.0 * spec.length);
        const bool canRunWaves = (fLong1 < 0.45 * fs) && (fs / fLong1 >= 2.1);
        wavesEnabled = canRunWaves && wave.Design(fs, spec, true);
        if (!wavesEnabled)
            wave.Design(fs, spec, false);
    }

    // O(1) audio-thread-safe reset: clears only the written prefix of the
    // displacement rings (0 stores when already idle) plus the fixed 1024-float
    // AxialWave ring and tap cache so a reset matches a fresh instance bit-for-bit.
    void reset(std::array<float, TieBarAxialConstants::kHistorySize>& dispNormal,
               std::array<float, TieBarAxialConstants::kHistorySize>& dispParallel) noexcept
    {
        if (validAge > 0)
        {
            const int written = std::min(validAge + 4, TieBarAxialConstants::kHistorySize);
            std::fill_n(dispNormal.data(), written, 0.0f);
            std::fill_n(dispParallel.data(), written, 0.0f);
        }
        wave.writeIndex = 0;
        wave.thiranY1 = 0.0f;
        wave.lossY1 = 0.0f;
        wave.force = 0.0f;
        wave.bandState = {};
        wave.ring.fill(0.0f);
        stretch = {};
        tables = {};
        dispState[0] = 0.0f;
        dispState[1] = 0.0f;
        heldIncrement = 0.0f;
        lastStretch = 0.0;
        decimPhase = 0;
        driveStepsLeft = 0;
        writeCursor = 0;
        validAge = 0;
        arrivalCountdown = 0;
        quietSamples = 0;
        subStep = false;
        active = false;
        rereference = true;
    }

    void trigger(int arrivalSamples,
                 std::array<float, TieBarAxialConstants::kHistorySize>& dispNormal,
                 std::array<float, TieBarAxialConstants::kHistorySize>& dispParallel) noexcept
    {
        if (validAge > 0)
        {
            const int written = std::min(validAge + 4, TieBarAxialConstants::kHistorySize);
            std::fill_n(dispNormal.data(), written, 0.0f);
            std::fill_n(dispParallel.data(), written, 0.0f);
        }
        dispState[0] = 0.0f;
        dispState[1] = 0.0f;
        writeCursor = 0;
        validAge = 0;
        decimPhase = 0;
        driveStepsLeft = maxDriveSteps;
        active = true;
        arrivalCountdown = std::max(arrivalSamples, 0);
        quietSamples = 0;
        subStep = false;
        heldIncrement = 0.0f;
        rereference = true;
    }

    // Push current reflected plane velocities (m/s) into the displacement rings
    // during the 75 ms post-arrival attack window, then let AxialWave ring out in O(1).
    double step(double vnReflected, double vpReflected,
                double normalPeriod, double parallelPeriod,
                bool stringDriven,
                std::array<float, TieBarAxialConstants::kHistorySize>& dispNormal,
                std::array<float, TieBarAxialConstants::kHistorySize>& dispParallel) noexcept
    {
        namespace math = protocodus::dsp::math;
        using protocodus::dsp::filters::AxialReduction;

        if (!active)
            return 0.0;
        if (arrivalCountdown > 0)
        {
            --arrivalCountdown;
            return 0.0;
        }

        const bool driving = stringDriven && (driveStepsLeft > 0);
        float increment = 0.0f;
        if (driving)
        {
            if (++decimPhase >= dispDecim)
            {
                decimPhase = 0;
                --driveStepsLeft;
                constexpr int mask = TieBarAxialConstants::kHistorySize - 1;
                const auto idx = static_cast<std::size_t>(writeCursor & mask);
                const float d0 = detail::narrowAbove(
                    static_cast<double>(dispLeak) * dispState[0] + vnReflected * dt, 1.0e-14f);
                const float d1 = detail::narrowAbove(
                    static_cast<double>(dispLeak) * dispState[1] + vpReflected * dt, 1.0e-14f);
                dispState[0] = d0;
                dispState[1] = d1;
                dispNormal[idx] = d0;
                dispParallel[idx] = d1;
                writeCursor = (writeCursor + 1) & mask;
                if (validAge < TieBarAxialConstants::kHistorySize)
                    ++validAge;

                if (validAge >= 4)
                {
                    if (!subStep || rereference)
                    {
                        const double invDec = 1.0 / static_cast<double>(dispDecim);
                        const float p0 = static_cast<float>(math::Clamp(
                            normalPeriod * invDec, 2.0, static_cast<double>(TieBarAxialConstants::kHistorySize - 8)));
                        const float p1 = static_cast<float>(math::Clamp(
                            parallelPeriod * invDec, 2.0, static_cast<double>(TieBarAxialConstants::kHistorySize - 8)));
                        const float rt = wavesEnabled ? static_cast<float>(wave.roundTrip * invDec) : 0.0f;
                        const int stride = std::max(1, wave.stride / dispDecim);

                        const float s0 = stretch[0].SlopeIntegral<AxialReduction::Alternating>(
                            dispNormal, writeCursor, p0, rt, stride, validAge, tables[0]);
                        const float s1 = stretch[1].SlopeIntegral<AxialReduction::Alternating>(
                            dispParallel, writeCursor, p1, rt, stride, validAge, tables[1]);

                        // On the decimated ring a cell is 1/D as many samples
                        // wide and its slope per sample D times as steep, so
                        // s holds D times the full-rate integral and p, the
                        // period in ring samples, 1/D of it: p * s is already
                        // the full rate's. (A further factor D had stood here,
                        // and the tie bar's pull rose 6 dB at 96 kHz and 12 dB
                        // at 192 kHz, 2026-12-19; at 48 kHz D is 1.)
                        const double totalStretch = (static_cast<double>(p0) * static_cast<double>(s0)
                                                   + static_cast<double>(p1) * static_cast<double>(s1))
                                                  * static_cast<double>(wave.stretchScale);
                        if (math::IsFinite(totalStretch))
                        {
                            if (rereference)
                            {
                                lastStretch = totalStretch;
                                rereference = false;
                                heldIncrement = 0.0f;
                                subStep = false;
                            }
                            else
                            {
                                const double span = static_cast<double>(2 * dispDecim);
                                // Smooth linear taper over the final quarter of the 75 ms attack window
                                // so drive hands off seamlessly to AxialWave's free ring-out.
                                const int taperSteps = std::max(8, maxDriveSteps / 4);
                                const double env = driveStepsLeft < taperSteps
                                    ? static_cast<double>(driveStepsLeft) / static_cast<double>(taperSteps)
                                    : 1.0;
                                heldIncrement = detail::narrowAbove(
                                    env * (totalStretch - lastStretch) / span, 1.0e-14f);
                                lastStretch = totalStretch;
                                subStep = true;
                            }
                        }
                        else
                        {
                            rereference = true;
                            heldIncrement = 0.0f;
                        }
                    }
                    else
                    {
                        subStep = false;
                    }
                }
            }
            increment = heldIncrement;
        }

        const float axialForce = wave.Process<true>(increment, wavesEnabled);
        if (!driving)
        {
            if (math::Abs(wave.force) < 1.0e-9f && math::Abs(axialForce) < 1.0e-9f)
            {
                if (++quietSamples > wave.ringDelay + 8)
                {
                    // Lazy O(1) retire without mid-callback memset; written prefix is
                    // cleared on next trigger() or reset().
                    active = false;
                    quietSamples = 0;
                    return 0.0;
                }
            }
            else
            {
                quietSamples = 0;
            }
        }
        else
        {
            quietSamples = 0;
        }
        return math::IsFinite(axialForce) ? static_cast<double>(axialForce) * frameTransmission : 0.0;
    }
};

static_assert(alignof(StringAxialCoupler) <= 8, "StringAxialCoupler must fit 8-byte Rack heap alignment");

// ============================================================================
// Mechanism D: Physically scaled 27-string harp soundbox & compliance pp slip
// ============================================================================
struct ScaledSoundboxAndSlip
{
    // [estimate] Physical 27-string box lyre harp soundbox dimensions (B2-G6):
    //   - 24.5 x 39.6 cm spruce top, 3.2 mm thick (supporting ~1.48 kN 27-string load
    //     while placing low-order plate resonances clear of A4 = 440 Hz)
    //   - 5.5 cm box depth (0.85 internal volume factor [sibling] lyreHarpBody)
    //   - 3.5 cm soundhole radius (7 cm hole -> ~148 Hz coupled Helmholtz air resonance)
    //   - 33.26 cm maple bridge bar (0.08..0.92 of 39.6 cm -> 12.8 mm string spacing)
    //   - 12.0 mm maple bridge height ([estimate] preserving ~0.05 height/length ratio)
    //   - 8.316 g bridge bar mass ([sibling] 0.025 kg/m cross-section of 6 g / 24 cm bar)
    static constexpr double kTopLength = 0.245;
    static constexpr double kTopWidth = 0.396;
    static constexpr double kTopThickness = 0.0032;
    static constexpr double kBoxDepth = 0.055;
    static constexpr double kInternalVolumeFactor = 0.85; // [sibling] lyreHarpBody
    static constexpr double kHoleRadius = 0.035;
    static constexpr double kBridgeAlong = 0.30;          // [sibling] lyreHarpBody
    static constexpr double kBridgeFrom = 0.08;
    static constexpr double kBridgeTo = 0.92;
    static constexpr double kBridgeHeight = 0.012;
    static constexpr double kBridgeMass = 0.006 * ((kBridgeTo - kBridgeFrom) * kTopWidth) / 0.24;

    // [sibling] Open steel A4 (string 13: L = 0.323 m, T = 63.01 N) reference
    // transverse compliance ratio L / T (m/N).
    static constexpr double kReferenceComplianceRatio = 0.323 / 63.01;
    // [reported] Elastic contact unloading time tau ~ sqrt(m_eff * C_str) ~ (L / T)^0.5
    // (Chadefaux, Le Carrou & Fabre, JASA 131, 2012 & JASA 133, 2013).
    static constexpr double kComplianceExponent = 0.5;
    // [estimate] Physical compass bounds across A0-C8 extensions.
    static constexpr double kMinSlipFactor = 0.45;
    static constexpr double kMaxSlipFactor = 1.80;

    static BodySpec makeScaledBody(const BodySpec& base, int stringCount) noexcept
    {
        // Keep the 16-string Gut Lyre soundbox, already-scaled 27-string harp bodies,
        // and diagnostic test fixtures (e.g. 1 kg rigid-bridge dispersion probes) untouched.
        if (stringCount <= 16 || !(base.holeRadius > 0.0)
            || base.topWidth > 0.34 || base.bridgeMass > 0.05)
            return base;
        BodySpec scaled = base;
        scaled.topLength = kTopLength;
        scaled.topWidth = kTopWidth;
        scaled.topThickness = kTopThickness;
        scaled.cavityVolume = kTopLength * kTopWidth * kBoxDepth * kInternalVolumeFactor;
        scaled.holeRadius = kHoleRadius;
        scaled.bridgeAlong = kBridgeAlong;
        scaled.bridgeFrom = kBridgeFrom;
        scaled.bridgeTo = kBridgeTo;
        scaled.bridgeHeight = kBridgeHeight;
        scaled.bridgeMass = kBridgeMass;
        return scaled;
    }

    // When Mechanism D is toggled OFF (for A/C/E/F baseline/isolate renders),
    // restores the shipping 1.0.0 16-string soundbox dimensions (0.20 x 0.30 x 0.003 m)
    // and its exact 1.0.0 touch, leverTouch, and piezoGain tables so `--variant A`
    // matches untouched `main` 1.0.0 bit-for-bit (SHA-256 identical).
    static void restoreBaseline16BoxIfUnscaled(InstrumentSpec& instrument) noexcept
    {
        if (instrument.stringCount <= 16 || !(instrument.body.holeRadius > 0.0))
            return;
        instrument.body.topLength = 0.20;          // [sibling] 1.0.0 lyreHarpBody
        instrument.body.topWidth = 0.30;           // [sibling] 1.0.0 lyreHarpBody
        instrument.body.topThickness = 0.003;      // [sibling] 1.0.0 lyreHarpBody
        instrument.body.cavityVolume = 0.20 * 0.30 * 0.05 * 0.85;
        instrument.body.holeRadius = 0.03;
        instrument.body.bridgeAlong = 0.30;
        instrument.body.bridgeFrom = 0.10;
        instrument.body.bridgeTo = 0.90;
        instrument.body.bridgeHeight = 0.010;
        instrument.body.bridgeMass = 0.006;

        if (instrument.stringCount != 27
            || instrument.strings[0].midiNote != 47
            || instrument.strings[26].midiNote != 91)
            return;

        static constexpr std::array<double, 27> kBase16SteelTouch {
            0.86, 1.00, 0.86, 0.86, 0.64, 0.44, 0.39, 0.45, 0.30,
            0.43, 0.40, 0.32, 0.30, 0.25, 0.19, 0.14, 0.23, 0.34,
            0.32, 0.23, 0.63, 0.19, 0.16, 0.15, 0.33, 0.37, 0.28
        };
        static constexpr std::array<double, 27> kBase16SteelLever {
            0, 0.83, 0.92, 0, 0.57, 0.29, 0.48, 0, 0.30, 0.41, 0, 0.25, 0.16, 0.26,
            0, 0.11, 0.25, 0, 0.27, 0.32, 0.37, 0, 0.20, 0.20, 0, 0.40, 0.27
        };
        static constexpr std::array<double, 27> kBase16NylonTouch {
            0.82, 0.94, 0.83, 1.00, 0.75, 0.42, 0.40, 0.47, 0.30,
            0.48, 0.41, 0.31, 0.25, 0.21, 0.15, 0.11, 0.23, 0.29,
            0.36, 0.24, 0.66, 0.14, 0.15, 0.12, 0.21, 0.25, 0.24
        };
        static constexpr std::array<double, 27> kBase16NylonLever {
            0, 0.78, 0.89, 0, 0.58, 0.27, 0.54, 0, 0.32, 0.45, 0, 0.25, 0.14, 0.25,
            0, 0.10, 0.23, 0, 0.27, 0.30, 0.35, 0, 0.17, 0.14, 0, 0.29, 0.28
        };

        const bool isSteel = instrument.material.density > 4000.0;
        const auto& touch = isSteel ? kBase16SteelTouch : kBase16NylonTouch;
        const auto& lever = isSteel ? kBase16SteelLever : kBase16NylonLever;
        instrument.piezoGain = isSteel ? 0.699058973 : 0.794668506;
        for (std::size_t i = 0; i < 27; ++i)
        {
            instrument.strings[i].touch = touch[i];
            instrument.leverTouch[i] = lever[i];
        }
    }

    // Below velocity 64 (v < 0.5), drives soft finger slip time from physical string
    // compliance L / T rather than soundbox-compensation `touch^-1.2`.
    static double softSlipFactor(double normVelocity, double playingLengthMetres,
                                 double tensionNewtons) noexcept
    {
        namespace math = protocodus::dsp::math;
        if (!(normVelocity < 0.5))
            return 1.0;
        const double softRamp = std::min(1.0, (0.5 - normVelocity) / 0.19);
        if (!(softRamp > 0.0))
            return 1.0;
        const double safeL = (math::IsFinite(playingLengthMetres) && playingLengthMetres > 1.0e-3)
            ? playingLengthMetres : 0.323;
        const double safeT = (math::IsFinite(tensionNewtons) && tensionNewtons > 1.0)
            ? tensionNewtons : 63.01;
        const double ratio = (safeL / safeT) / kReferenceComplianceRatio;
        const double factor = math::Clamp(
            math::Pow(math::Max(ratio, 1.0e-3), kComplianceExponent),
            kMinSlipFactor, kMaxSlipFactor);
        return math::Pow(factor, softRamp);
    }
};

// ============================================================================
// Mechanism E: Engaged sharping-lever cam/pin unilateral Hunt-Crossley contact
// (ProtocodusDSP/Physics/HertzContact.h :: UnilateralFretObstacle)
// ============================================================================
struct SharpingLeverPinModel
{
    // [estimate] The regulation: a lever is set so that a pluck clears its
    // pin up to velocity 0.83 (~105/127, the f-ff boundary), keeping mf
    // even (velocity 90), while harder plucks lightly graze the hard brass
    // pin of a 6 mm cylindrical cam ([spec] Camac/Loveland barrel geometry).
    static constexpr double kClearanceVelocityThreshold = 0.83;
    // The engine's force law, F ~ v^1.4 (AculyreEngine::tryNoteOn): the
    // excursion the same finger makes at another velocity.
    static constexpr double kForceVelocityExponent = 1.4;
    // [estimate] Share of the contact's velocity correction that reaches
    // the string's loop (0.06); scatter() keeps the loop from ever gaining
    // from it, so the string only loses to the pin.
    static constexpr double kLoopScatterShare = 0.06;
    // [estimate] The cam barrel's face is tilted 17 deg out of the normal
    // plane ([spec] horizontal Camac/Loveland cam barrel), so the pin pushes
    // along that tilt: cos 17 deg of the correction in the normal plane,
    // sin 17 deg in the parallel one. (The 0.56 it had been, sin(2 * 17 deg),
    // is a specular reflection's turn, launched there as a wave of its own.)
    static constexpr double kCamTiltCos = 0.95630475596303544; // cos 17 deg
    static constexpr double kCamTiltSin = 0.29237170472273677; // sin 17 deg
    // [estimate] The brass pin's grazing rebound corner (4.5 kHz): what the
    // frame takes through the yoke arm is high-passed there.
    static constexpr double kPinReboundCornerHz = 4500.0;
    // [estimate] Characteristic Hertzian relaxation bandwidth (9.6 kHz) of string-on-brass
    // lever-pin grazing at shallow reference penetration fraction kRefPenetrationShare = 0.12,
    // exciting upper partials across 3-10 kHz without dulling the fundamental.
    static constexpr double kContactBandwidthHz = 9600.0;
    static constexpr double kRefPenetrationShare = 0.12;
    // [estimate] Smooth initial brass crown-radius contact transition as share of clearance.
    static constexpr double kGrazeShare = 0.02;
    // [estimate] Hunt & Crossley (1975) hysteresis damping lambda = 3*(1 - e)/(2*v0)
    // for string grazing a hard polished brass lever pin (e ~ 0.96 elastic rebound).
    static constexpr double kHuntCrossley = 0.18;
    // [estimate] Sub-audio 12 Hz displacement-integrator centering corner.
    static constexpr double kLeakHz = 12.0;

    // [spec] 6 mm cylindrical Camac/Loveland sharping-lever barrel wrap zone:
    // the pin meets the string delta = 4.0 mm in front of the lever's stop.
    // Near a fixed end the string's displacement at delta is the incoming
    // velocity wave integrated over the 2 delta / c it takes to go there and
    // back, y = (2 delta / c) u for every wavelength much longer than delta:
    // the one-pole leaky integral at f_wrap = c / (4 pi delta), whose gain
    // 1 / (2 pi f_wrap) is that 2 delta / c, is the displacement the pin sees.
    static constexpr double kWrapChordMetres = 4.0e-3;

    static protocodus::dsp::physics::UnilateralFretObstacle::Setup
    baseSetup(double sampleRate, double impedance, double raisedLengthMetres, double tensionNewtons) noexcept
    {
        namespace math = protocodus::dsp::math;
        protocodus::dsp::physics::UnilateralFretObstacle::Setup setup {};
        setup.sampleRate = sampleRate;
        setup.characteristicImpedance = impedance;
        setup.huntCrossley = kHuntCrossley;
        setup.clearanceMeters = 0.0;
        setup.leakHz = kLeakHz;
        if (!(raisedLengthMetres > 1.0e-3) || !(tensionNewtons > 1.0) || !(impedance > 1.0e-6)
            || !(sampleRate > 1.0))
            return setup;
        const double waveSpeed = tensionNewtons / impedance;
        setup.leakHz = math::Clamp(waveSpeed / (4.0 * math::kPi * kWrapChordMetres), 250.0, 0.20 * sampleRate);
        return setup;
    }

    // On a pitch change: the wrap geometry of the stopped string, and no
    // contact until a pluck sets how close the pin stands to it.
    static void configureForPitch(protocodus::dsp::physics::UnilateralFretObstacle& obstacle,
                                  bool engaged,
                                  double sampleRate,
                                  double impedance,
                                  double raisedLengthMetres,
                                  double tensionNewtons) noexcept
    {
        auto setup = baseSetup(sampleRate, impedance, raisedLengthMetres, tensionNewtons);
        if (!engaged)
            setup.leakHz = kLeakHz;
        obstacle.Prepare(setup);
    }

    // Where the pin stands for the current pluck, in the displacement the
    // pin meets (the wrap integral above). `reference` is zero while the pin
    // is not armed: no pluck above the threshold since the pitch was set.
    struct Regulation
    {
        double reference { 0.0 }; // the released wave's largest excursion
        double free { 0.0 };      // the excursion the pin meets, contact aside
        double largest { 0.0 };   // the largest of it since the pluck
    };

    // At a pluck of a raised string. The regulation is stated in the
    // player's terms, velocity, and what scatters from pluck to pluck (the
    // force's draw, the angle, the place) is the finger's: the same finger
    // at the threshold velocity makes (v_th / v)^1.4 of this pluck's
    // excursion and just clears, so that is where the pin stands, and the
    // graze depth is the rest. At or below the threshold the pin is not
    // armed and the note is bit-identical with the mechanism off.
    //
    // The excursion: the obstacle is stepped on the bridge end's outgoing
    // wave, which is the wave arriving at the lever half a round trip
    // earlier and without half the loop's loss (a fraction of a dB below
    // 5 kHz), so its timing moves by that half trip and its size does not.
    // The pluck's released wave, integrated as the pin sees it, is the
    // first trip's excursion exactly. From the second trip the stiff
    // string's dispersion sharpens the wave's corners into precursors that
    // reach 1.1 to 1.5 times as far (steel C#3 to C#5, velocity 0.85 to 1,
    // 2026-12-19), which only
    // the loop's own filters know, so track() keeps the largest excursion
    // met since the pluck and the pin stands back to the threshold's share
    // of that. Until a larger one arrives the pin stands where the first
    // trip put it, so it meets the first trip's peak by (1 - (v_th/v)^1.4)
    // where a pin set for the whole ring would meet only the precursors.
    // 2026-12-19: the clearance had been a guessed 0.68 of an ideal
    // triangle's wave at the nominal place and force, which the real
    // releases overran 1.9 to 3.6 times at velocity 0.83 and up to 1.7
    // times at 0.5.
    static void armForPluck(protocodus::dsp::physics::UnilateralFretObstacle& obstacle,
                            Regulation& regulation,
                            double sampleRate,
                            double impedance,
                            double raisedLengthMetres,
                            double tensionNewtons,
                            const double* wave,
                            int count,
                            double mean,
                            double velocity) noexcept
    {
        namespace math = protocodus::dsp::math;
        auto setup = baseSetup(sampleRate, impedance, raisedLengthMetres, tensionNewtons);
        double peak = 0.0;
        if (wave != nullptr && count > 0 && math::IsFinite(velocity) && velocity > kClearanceVelocityThreshold
            && setup.leakHz > kLeakHz)
        {
            const double dt = 1.0 / sampleRate;
            const double leak = math::Exp(-math::kTwoPi * setup.leakHz * dt);
            double y = 0.0;
            // The first trip from rest, then once more from where it left
            // the pin: the periodic wave's own excursion.
            for (int pass = 0; pass < 2; ++pass)
                for (int k = 0; k < count; ++k)
                {
                    y = y * leak + (wave[k] - mean) * dt;
                    peak = math::Max(peak, y);
                }
        }
        if (!(peak > 0.0) || !math::IsFinite(peak))
        {
            regulation.reference = 0.0;
            regulation.largest = 0.0;
            obstacle.UpdateParameters(setup);
            return;
        }
        const double clearance = peak * math::Pow(kClearanceVelocityThreshold / velocity, kForceVelocityExponent);
        setup.clearanceMeters = clearance;
        setup.stiffness = math::Clamp(
            2.0 * math::kTwoPi * kContactBandwidthHz * impedance / (kRefPenetrationShare * clearance),
            1.6e6, 5.0e9);
        setup.grazeMeters = math::Max(1.0e-7, kGrazeShare * clearance);
        obstacle.UpdateParameters(setup);
        regulation.reference = peak;
        regulation.largest = peak;
    }

    // Each sample of an armed pin, before Step(): the excursion the wave u
    // brings, and the clearance's scale on the armed one.
    static double track(Regulation& regulation, double u, double leak, double dt) noexcept
    {
        regulation.free = protocodus::dsp::math::FlushTiny(regulation.free * leak + u * dt, 1.0e-30);
        if (regulation.free > regulation.largest)
            regulation.largest = regulation.free;
        return regulation.largest / regulation.reference;
    }

    struct Scattered
    {
        double normal;   // the normal plane's wave after the pin
        double parallel; // the parallel plane's wave after the pin
        double bridge;   // launched through the yoke arm toward the bridge
    };

    // The pin as a lossy junction on the string's two planes. It pushes
    // along the cam's tilt t, so it changes only the waves' component
    // along it, q = t . (u, p), by share * dv, and never lets |q| grow:
    // the string loses q^2 - q'^2 per unit impedance and keeps the rest of
    // its energy exactly. The power it took is what the frame can have: its
    // amplitude sqrt(q^2 - q'^2), high-passed at the pin's rebound corner (a
    // one-pole whose gain never exceeds one, so from rest it passes at most
    // the energy it is given, sample by sample), goes through the yoke arm
    // toward the bridge. One gain, the loop share, sets both; what is not
    // launched is the Hunt-Crossley heat.
    static Scattered scatter(double u, double p, double dv, double& hpState, double hpG) noexcept
    {
        namespace math = protocodus::dsp::math;
        const double q = kCamTiltCos * u + kCamTiltSin * p;
        double change = kLoopScatterShare * dv;
        if (!(math::Abs(q + change) <= math::Abs(q)))
            change = 0.0;
        const double after = q + change;
        // As a product, (q - q')(q + q') is exactly zero or of the sign of q
        // twice over, where q^2 - q'^2 could round below zero once the
        // compiler fuses it.
        const double loss = (q - after) * (q + after);
        const double amplitude = loss > 0.0 ? math::Sqrt(loss) : 0.0;
        const double hp = (amplitude - hpState) / (1.0 + hpG);
        hpState = math::FlushTiny(hpState + 2.0 * hpG * hp, 1.0e-30);
        return { u + kCamTiltCos * change, p + kCamTiltSin * change, hp };
    }
};

// ============================================================================
// Mechanism F: Physical 17 cm stereo studio microphone pair + proximity & near-field
// (Microphone.h kSchoepsMk4 + ProximityMotion.h + Spatial/NearField.h)
// ============================================================================
class StudioStereoMicCapture
{
public:
    // [spec] Duda & Martens (1998) / KU100 far-field reference distance (1.20 m).
    static constexpr double kReferenceDistanceMetres = protocodus::dsp::spatial::NearField::kReferenceMetres;
    // [estimate] +-25 deg close-studio 17 cm ORTF-derived cardioid splay facing the
    // left/right soundboard bouts at 0.50 m: cos(25 deg) = 0.906307787.
    static constexpr double kOrtfCosTheta = 0.9063077870366499;
    // [estimate] Quarter-width lateral acoustic centroid (+-0.25 * topWidth) for
    // ipsilateral/contralateral rigid-sphere near-field diffraction incidence.
    static constexpr double kBoutCentroidFraction = 0.25;
    // [estimate] Pivot frequency, 210 Hz, at which direct-path capture
    // sensitivity is referenced to unity so VU calibration holds without
    // touching outputGain. An authored value in the lyres' low strings (G3 is
    // 196 Hz, G#3 208 Hz); it is not the geometric mean of their 123-784 Hz
    // fundamentals (310 Hz), which an earlier comment gave as 280 Hz.
    static constexpr double kLevelPivotHz = 210.0;

    void prepare(double sampleRate, double micDistanceMetres, double micSpacingMetres,
                 double topWidthMetres, double soundSpeedMetresPerSec) noexcept
    {
        namespace math = protocodus::dsp::math;
        using namespace protocodus::dsp::microphones;

        const double fs = (math::IsFinite(sampleRate) && sampleRate > 0.0) ? sampleRate : 48000.0;
        const double dist = math::Max(micDistanceMetres, 0.20);
        const double halfSpace = 0.5 * math::Max(micSpacingMetres, 0.01);
        const double width = math::Max(topWidthMetres, 0.10);
        const double cSound = (math::IsFinite(soundSpeedMetresPerSec) && soundSpeedMetresPerSec > 0.0)
            ? soundSpeedMetresPerSec : 343.0;

        const double rCapsule = math::Hypot(dist, halfSpace);
        const double lateralOffset = kBoutCentroidFraction * width + halfSpace;
        const double thetaFront = math::Atan2(halfSpace, dist);
        const double thetaIpsi = math::Atan2(lateralOffset, dist);
        const double thetaContra = math::kHalfPi + thetaIpsi;
        const double rContra = math::Hypot(dist, lateralOffset);

        nearField_.Prepare(fs);
        nfMidCue_ = nearField_.Design(rCapsule, thetaFront, 1.0);
        nfSideCue_ = nearField_.Design(rCapsule, thetaIpsi, 1.0);
        const auto contraCue = nearField_.Design(rContra, thetaContra, 1.0);
        // Normalize direct-path sensitivity at kLevelPivotHz (210 Hz) across both
        // NearField diffraction and Zadvitskiy cardioid proximity so VU calibration
        // holds while preserving low-frequency proximity warmth, high-frequency
        // capsule presence, and near-field ILD stereo expansion.
        const double f2 = kLevelPivotHz * kLevelPivotHz;
        const double nf300 = (1.0 + (static_cast<double>(nfMidCue_.sections[0].m0) - 1.0)
                             * (f2 / (f2 + 300.0 * 300.0)));
        const double wPivot = math::kTwoPi * kLevelPivotHz;
        const double gEff = (kSchoepsMk4.gradient * kOrtfCosTheta)
                          / ((1.0 - kSchoepsMk4.gradient) + kSchoepsMk4.gradient * kOrtfCosTheta);
        const double proxNear = math::Hypot(1.0, gEff * cSound / (wPivot * rCapsule));
        const double proxRef = math::Hypot(1.0, gEff * cSound / (wPivot * kReferenceDistanceMetres));
        const double proxPivotGain = proxNear / math::Max(proxRef, 1.0e-6);
        const float midPivotGain = static_cast<float>(static_cast<double>(nfMidCue_.gain) * nf300 * proxPivotGain);
        if (midPivotGain > 0.1f && math::IsFinite(midPivotGain))
            nfMidCue_.gain /= midPivotGain;
        const float ildRatio = math::Clamp(
            nfSideCue_.gain / math::Max(contraCue.gain, 0.4f), 1.0f, 1.35f);
        if (midPivotGain > 0.1f && math::IsFinite(midPivotGain))
            nfSideCue_.gain = (nfSideCue_.gain / midPivotGain) * ildRatio;

        axisGain_ = Microphone::Pattern(kSchoepsMk4.gradient, kOrtfCosTheta);
        invAxisGain_ = axisGain_ > 1.0e-3 ? (1.0 / axisGain_) : 1.0;

        for (std::size_t ch = 0; ch < 2; ++ch)
        {
            proximity_[ch].Prepare(fs, cSound);
            proximity_[ch].Configure(rCapsule, kOrtfCosTheta,
                                     kReferenceDistanceMetres, 1.0,
                                     kSchoepsMk4.gradient);
            capsules_[ch].Prepare(kSchoepsMk4, fs);
            capsules_[ch].SetAngle(kOrtfCosTheta);
            capsules_[ch].SetInputScale(1.0); // pressureLeft/Right are in acoustic Pascals
        }
        reset();
    }

    // O(1) audio-thread-safe reset.
    void reset() noexcept
    {
        nfMidFilter_.Reset();
        nfSideFilter_.Reset();
        for (std::size_t ch = 0; ch < 2; ++ch)
        {
            proximity_[ch].Reset();
            capsules_[ch].Clear();
        }
        silent_ = true;
    }

    // Periodic subnormal guard (called every controlPeriod = 16 samples) so FTZ-off
    // builds on ARM64 and x86_64 never raise FE_UNDERFLOW during long decays.
    void flushTiny() noexcept
    {
        namespace math = protocodus::dsp::math;
        bool nfQuiet = true;
        for (std::size_t k = 0; k < protocodus::dsp::spatial::kNearFieldSections; ++k)
        {
            nfMidFilter_.ic1[k] = math::FlushTiny(nfMidFilter_.ic1[k], 1.0e-15f);
            nfMidFilter_.ic2[k] = math::FlushTiny(nfMidFilter_.ic2[k], 1.0e-15f);
            nfSideFilter_.ic1[k] = math::FlushTiny(nfSideFilter_.ic1[k], 1.0e-15f);
            nfSideFilter_.ic2[k] = math::FlushTiny(nfSideFilter_.ic2[k], 1.0e-15f);
            if (nfMidFilter_.ic1[k] != 0.0f || nfMidFilter_.ic2[k] != 0.0f
                || nfSideFilter_.ic1[k] != 0.0f || nfSideFilter_.ic2[k] != 0.0f)
                nfQuiet = false;
        }
        capsules_[0].FlushTiny(1.0e-30);
        capsules_[1].FlushTiny(1.0e-30);
        if (nfQuiet && lastPeak_ < 1.0e-28)
        {
            proximity_[0].Reset();
            proximity_[1].Reset();
            silent_ = true;
        }
    }

    void process(double dryLeftPa, double dryRightPa,
                 double roomSend, double wetLeftPa, double wetRightPa,
                 double& outLeftPa, double& outRightPa) noexcept
    {
        namespace math = protocodus::dsp::math;
        const double safeDL = math::IsFinite(dryLeftPa) ? dryLeftPa : 0.0;
        const double safeDR = math::IsFinite(dryRightPa) ? dryRightPa : 0.0;
        const double safeWL = math::IsFinite(wetLeftPa) ? wetLeftPa : 0.0;
        const double safeWR = math::IsFinite(wetRightPa) ? wetRightPa : 0.0;
        const double safeSend = math::IsFinite(roomSend) ? roomSend : 0.0;

        // 1. Rigid-sphere near-field distance diffraction (0.50 m vs 1.20 m) on direct sound.
        const float midIn = detail::narrowAbove(0.5 * (safeDL + safeDR), 1.0e-15f);
        const float sideIn = detail::narrowAbove(0.5 * (safeDL - safeDR), 1.0e-15f);
        const double nfMid = static_cast<double>(nfMidFilter_.Process(midIn, nfMidCue_));
        const double nfSide = static_cast<double>(nfSideFilter_.Process(sideIn, nfSideCue_));
        const double directL = math::FlushTiny(nfMid + nfSide, 1.0e-30);
        const double directR = math::FlushTiny(nfMid - nfSide, 1.0e-30);

        // 2. Zadvitskiy (DAGA 2024) exact relative cardioid proximity shelf on direct wave.
        const double proxL = proximity_[0].Process(directL);
        const double proxR = proximity_[1].Process(directR);

        // 3. Schoeps CMC 6 MK 4 studio cardioid capsules (direct on-splay + room around).
        // The capsules are non-inverting, as the free-field pressure path they
        // replace is: AculyreEngine wires the piezo against that path, so a
        // "Normal" blend adds in the low mids and "Inverted" cancels there
        // (README, How it works). 5b61c05 negated these two outputs, which
        // made the studio capture -0.99 to -1.00 correlated with the plain
        // path on every preset and note and swapped the two piezo wirings
        // (steel phrase, piezo 0.5: the blend fell from 1.8 to 5.5 dB under
        // the microphones alone); Aculyre.PhysicalRealismUpgrades holds it.
        const double aroundL = math::FlushTiny(safeSend * safeWL * axisGain_, 1.0e-30);
        const double aroundR = math::FlushTiny(safeSend * safeWR * axisGain_, 1.0e-30);
        outLeftPa = capsules_[0].Process(proxL, aroundL) * invAxisGain_;
        outRightPa = capsules_[1].Process(proxR, aroundR) * invAxisGain_;

        lastPeak_ = math::Max(math::Max(math::Abs(outLeftPa), math::Abs(outRightPa)),
                              math::Max(math::Abs(directL), math::Abs(directR)));
        silent_ = (lastPeak_ <= 1.0e-28);
    }

    [[nodiscard]] bool isSilent() const noexcept { return silent_; }

private:
    protocodus::dsp::spatial::NearField nearField_ {};
    protocodus::dsp::spatial::NearFieldCue nfMidCue_ {};
    protocodus::dsp::spatial::NearFieldCue nfSideCue_ {};
    protocodus::dsp::spatial::NearField::Filter nfMidFilter_ {};
    protocodus::dsp::spatial::NearField::Filter nfSideFilter_ {};
    std::array<protocodus::dsp::microphones::ProximityMotion, 2> proximity_ {};
    std::array<protocodus::dsp::microphones::Microphone, 2> capsules_ {};
    double axisGain_ { 1.0 };
    double invAxisGain_ { 1.0 };
    double lastPeak_ { 0.0 };
    bool silent_ { true };
};

static_assert(alignof(StudioStereoMicCapture) <= 8, "StudioStereoMicCapture must fit 8-byte Rack heap alignment");

} // namespace aculyre::detail
