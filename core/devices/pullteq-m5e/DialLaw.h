#pragma once

#include "devices/pullteq-m5e/FittedEqValues.h"
#include "devices/pullteq-m5e/PullteqM5eParameters.h"
#include "devices/pullteq-m5e/SecondaryReferenceEqValues.h"

#include <algorithm>
#include <array>
#include <cstddef>

// Spec section 3 "Dial law": dial to pot fraction.
namespace analog::pullteq_m5e {

// linear: both peak pots (Type J "U"). counterClockwiseLog: the dip pot (Type J "B").
// fittedPeak: both peak pots, FITTED to the maker's dial chart.
// reference...: one per pot, fit to a secondary reference, not hardware validation.
enum class Taper {
    linear,
    counterClockwiseLog,
    fittedPeak,
    referenceLowPeak,
    referenceDip,
    referenceHighPeak
};

namespace dial_law {

inline constexpr double rotationStepPercent = 5.0;
using TaperTable = std::array<double, 21>; // percent of the track at rotations 0, 5, ... 100 %

// Digitised from the pot maker's chart; reading error 1 % of the track, 2 % where B is steep.
inline constexpr TaperTable linearPercent{0.0,  1.8,  5.3,  10.1, 15.1, 20.3, 25.8,
                                          31.7, 37.6, 43.1, 49.5, 55.4, 61.7, 67.1,
                                          73.2, 79.1, 84.6, 89.8, 95.4, 98.2, 100.0};
inline constexpr TaperTable logChartPercent{100.0, 99.3, 94.3, 86.8, 72.1, 55.7, 40.7,
                                            28.6,  20.1, 14.0, 10.2, 6.8,  4.2,  3.7,
                                            2.3,   1.1,  0.7,  0.4,  0.2,  0.0,  0.0};

// The B chart falls clockwise; the dip wiper fraction is 1 minus the chart value.
constexpr TaperTable complement(const TaperTable &percent) noexcept {
    TaperTable result{};
    for (std::size_t i = 0; i < percent.size(); ++i)
        result[i] = 100.0 - percent[i];
    return result;
}

// Three-point slope at an end of the table, limited so that the curve cannot overshoot.
constexpr double endSlope(double nearest, double next) noexcept {
    return std::clamp(1.5 * nearest - 0.5 * next, 0.0, 3.0 * nearest);
}

// Slopes per table step of the monotone cubic (PCHIP): harmonic mean of the neighbouring chords.
// The table must not fall.
template <std::size_t Size>
constexpr std::array<double, Size> monotoneSlopes(const std::array<double, Size> &values) noexcept {
    std::array<double, Size> slopes{};
    const std::size_t last = values.size() - 1;
    for (std::size_t i = 1; i < last; ++i) {
        const double below = values[i] - values[i - 1];
        const double above = values[i + 1] - values[i];
        if (below > 0.0 && above > 0.0)
            slopes[i] = 2.0 * below * above / (below + above);
    }
    slopes[0] = endSlope(values[1] - values[0], values[2] - values[1]);
    slopes[last] = endSlope(values[last] - values[last - 1], values[last - 1] - values[last - 2]);
    return slopes;
}

template <std::size_t Size> struct TaperCurve {
    std::array<double, Size> values;
    std::array<double, Size> slopes;

    explicit constexpr TaperCurve(const std::array<double, Size> &track) noexcept
        : values(track), slopes(monotoneSlopes(track)) {}

    // position counts table steps.
    [[nodiscard]] constexpr double at(double position) const noexcept {
        const std::size_t i = std::min(static_cast<std::size_t>(position), values.size() - 2);
        const double t = position - static_cast<double>(i);
        const double u = 1.0 - t;
        // Written around values[i], so a level stretch of the table stays exactly level.
        return values[i] + (values[i + 1] - values[i]) * t * t * (3.0 - 2.0 * t) +
               t * u * (slopes[i] * u - slopes[i + 1] * t);
    }
};

inline constexpr TaperCurve linearCurve{linearPercent};
inline constexpr TaperCurve dipCurve{complement(logChartPercent)};
inline constexpr TaperCurve fittedPeakCurve{fittedPeakTrack}; // one table step per dial number
inline constexpr TaperCurve referenceLowPeakCurve{secondary_reference::lowPeakTrack};
inline constexpr TaperCurve referenceDipCurve{secondary_reference::dipTrack};
inline constexpr TaperCurve referenceHighPeakCurve{secondary_reference::highPeakTrack};
inline constexpr double referenceStepsPerDial = 2.0;

constexpr double rotationPosition(double dial) noexcept {
    const double rotationPercent = 3.2 + 9.36 * dial;
    return rotationPercent / rotationStepPercent;
}

// Rescaled so that dial 0 and dialMaximum are the exact ends of the track.
template <const auto &curve> [[nodiscard]] constexpr double fraction(double dial) noexcept {
    constexpr double first = curve.at(rotationPosition(0.0));
    constexpr double span = curve.at(rotationPosition(dialMaximum)) - first;
    return std::clamp((curve.at(rotationPosition(dial)) - first) / span, 0.0, 1.0);
}

} // namespace dial_law

// Exactly 0 at dial 0 and exactly 1 at dialMaximum, except the reference tapers, which read their
// table there too. Positions outside are clamped, NaN counts as dial 0.
[[nodiscard]] constexpr double potFraction(Taper taper, double dial) noexcept {
    const double referencePosition =
        dial > 0.0 ? dial_law::referenceStepsPerDial * std::min(dial, dialMaximum) : 0.0;
    if (taper == Taper::referenceLowPeak)
        return dial_law::referenceLowPeakCurve.at(referencePosition);
    if (taper == Taper::referenceDip)
        return dial_law::referenceDipCurve.at(referencePosition);
    if (taper == Taper::referenceHighPeak)
        return dial_law::referenceHighPeakCurve.at(referencePosition);
    if (!(dial > 0.0))
        return 0.0;
    if (dial >= dialMaximum)
        return 1.0;
    switch (taper) {
    case Taper::counterClockwiseLog:
        return dial_law::fraction<dial_law::dipCurve>(dial);
    case Taper::fittedPeak:
        return dial_law::fittedPeakCurve.at(dial);
    default:
        break;
    }
    return dial_law::fraction<dial_law::linearCurve>(dial);
}

} // namespace analog::pullteq_m5e
