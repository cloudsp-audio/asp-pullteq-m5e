#pragma once

// Spec section 4, S3 to S6 replaced by five explicit steps. FITTED to a secondary reference, not
// hardware validation, and not the values of real parts. Levels: 1.0 is 0 dBFS at the output with
// every amount at 0.
namespace analog::pullteq_m5e::matched {

inline constexpr double lowCornerHz = 0.653; // input transformer and output

// Not fitted: +40 dBFS, far above the fit. Without it one absurd sample would leave a transformer
// offset that takes many seconds to fade.
inline constexpr double inputLimit = 100.0;

// Input transformer: the gain changes with the flux.
inline constexpr double fluxReferenceHz = 50.127;
inline constexpr double fluxGain = -0.03022; // per unit of flux
inline constexpr double fluxWidth = 2.400;
// The largest flux the fit covered: 40 Hz at +18 dBFS. Beyond it the gain stays as it is there;
// without this it would reach 0 and invert.
inline constexpr double fluxLimit = 7.943 * fluxReferenceHz / 40.0;

// Grid current, and the bias it builds up.
inline constexpr double gridLimit = 20.0;
inline constexpr double gridThreshold = 0.5889;
inline constexpr double gridKnee = 1.164;
inline constexpr double gridDrop = 0.1325;
inline constexpr double chargeSeconds = 0.0339;
inline constexpr double releaseSeconds = 0.1318;

// Tube curve.
inline constexpr double bendSquare = 0.002181;
inline constexpr double bendCube = -0.0002554;
inline constexpr double positiveLimit = 2.510;
inline constexpr double negativeLimit = 4.977;

} // namespace analog::pullteq_m5e::matched
