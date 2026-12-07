#pragma once

#include "ProtocodusDSP/Math/Builtins.h"

// Reason's SDK compiles with -fno-builtin, which makes the standard
// library's spellings of these out-of-line calls there (its square root is a
// software routine). All arithmetic delegates to ProtocodusDSP/Math/Builtins.h;
// After Respira's DspMath.h.
namespace aculyre::detail
{
inline double squareRoot(double x) noexcept { return protocodus::dsp::math::Sqrt(x); }
inline double magnitude(double x) noexcept { return protocodus::dsp::math::Abs(x); }
inline bool isFinite(double x) noexcept { return protocodus::dsp::math::IsFinite(x); }
inline double floorValue(double x) noexcept { return protocodus::dsp::math::Floor(x); }

// std::lround of a positive value that fits an int.
inline int nearest(double positive) noexcept { return protocodus::dsp::math::RoundToInt(positive); }

// Narrows `value` to float above `threshold` and returns 0.0f otherwise,
// masking the discarded candidate before conversion so branchless
// `fcvt + fcsel` codegen on AArch64 never raises FE_UNDERFLOW on a
// float-subnormal double (delegates to Math/Builtins.h::NarrowAbove).
inline float narrowAbove(double value, float threshold) noexcept
{
    return protocodus::dsp::math::NarrowAbove(value, threshold);
}
} // namespace aculyre::detail
