#pragma once

// Spec section 4, S3 to S6: the amplifier and output transformer into the 600 ohm load.
namespace analog::pullteq_m5e {

// Spec S5: the loop's own high-end loss, as one pole. Fitted to our circuit calculation; within
// 0.001 dB of it from 5 to 30 kHz.
inline constexpr double loopPoleHz = 105300.0;
// Time constant of the part of that loss that TubeAmplifier already contains, from the idle slopes
// of its tables and the capacitor between the second plate and grid.
inline constexpr double solvedLoopSeconds = 1.46e-6;

// Spec S6: HS-50 output transformer, 5:1, and its capacitor. The inductance is a config value.
inline constexpr double outputCapacitorFarads = 2.0e-6;
inline constexpr double outputPrimaryOhms = 1245.0;
inline constexpr double outputSecondaryOhms = 60.3;
inline constexpr double outputTurnsRatio = 5.0;
inline constexpr double loadOhms = 600.0;
// The load and secondary resistance as the primary sees them, alone and with the primary's own.
inline constexpr double reflectedLoadOhms =
    outputTurnsRatio * outputTurnsRatio * (loadOhms + outputSecondaryOhms);
inline constexpr double outputBranchOhms = outputPrimaryOhms + reflectedLoadOhms;

} // namespace analog::pullteq_m5e
