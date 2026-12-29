#pragma once

#include "devices/pullteq-m5e/FittedEqValues.h"
#include "devices/pullteq-m5e/NetworkValues.h"

#include <array>

// Spec section 3 and S2, EqParts::secondaryReference: fit to a secondary reference, not hardware
// validation, and not the parts of a real unit. Solved together on 2026-12-29: use them as one set.
namespace analog::pullteq_m5e::secondary_reference {

// Factors on the parts of the drawing, same order as the tables in NetworkValues.h.
inline constexpr std::array<BranchFit, 5> lowPeakFits{{
    {0.8038, 1.2150}, // 200 Hz
    {0.7455, 1.3434}, // 300 Hz
    {0.7525, 1.3649}, // 500 Hz
    {0.7539, 1.2195}, // 700 Hz
    {0.8908, 1.2010}, // 1000 Hz
}};

inline constexpr std::array<BranchFit, 11> dipFits{{
    {0.8112, 1.1413}, // 200 Hz
    {0.8152, 1.2020}, // 300 Hz
    {0.7055, 1.3731}, // 500 Hz
    {0.7000, 1.3774}, // 700 Hz
    {0.7090, 1.3587}, // 1000 Hz
    {0.7125, 1.3319}, // 1500 Hz
    {0.7509, 1.3476}, // 2000 Hz
    {0.7674, 1.2735}, // 3000 Hz
    {0.8021, 1.3607}, // 4000 Hz
    {0.8462, 1.1171}, // 5000 Hz
    {0.9359, 1.0993}, // 7000 Hz
}};

inline constexpr std::array<BranchFit, 5> highPeakFits{{
    {0.8658, 1.2033}, // 1500 Hz
    {0.9221, 1.0912}, // 2000 Hz
    {0.9444, 1.1047}, // 3000 Hz
    {1.0017, 1.1357}, // 4000 Hz
    {1.1193, 0.9790}, // 5000 Hz
}};

// Fraction of the track at dials 0, 0.5, ... 10. The ends are not 0 and 1: amount 0 is not flat.
inline constexpr std::array<double, 21> lowPeakTrack{
    0.0327, 0.0858, 0.1371, 0.1884, 0.2394, 0.2927, 0.3422, 0.3935, 0.4444, 0.4962, 0.5472,
    0.5987, 0.6500, 0.7016, 0.7525, 0.8043, 0.8548, 0.9064, 0.9576, 0.9999, 1.0000,
};

inline constexpr std::array<double, 21> dipTrack{
    0.0336, 0.1058, 0.1991, 0.2955, 0.4027, 0.5082, 0.6052, 0.6909, 0.7642, 0.8236, 0.8697,
    0.9044, 0.9295, 0.9468, 0.9585, 0.9662, 0.9710, 0.9739, 0.9754, 0.9763, 0.9768,
};

inline constexpr std::array<double, 21> highPeakTrack{
    0.0676, 0.1181, 0.1653, 0.2129, 0.2598, 0.3080, 0.3547, 0.4030, 0.4506, 0.4966, 0.5443,
    0.5922, 0.6406, 0.6883, 0.7353, 0.7827, 0.8306, 0.8787, 0.9261, 0.9641, 0.9641,
};

inline constexpr NetworkResistors resistors{.lowPeakPot = 1845.0,
                                            .dipPot = 1677.0,
                                            .highPeakPot = 9676.0,
                                            .outputShunt = 4096.0,
                                            .dipSeries = 208.1};

// Defaults of PullteqM5eConfig with these parts.
inline constexpr double generatorOhms = 0.0;
inline constexpr double lowExtraOhms = 1.124;
inline constexpr double dipExtraOhms = 0.0; // all of it is in resistors.dipSeries
inline constexpr double highExtraOhms = 53.75;
inline constexpr double highPoleHz = 49705.0; // valid with loopPoleHz = 105300
// Keeps the amplifier's drive: the network passes 0.44 dB less than with the other parts.
inline constexpr double fullScaleFactor = 1.0514;

} // namespace analog::pullteq_m5e::secondary_reference
