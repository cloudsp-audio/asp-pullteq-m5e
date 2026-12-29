#pragma once

#include "components/math/DoublePair.h"
#include "devices/pullteq-m5e/PullteqM5eConfig.h"

namespace analog::pullteq_m5e {

template <class Value> struct OutputStageStateOf {
    Value lastLoadVolts{};
    Value olderLoadVolts{};
    Value high{};
};
using OutputStageState = OutputStageStateOf<double>;

// Spec S5 and S6: the high end of the loop and both transformers. TubeAmplifier has already added
// part of the loop's loss, so that part is taken out first; MatchedAmplifier adds none. Gain 1 in
// mid-band. The low end is in the amplifiers.
class OutputStage {
  public:
    // Precondition: isValid(config), sampleRate > 0.
    void prepare(const PullteqM5eConfig &config, double sampleRate) noexcept;
    // Load volts in place, left and right together.
    void process(OutputStageStateOf<analog::math::DoublePair> &state,
                 analog::math::DoublePair *volts, int count) const noexcept;
    [[nodiscard]] double processSample(OutputStageState &state, double loadVolts) const noexcept;
    // Of the high end, for frequencies far below its poles.
    [[nodiscard]] double delaySamples() const noexcept { return delaySamples_; }

  private:
    void prepareHighEnd(double highPoleHz, double sampleRate) noexcept;

    double solvedLoopSamples_ = 0.0;
    double feedforward0_ = 1.0;
    double feedforward1_ = 0.0;
    double feedback_ = 0.0;
    double delaySamples_ = 0.0;
};

} // namespace analog::pullteq_m5e
