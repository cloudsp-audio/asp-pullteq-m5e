#pragma once

#include "components/transformer/TransformerSourceBranch.h"
#include "devices/pullteq-m5e/PullteqM5eConfig.h"

namespace analog::pullteq_m5e {

// Spec S1: Thevenin source at the network input N_IN, 620 ohm termination included. The EMF is
// scaled so that a sample is the voltage at the unit's input terminals with every control flat;
// the flat level then does not depend on generatorOhms.
// Precondition: isValid(config).
[[nodiscard]] analog::transformer::TheveninSource
makeInputSource(const PullteqM5eConfig &config) noexcept;

} // namespace analog::pullteq_m5e
