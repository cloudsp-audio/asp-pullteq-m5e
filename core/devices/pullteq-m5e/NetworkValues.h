#pragma once

#include <array>

// Spec section 4, S1 and S2: the parts of the input source and the passive network.
namespace analog::pullteq_m5e {

// Spec S1: HS-56 input transformer in the 600:600 strap.
inline constexpr double inputTurnsRatio = 1.0;
inline constexpr double inputWindingOhms = 54.6 + 55.0; // both windings, DERIVED, current part
inline constexpr double inputTerminationOhms = 620.0;   // the S2 network must not add it again

// Spec S2, circuit table.
inline constexpr double lowPeakPotOhms = 2500.0;   // VR1
inline constexpr double dipPotOhms = 2500.0;       // VR3
inline constexpr double highPeakPotOhms = 10000.0; // VR2
inline constexpr double node1ShuntOhms = 1000.0;   // R4
inline constexpr double node1ToNode2Ohms = 510.0;  // R2
inline constexpr double outputShuntOhms = 5100.0;  // R5
inline constexpr double dipSeriesOhms = 270.0;     // R6
inline constexpr double keyOutOhms = 330000.0;     // R3, R7, R8: in series with each branch at OUT

// The resistors that depend on EqParts, in ohms. Defaults: the drawing.
struct NetworkResistors {
    double lowPeakPot = lowPeakPotOhms;
    double dipPot = dipPotOhms;
    double highPeakPot = highPeakPotOhms;
    double outputShunt = outputShuntOhms;
    double dipSeries = dipSeriesOhms;
};

// NOT a spec value: stands for a wiper resting on the end of its track, as in our circuit
// calculation.
inline constexpr double wiperEndOhms = 1e-3;

// Always connected, in parallel with the switched capacitor.
inline constexpr double lowPeakFixedFarads = 0.2e-6;
inline constexpr double dipFixedFarads = 0.015e-6;
inline constexpr double highPeakFixedFarads = 0.002e-6;

// One selector position. The real resonance of henries and farads differs from panelHz by up to
// 5.2 %; the spec keeps it, so never tune these values to the panel label.
struct BranchValues {
    double panelHz;
    double henries;
    double farads;   // total: switched + fixed
    double coilOhms; // from replacement coils
};

inline constexpr std::array<BranchValues, 5> lowPeakBranches{{
    {200.0, 0.520, 1.0e-6 + lowPeakFixedFarads, 29.6},
    {300.0, 0.420, 0.47e-6 + lowPeakFixedFarads, 26.2},
    {500.0, 0.280, 0.15e-6 + lowPeakFixedFarads, 21.5},
    {700.0, 0.280, lowPeakFixedFarads, 21.5},
    {1000.0, 0.120, lowPeakFixedFarads, 13.6},
}};

inline constexpr std::array<BranchValues, 11> dipBranches{{
    {200.0, 0.420, 1.5e-6 + dipFixedFarads, 25.9},
    {300.0, 0.277, 1.0e-6 + dipFixedFarads, 20.8},
    {500.0, 0.145, 0.68e-6 + dipFixedFarads, 14.7},
    {700.0, 0.145, 0.33e-6 + dipFixedFarads, 14.7},
    {1000.0, 0.108, 0.22e-6 + dipFixedFarads, 12.5},
    {1500.0, 0.061, 0.17e-6 + dipFixedFarads, 9.5},
    {2000.0, 0.034, 0.17e-6 + dipFixedFarads, 7.2},
    {3000.0, 0.034, 0.068e-6 + dipFixedFarads, 7.2},
    {4000.0, 0.034, 0.03e-6 + dipFixedFarads, 7.2},
    {5000.0, 0.034, 0.016e-6 + dipFixedFarads, 7.2},
    {7000.0, 0.034, dipFixedFarads, 7.2},
}};

inline constexpr std::array<BranchValues, 5> highPeakBranches{{
    {1500.0, 0.625, 0.016e-6 + highPeakFixedFarads, 32.4},
    {2000.0, 0.625, 0.0082e-6 + highPeakFixedFarads, 32.4},
    {3000.0, 0.477, 0.0039e-6 + highPeakFixedFarads, 28.2},
    {4000.0, 0.477, 0.001e-6 + highPeakFixedFarads, 28.2},
    {5000.0, 0.477, highPeakFixedFarads, 28.2},
}};

} // namespace analog::pullteq_m5e
