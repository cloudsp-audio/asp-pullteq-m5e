#pragma once

#include "components/math/DoublePair.h"

namespace analog::pullteq_m5e {

template <class Value> struct MatchedAmplifierStateOf {
    Value offset{};
    Value flux{};
    Value bias{};
    Value corner{};
};
using MatchedAmplifierState = MatchedAmplifierStateOf<double>;

// Spec S3 to S6 as a fit to a secondary reference, not hardware validation: input transformer, grid
// bias, tube limits and low corner, without a solver or tables. Gain 1 for small signals.
class MatchedAmplifier {
  public:
    // Precondition: sampleRate > 0.
    void prepare(double sampleRate) noexcept;

    using PairState = MatchedAmplifierStateOf<analog::math::DoublePair>;

    // Samples in place, 1.0 = 0 dBFS. False and useless values if an input or the state is invalid.
    bool process(PairState &state, analog::math::DoublePair *samples, int count) const noexcept;

    // The same for one sample of one channel. An invalid input or state clears the state and
    // gives 0.
    [[nodiscard]] double processSample(MatchedAmplifierState &state, double sample) const noexcept;

  private:
    double cornerStep_ = 0.0; // tan(pi * corner / sample rate)
    double cornerGain_ = 1.0;
    double chargeStep_ = 0.0;
    double releaseStep_ = 0.0;
};

} // namespace analog::pullteq_m5e
