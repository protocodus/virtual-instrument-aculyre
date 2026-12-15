#pragma once

#include "ProtocodusDSP/Circuits/PiezoPreamp.h"

namespace aculyre {

// Converts the lyre's saddle force to element voltage and the DI return to
// force units for pickup calibration. Delegates quiet gating and electrical
// state management to protocodus::dsp::circuits::GatedPiezoPreamp.
class PiezoCircuit
{
    using Preamp = protocodus::dsp::circuits::GatedPiezoPreamp;
public:
    static constexpr int latencySamples = Preamp::latencySamples;
    using Probe = Preamp::Probe;

    void prepare(double rate) noexcept { preamp_.Prepare(rate); }
    void reset() noexcept { preamp_.Reset(); }
    void rest(double newtons) noexcept
    {
        if (protocodus::dsp::math::IsFinite(newtons))
            preamp_.AddRestingVoltage(Preamp::Design::voltsPerNewton * newtons);
    }

    double process(double newtons) noexcept
    {
        const double scale = midbandVoltsPerNewton();
        if (!protocodus::dsp::math::IsFinite(newtons) || !(scale > 0.0))
        {
            reset();
            return 0.0;
        }
        // 5 pN is a picovolt at the element, about 130 dB below its thermal noise.
        constexpr double kGateVolts = Preamp::Design::voltsPerNewton * 5.0e-12;
        const double output = preamp_.Process(Preamp::Design::voltsPerNewton * newtons, kGateVolts) / scale;
        if (!protocodus::dsp::math::IsFinite(output))
        {
            reset();
            return 0.0;
        }
        return output;
    }

    Probe probe() const noexcept { return preamp_.GetProbe(); }
    double outputVolts() const noexcept { return preamp_.OutputVolts(); }
    double midbandVoltsPerNewton() const noexcept
    {
        return Preamp::Design::voltsPerNewton * preamp_.MidbandGain();
    }
    bool isQuiet() const noexcept { return preamp_.IsQuiet(); }

private:
    friend struct PiezoCircuitTestAccess;
    Preamp preamp_ {};
};

} // namespace aculyre
