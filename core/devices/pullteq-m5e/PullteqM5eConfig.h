#pragma once

#include "components/transformer/TransformerSourceBranch.h"
#include "devices/pullteq-m5e/NetworkValues.h"
#include "devices/pullteq-m5e/SecondaryReferenceEqValues.h"

#include <cmath>

namespace analog::pullteq_m5e {

// drawing: the published parts and pot chart. factoryCurves: both FITTED, see FittedEqValues.h.
// factoryCurvesDipCapacitance: the same with an inferred, FITTED capacitance across the dip coil.
// secondaryReference: fit to a secondary reference, not hardware validation, see
// SecondaryReferenceEqValues.h. It also selects MatchedAmplifier; the others use TubeAmplifier.
enum class EqParts { drawing, factoryCurves, factoryCurvesDipCapacitance, secondaryReference };

[[nodiscard]] constexpr NetworkResistors networkResistors(EqParts parts) noexcept {
    return parts == EqParts::secondaryReference ? secondary_reference::resistors
                                                : NetworkResistors{};
}

// Spec section 3 "Code-level settings": fixed per instance, not plugin parameters.
struct PullteqM5eConfig {
    // WARNING: the defaults below follow this value, so give it in the initializer,
    // {.eqParts = ...}. Assigning it later leaves the other parts' values in place.
    EqParts eqParts = EqParts::secondaryReference;
    double generatorOhms =
        either(secondary_reference::generatorOhms, 600.0); // >= 0; with the winding at most 100 000
    // FITTED, spec S2: unknown losses in series with each branch, not real parts. >= 0
    double lowExtraOhms = either(secondary_reference::lowExtraOhms, 58.0);
    double dipExtraOhms = either(secondary_reference::dipExtraOhms, 80.0);
    double highExtraOhms = either(secondary_reference::highExtraOhms, 385.0);
    // > 0; instantaneous volts at sample 1.0. FITTED to a secondary reference (1 kHz, 1 % THD), not
    // hardware validation; 9.76 before
    double fullScaleVolts = 6.00 * either(secondary_reference::fullScaleFactor, 1.0);
    double outputInductanceHenries = 1000.0;                              // > 0; FITTED, spec S6
    double highPoleHz = either(secondary_reference::highPoleHz, 72800.0); // > 0; FITTED, spec S6

    [[nodiscard]] constexpr double either(double reference, double other) const noexcept {
        return eqParts == EqParts::secondaryReference ? reference : other;
    }
};

[[nodiscard]] inline bool usesMatchedAmplifier(const PullteqM5eConfig &config) noexcept {
    return config.eqParts == EqParts::secondaryReference;
}

// Spec S1: generator and winding resistance in series, terminated by 620 ohm.
[[nodiscard]] inline analog::transformer::TransformerSourceParams
inputTransformerParams(const PullteqM5eConfig &config) noexcept {
    return {config.generatorOhms + inputWindingOhms, inputTurnsRatio, inputTerminationOhms};
}

[[nodiscard]] inline bool isValid(const PullteqM5eConfig &config) noexcept {
    const auto isResistance = [](double ohms) { return std::isfinite(ohms) && ohms >= 0.0; };
    const auto isPositive = [](double value) { return std::isfinite(value) && value > 0.0; };
    return isResistance(config.generatorOhms) &&
           analog::transformer::isValid(inputTransformerParams(config)) &&
           isResistance(config.lowExtraOhms) && isResistance(config.dipExtraOhms) &&
           isResistance(config.highExtraOhms) && isPositive(config.fullScaleVolts) &&
           isPositive(config.outputInductanceHenries) && isPositive(config.highPoleHz);
}

} // namespace analog::pullteq_m5e
