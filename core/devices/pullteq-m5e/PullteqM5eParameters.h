#pragma once

#include <array>
#include <cstddef>
#include <string_view>

// Spec section 3 "Parameters". PROPOSED: the IDs freeze at the first release.
namespace analog::pullteq_m5e {

enum Parameter : std::size_t {
    lowPeakFreq,
    lowPeakBoost,
    dipFreq,
    dipAtten,
    highPeakFreq,
    highPeakBoost,
    eqIn,
    parameterCount
};

struct ParameterInfo {
    std::string_view id;
    double minimum;
    double maximum;
    double defaultValue;
};

inline constexpr double dialMaximum = 10.0;

// Frequencies in Hz, pots as dial positions, eq_in 0 (Out) or 1 (In).
inline constexpr std::array<ParameterInfo, parameterCount> parameterInfo{{
    {"low_peak_freq", 200.0, 1000.0, 500.0},
    {"low_peak_boost", 0.0, dialMaximum, 0.0},
    {"dip_freq", 200.0, 7000.0, 1500.0},
    {"dip_atten", 0.0, dialMaximum, 0.0},
    {"high_peak_freq", 1500.0, 5000.0, 3000.0},
    {"high_peak_boost", 0.0, dialMaximum, 0.0},
    {"eq_in", 0.0, 1.0, 1.0},
}};

} // namespace analog::pullteq_m5e
