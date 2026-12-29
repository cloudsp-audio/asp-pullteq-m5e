#pragma once

// Spec section 4, S3 to S5: tubes and circuit parts of the amplifier.
namespace analog::pullteq_m5e {

// Koren's triode law. gridShiftVolts is added to the grid voltage in the plate current only.
struct Triode {
    double mu, exponent, kg1, kp, kvb, gridShiftVolts;
};

// 12AX7 constants as published by Koren. The grid shifts are FITTED (D-282): they put the plates at
// the drawing's 180 V and 140 V. The second one has low confidence (spec S4).
inline constexpr Triode firstTriode{100.0, 1.4, 1060.0, 600.0, 300.0, -0.09326269195};
inline constexpr Triode secondTriode{100.0, 1.4, 1060.0, 600.0, 300.0, 0.57895469468};
// 6AQ5 with plate and screen tied, FITTED to the maker's triode curves.
inline constexpr Triode followerTriode{9.423328553,  1.4168255133,  1769.5094466,
                                       60.424098109, 2995.98556827, 0.0};

// Grid current of all three: assumed values.
inline constexpr double gridKneePerVolt = 20.0;
inline constexpr double gridOhms = 2000.0;

// Source resistance of the passive network at N3, one value for every setting.
inline constexpr double networkOutputOhms = 3.5e3;

inline constexpr double supplyVolts = 350.0;
inline constexpr double railDropOhms = 22.0e3; // to the first two plates' +320 V
inline constexpr double firstPlateOhms = 200.0e3;
inline constexpr double firstCathodeOhms = 150.0;
inline constexpr double secondGridLeakOhms = 330.0e3;
inline constexpr double couplingFarads = 0.047e-6; // first plate to second grid
inline constexpr double secondPlateOhms = 220.0e3;
// Second plate to second grid: the 10 pF part and 2.4 pF inside the tube.
inline constexpr double secondPlateToGridFarads = 12.4e-12;
inline constexpr double secondCathodeOhms = 1800.0;
inline constexpr double feedbackOhms = 20.0e3; // also the follower's cathode resistor

} // namespace analog::pullteq_m5e
