#pragma once

#include "components/math/DoublePair.h"

// WARNING: the amplifier's solver is most of the plugin's cost. Without this MSVC keeps its steps
// as separate functions and passes every value through memory, which costs 13 % more.
#if defined(_MSC_VER)
#define PULLTEQ_M5E_HOT __forceinline
#else
#define PULLTEQ_M5E_HOT inline __attribute__((always_inline))
#endif

namespace analog::pullteq_m5e {

struct TablePoint {
    double value, slope;
};

// The same for the left and the right channel.
struct PairPoint {
    analog::math::DoublePair value, slope;
};

// Value and slope of one channel's table point as one register.
[[nodiscard]] PULLTEQ_M5E_HOT analog::math::DoublePair loadPoint(const TablePoint &point) noexcept {
#if defined(ANALOG_DOUBLE_PAIR_SSE2)
    return {_mm_loadu_pd(&point.value)};
#else
    return analog::math::pairOf(point.value, point.slope);
#endif
}

[[nodiscard]] PULLTEQ_M5E_HOT PairPoint sortChannels(analog::math::DoublePair leftPoint,
                                                     analog::math::DoublePair rightPoint) noexcept {
#if defined(ANALOG_DOUBLE_PAIR_SSE2)
    return {{_mm_unpacklo_pd(leftPoint.v, rightPoint.v)},
            {_mm_unpackhi_pd(leftPoint.v, rightPoint.v)}};
#else
    using namespace analog::math;
    return {pairOf(leftOf(leftPoint), leftOf(rightPoint)),
            pairOf(rightOf(leftPoint), rightOf(rightPoint))};
#endif
}

// The point between two others: fraction 0 gives `from`.
[[nodiscard]] PULLTEQ_M5E_HOT analog::math::DoublePair
blend(analog::math::DoublePair from, analog::math::DoublePair to,
      analog::math::DoublePair fraction) noexcept {
    return from + fraction * (to - from);
}

// clampPair() in half the instructions; not-a-number passes through both.
[[nodiscard]] PULLTEQ_M5E_HOT analog::math::DoublePair
limitPair(analog::math::DoublePair value, double lowest, double highest) noexcept {
#if defined(ANALOG_DOUBLE_PAIR_SSE2)
    return {_mm_min_pd(_mm_set1_pd(highest), _mm_max_pd(_mm_set1_pd(lowest), value.v))};
#else
    return analog::math::clampPair(value, analog::math::splat(lowest),
                                   analog::math::splat(highest));
#endif
}

} // namespace analog::pullteq_m5e
