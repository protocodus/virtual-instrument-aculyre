#pragma once

#include "ProtocodusDSP/Math/Builtins.h"

#include <cmath>
#include <cstdint>

// Reason's SDK compiles with -fno-builtin, which makes the standard
// library's spellings of these out-of-line calls there (its square root is a
// software routine). The builtins are the same IEEE operations in line, so
// the code that runs while the instrument plays uses these; setup keeps the
// standard names. After Respira's DspMath.h.
namespace aculyre::detail
{
inline double squareRoot(double x) noexcept { return protocodus::dsp::math::Sqrt(x); }
inline double magnitude(double x) noexcept { return protocodus::dsp::math::Abs(x); }
inline bool isFinite(double x) noexcept { return protocodus::dsp::math::IsFinite(x); }
inline double floorValue(double x) noexcept { return protocodus::dsp::math::Floor(x); }

// std::lround of a positive value that fits an int.
inline int nearest(double positive) noexcept { return static_cast<int>(positive + 0.5); }

// Narrows `value` to float above `threshold` and returns 0.0f otherwise,
// raising the discarded candidate's exponent in a 64-bit SIMD lane first so
// branchless `fcvt + fcsel` codegen never converts a float-subnormal double
// and raises FE_UNDERFLOW across optimization or sanitizer levels.
inline float narrowAbove(double value, double threshold) noexcept
{
    const bool keep = magnitude(value) > threshold;
#if defined(__GNUC__) || defined(__clang__)
    typedef std::uint64_t Bits64 __attribute__((vector_size(8), aligned(8)));
    Bits64 bits;
    __builtin_memcpy(&bits, &value, sizeof(bits));
    if (!keep)
        bits |= Bits64 { 0x4000000000000000ULL };
    double safe;
    __builtin_memcpy(&safe, &bits, sizeof(safe));
#else
    const double safe = keep ? value : 1.0;
#endif
    return keep ? static_cast<float>(safe) : 0.0f;
}
} // namespace aculyre::detail
