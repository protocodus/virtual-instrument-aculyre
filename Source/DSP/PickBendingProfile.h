#pragma once

#include "ProtocodusDSP/Math/Builtins.h"
#include "ProtocodusDSP/Math/FastMath.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace aculyre::pickBending
{
namespace detail
{
struct StepCoefficients
{
    double stepU { 1.0 };
    double stepTau { 1.0 };
    double coeffA { 0.0 };
    double coeffB { 0.0 };
    double intHom { 0.0 };
    double intA { 0.0 };
    double intB { 0.0 };
};

inline StepCoefficients makeStepCoefficients(double duration, double lengthSamples, double tau) noexcept
{
    StepCoefficients c;
    c.stepU = protocodus::dsp::math::Exp(-duration / lengthSamples);
    const double intV = -lengthSamples * protocodus::dsp::math::Expm1(-duration / lengthSamples);
    if (!(tau > 0.0))
    {
        c.intA = intV;
        c.intB = intV;
        return c;
    }

    c.stepTau = protocodus::dsp::math::Exp(-duration / tau);
    c.intHom = tau * (-protocodus::dsp::math::Expm1(-duration / tau));

    const double ratio = tau / lengthSamples;
    const double delta = (duration / tau) * (1.0 - ratio);
    if (protocodus::dsp::math::Abs(delta) < 1.0e-4)
    {
        const double taylor = 1.0 + delta * (0.5 + delta * (1.0 / 6.0 + delta * (1.0 / 24.0 + delta / 120.0)));
        c.coeffA = (duration / tau) * c.stepTau * taylor;
    }
    else if (delta > 0.0)
    {
        c.coeffA = c.stepU * (-protocodus::dsp::math::Expm1(-delta)) / (1.0 - ratio);
    }
    else
    {
        c.coeffA = c.stepTau * (-protocodus::dsp::math::Expm1(delta)) / (ratio - 1.0);
    }

    c.coeffB = (-protocodus::dsp::math::Expm1(-duration * (1.0 / lengthSamples + 1.0 / tau))) / (1.0 + ratio);
    c.intA = intV - tau * c.coeffA;
    c.intB = intV - tau * c.coeffB;
    return c;
}
} // namespace detail

// Static, pinned stiff string: q_n / q_n,flex = 1 / (1 + B n^2) at the same
// applied force (Woodhouse, Acta Acustica 90 (2004), §3.1).
//
// In unit round-trip phase, the screening operator is (1 - w^2 d^2/dphase^2)^-1
// with w = sqrt(B) / (2 pi). Because Aculyre's pluck is a point release
// (sigma = 0), the periodic screened Green response is the exact periodic
// Laplace kernel, so the bending correction v_bend = v_stiff - v_flex on each
// piecewise-constant interval [0, t1], [t1, t2], [t2, P] is a sum of two
// exponentials exp(-(t - a)/u) and exp(-(b - t)/u) with u = w P. Both the
// periodic steady-state one-pole offset y0 and the cell integrals integrate
// in closed form in O(count) with no substepping or normal-Laplace erfc pass.
template<std::size_t capacity>
inline double applyPointPluckBending(std::array<double, capacity>& wave, double period, double position,
                                     double high, double low, double tau, double inharmonicity) noexcept
{
    if (!(inharmonicity > 0.0))
        return 0.0;
    const double width = protocodus::dsp::math::Sqrt(inharmonicity) / (2.0 * protocodus::dsp::math::kPi);
    if (!(width > 0.0))
        return 0.0;

    period = std::clamp(period, 1.0, static_cast<double>(capacity));
    position = std::clamp(position, 0.0, 1.0);
    const int count = static_cast<int>(protocodus::dsp::math::Ceil(period));
    const double lengthSamples = width * period;
    const double t1 = 0.5 * position * period;
    const double t2 = period - t1;
    if (!(t1 > 0.0) || !(t2 > t1))
        return 0.0;

    const double delta = high - low;
    const double invTwoD = 0.5 / (-protocodus::dsp::math::Expm1(-period / lengthSamples));
    const double c0Minus = delta * invTwoD
        * (protocodus::dsp::math::Exp(-t2 / lengthSamples) - protocodus::dsp::math::Exp(-t1 / lengthSamples));
    const double c0Plus = -delta * invTwoD * (-protocodus::dsp::math::Expm1(-(t2 - t1) / lengthSamples));
    const double c1 = delta * invTwoD * (-protocodus::dsp::math::Expm1(-2.0 * t1 / lengthSamples));

    struct Segment
    {
        double start;
        double end;
        double cMinus;
        double cPlus;
    };
    const std::array<Segment, 3> segments { {
        { 0.0, t1, c0Minus, c0Plus },
        { t1, t2, c1, c1 },
        { t2, period, c0Plus, c0Minus },
    } };

    // Find the periodic steady-state y(0) in 3 exact segment steps (O(1)).
    double y0 = 0.0;
    if (tau > 0.0)
    {
        double state = 0.0;
        for (const auto& seg : segments)
        {
            const double span = seg.end - seg.start;
            const auto step = detail::makeStepCoefficients(span, lengthSamples, tau);
            state = state * step.stepTau + seg.cMinus * step.coeffA + seg.cPlus * step.coeffB;
        }
        y0 = state / (-protocodus::dsp::math::Expm1(-period / tau));
    }

    const detail::StepCoefficients unitStep = detail::makeStepCoefficients(1.0, lengthSamples, tau);
    const double growCutoff = 40.0 * lengthSamples;

    double state = y0;
    std::size_t segIndex = 0;
    double decaying = segments[0].cMinus;
    for (int cell = 0; cell < count; ++cell)
    {
        double time = static_cast<double>(cell);
        const double cellEnd = std::min(cell + 1.0, period);
        double integral = 0.0;
        while (time < cellEnd)
        {
            while (segIndex < 2 && time >= segments[segIndex].end)
            {
                ++segIndex;
                decaying = segments[segIndex].cMinus
                    * protocodus::dsp::math::Exp(-(time - segments[segIndex].start) / lengthSamples);
            }
            const auto& seg = segments[segIndex];
            const double next = std::min(cellEnd, seg.end);
            const double duration = next - time;
            const bool fullCell = duration == 1.0;
            const auto step = fullCell ? unitStep : detail::makeStepCoefficients(duration, lengthSamples, tau);

            const double remainingToEnd = seg.end - next;
            const double growingAtNext = remainingToEnd < growCutoff
                ? seg.cPlus * protocodus::dsp::math::Exp(-remainingToEnd / lengthSamples)
                : 0.0;

            integral += state * step.intHom + decaying * step.intA + growingAtNext * step.intB;
            if (tau > 0.0)
                state = state * step.stepTau + decaying * step.coeffA + growingAtNext * step.coeffB;

            decaying *= step.stepU;
            time = next;
        }
        wave[static_cast<std::size_t>(cell)] += integral;
    }

    return y0;
}
} // namespace aculyre::pickBending
