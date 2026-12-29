// Spec S1: input transformer, its winding resistance and the 620 ohm termination.
#include "devices/pullteq-m5e/InputSource.h"

#include "devices/pullteq-m5e/NetworkValues.h"

namespace analog::pullteq_m5e {

namespace {

constexpr double parallel(double a, double b) noexcept { return a * b / (a + b); }

// Spec S2: resistance from N_IN to ground with every amount at zero. The peak wipers then rest at
// the output end of their tracks and the dip wiper at ground, so no branch carries current.
constexpr double flatNetworkOhms(const NetworkResistors &ohms) noexcept {
    return ohms.lowPeakPot +
           parallel(node1ShuntOhms,
                    node1ToNode2Ohms + parallel(ohms.dipPot, ohms.highPeakPot + ohms.outputShunt));
}

} // namespace

analog::transformer::TheveninSource makeInputSource(const PullteqM5eConfig &config) noexcept {
    auto source = analog::transformer::computeTheveninSource(inputTransformerParams(config));
    const double networkOhms = flatNetworkOhms(networkResistors(config.eqParts));
    // The winding lies between the input terminals and the loaded secondary.
    const double loadOhms = parallel(inputTerminationOhms, networkOhms);
    const double networkVoltsPerInputVolt =
        inputTurnsRatio * loadOhms / (inputWindingOhms + loadOhms);
    source.emfGain = networkVoltsPerInputVolt * (1.0 + source.seriesOhms / networkOhms);
    return source;
}

} // namespace analog::pullteq_m5e
