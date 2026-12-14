#pragma once

#include "ProtocodusDSP/Pickups/ContinuousPluckRelease.h"

#include <array>
#include <cstddef>

namespace aculyre::detail
{
inline double releasedStart(double period, double position, double high, double low, double tau) noexcept
{
    return protocodus::dsp::pickups::ReleasedStart(period, position, high, low, tau);
}

template<std::size_t capacity>
int releasedPluck(std::array<double, capacity>& wave, double period, double position,
                  double high, double low, double tau) noexcept
{
    return protocodus::dsp::pickups::ReleasedPluck(wave, period, position, high, low, tau);
}

template<std::size_t capacity>
inline double applyStiffBending(std::array<double, capacity>& wave, double period, double position,
                                double high, double low, double tau, double inharmonicity) noexcept
{
    return protocodus::dsp::pickups::ApplyPointPluckBending(wave, period, position, high, low, tau, inharmonicity);
}

using ReleaseUnloading = protocodus::dsp::pickups::ReleaseUnloading;

inline ReleaseUnloading releaseUnloading(double period, double position, double high, double low,
                                         double tau, double stiffStartOffset = 0.0) noexcept
{
    return protocodus::dsp::pickups::ComputeReleaseUnloading(period, position, high, low, tau, stiffStartOffset);
}
} // namespace aculyre::detail
