#pragma once

#include "ProtocodusDSP/Circuits/PiezoPreamp.h"

namespace aculyre {

// Converts the lyre's saddle force to element voltage and the DI return to
// force units for pickup calibration. The electrical histories stay live
// until they settle below the preamp noise floor.
class PiezoCircuit
{
    using Preamp = protocodus::dsp::circuits::PiezoPreamp;
public:
    static constexpr int latencySamples = Preamp::latencySamples;
    using Probe = Preamp::Probe;

    void prepare(double rate) noexcept { preamp_.Prepare(rate); quiet_ = true; }
    void reset() noexcept { preamp_.Reset(); quiet_ = true; }
    void rest(double newtons) noexcept
    {
        if (protocodus::dsp::math::IsFinite(newtons) && preamp_.MidbandGain() > 0.0)
        {
            preamp_.AddRestingVoltage(Preamp::Design::voltsPerNewton * newtons);
            quiet_ = false;
        }
    }

    double process(double newtons) noexcept
    {
        if (!protocodus::dsp::math::IsFinite(newtons) || preamp_.MidbandGain() <= 0.0)
        {
            reset();
            return 0.0;
        }
        // 5 pN is a picovolt at the element, about 130 dB below its thermal noise.
        const double input = protocodus::dsp::math::Abs(newtons) < 5.0e-12 ? 0.0 : newtons;
        if (input == 0.0 && quiet_)
            return 0.0;
        quiet_ = false;
        preamp_.Process(Preamp::Design::voltsPerNewton * input);
        if (input == 0.0 && preamp_.IsQuiet())
            reset();
        const double output = preamp_.OutputVolts() / midbandVoltsPerNewton();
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

private:
    friend struct PiezoCircuitTestAccess;
    Preamp preamp_ {};
    bool quiet_ { true };
};

} // namespace aculyre
