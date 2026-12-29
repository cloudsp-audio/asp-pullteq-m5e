#pragma once

#include <array>

// Spec section 3 and S2, FITTED to the maker's printed curves and dial chart: not the parts of a
// real unit. Source: EQ fit of 2026-12-29, task pullteq-m5e-R1-EQ-T01.
namespace analog::pullteq_m5e {

// Factors on the parts of the drawing; 1 is the drawing. Bound: 0.9 to 1.1.
struct BranchFit {
    double henriesFactor;
    double faradsFactor;
};

// Same order as the tables in NetworkValues.h.
inline constexpr std::array<BranchFit, 5> lowPeakFits{{
    {1.0370, 0.9417}, // 200 Hz
    {1.0000, 1.0000}, // 300 Hz
    {1.0000, 1.0000}, // 500 Hz
    {1.0342, 0.9000}, // 700 Hz
    {1.1000, 0.9000}, // 1000 Hz
}};

inline constexpr std::array<BranchFit, 11> dipFits{{
    {1.0000, 1.0000}, // 200 Hz
    {1.0758, 0.9452}, // 300 Hz
    {0.9608, 1.0409}, // 500 Hz
    {0.9596, 1.0863}, // 700 Hz
    {1.0064, 1.0064}, // 1000 Hz
    {0.9738, 1.0452}, // 1500 Hz
    {1.0791, 0.9638}, // 2000 Hz
    {1.0602, 0.9432}, // 3000 Hz
    {1.0988, 0.9718}, // 4000 Hz
    {1.0621, 0.9163}, // 5000 Hz
    {1.1000, 0.9374}, // 7000 Hz
}};

// Spec S2, EqParts::factoryCurvesDipCapacitance only. The capacitance across the dip coil's tap is
// inferred, not a published part. The factors were fitted together with it: never mix them with
// dipFits.
inline constexpr double dipCoilFarads = 1.226e-9;
inline constexpr std::array<BranchFit, 11> dipFitsWithCapacitance{{
    {1.0305, 0.9751}, // 200 Hz
    {1.0684, 0.9480}, // 300 Hz
    {0.9465, 1.0439}, // 500 Hz
    {0.9441, 1.0943}, // 700 Hz
    {0.9568, 1.0461}, // 1000 Hz
    {0.9312, 1.0642}, // 1500 Hz
    {1.0157, 0.9841}, // 2000 Hz
    {1.0061, 0.9839}, // 3000 Hz
    {0.9937, 1.0179}, // 4000 Hz
    {0.9592, 0.9545}, // 5000 Hz
    {0.9761, 0.9630}, // 7000 Hz
}};

inline constexpr std::array<BranchFit, 5> highPeakFits{{
    {1.0457, 0.9727}, // 1500 Hz
    {1.0902, 0.9083}, // 2000 Hz
    {1.1000, 0.9109}, // 3000 Hz
    {1.0541, 1.0541}, // 4000 Hz
    {0.9537, 1.1000}, // 5000 Hz
}};

// Both peak pots: fraction of the track at dials 0, 1, ... 10.
inline constexpr std::array<double, 11> fittedPeakTrack{
    0.0, 0.0595, 0.1617, 0.2812, 0.3971, 0.4993, 0.5965, 0.6929, 0.7985, 0.9082, 1.0};

} // namespace analog::pullteq_m5e
