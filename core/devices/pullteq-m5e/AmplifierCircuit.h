#pragma once

namespace analog::pullteq_m5e {

// Spec S3 to S5: the amplifier's circuit equations, solved once to fill the tables. Voltages are
// against ground. Not for the audio thread.

struct AmplifierIdle {
    double firstPlate, firstCathode, secondPlate, secondCathode, followerCathode, rail;
};

// False if the solve did not converge; `idle` must not be used then.
[[nodiscard]] bool solveIdle(AmplifierIdle &idle) noexcept;

// Second tube and follower, driven from the second grid. The slopes are per volt at that grid.
struct RearStages {
    double secondCathode, secondPlate, followerCathode;
    double gridAmps; // into the second grid and its leak resistor
    double secondPlateSlope, followerCathodeSlope, gridAmpsSlope;
};

// `stages` holds Newton's starting voltages and receives the result. loadVolts is what the output
// transformer's winding resistance and reflected load end on.
[[nodiscard]] bool solveRearStages(const AmplifierIdle &idle, double secondGridVolts,
                                   double loadVolts, RearStages &stages) noexcept;

// Open-circuit volts of the passive network that make the first tube draw plateAmps, with the
// follower at idle.
struct FirstStageInput {
    double volts, perPlateVolt, perAmp;
};
[[nodiscard]] FirstStageInput firstStageInput(const AmplifierIdle &idle, double plateVolts,
                                              double plateAmps) noexcept;
// Below this current firstStageInput continues as a straight line of cutoffOhms.
inline constexpr double cutoffAmps = 4.0e-6;
inline constexpr double cutoffOhms = 5.0e5;

// Extra input volts needed per volt at the follower's cathode, around idle.
[[nodiscard]] double feedbackFraction(const AmplifierIdle &idle) noexcept;

} // namespace analog::pullteq_m5e
