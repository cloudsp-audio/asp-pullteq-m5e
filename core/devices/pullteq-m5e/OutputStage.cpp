// Spec S6: high end of both transformers, plus the high-end loss of the loop (S5).
#include "devices/pullteq-m5e/OutputStage.h"

#include "devices/pullteq-m5e/AmpValues.h"
#include "devices/pullteq-m5e/PairStates.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace analog::pullteq_m5e {

namespace {

constexpr double highMatchHz = 20000.0;
constexpr double highestMatchRatio = 0.45; // of the sample rate

double onePolePower(double hz, double poleHz) noexcept {
    const double ratio = hz / poleHz;
    return 1.0 / (1.0 + ratio * ratio);
}

} // namespace

void OutputStage::prepare(const PullteqM5eConfig &config, double sampleRate) noexcept {
    solvedLoopSamples_ = usesMatchedAmplifier(config) ? 0.0 : solvedLoopSeconds * sampleRate;
    prepareHighEnd(config.highPoleHz, sampleRate);
}

// Spec S6: the pole lies above half the sample rate, so the section is matched in magnitude at 0,
// 10 and 20 kHz instead of being transformed. With x = sin^2(w / 2) its power response is
// (1 + p x) / (1 + q x); two match points give two linear equations in p and q.
void OutputStage::prepareHighEnd(double highPoleHz, double sampleRate) noexcept {
    struct MatchPoint {
        double x, power;
    };
    const auto matchAt = [&](double hz) {
        const double sine = std::sin(std::numbers::pi * hz / sampleRate);
        return MatchPoint{sine * sine, onePolePower(hz, highPoleHz) * onePolePower(hz, loopPoleHz)};
    };
    const double upperHz = std::min(highMatchHz, highestMatchRatio * sampleRate);
    const MatchPoint lower = matchAt(0.5 * upperHz);
    const MatchPoint upper = matchAt(upperHz);
    const double lowerSlope = (lower.power - 1.0) / lower.x;
    const double upperSlope = (upper.power - 1.0) / upper.x;
    const double q = (lowerSlope - upperSlope) / (upper.power - lower.power);
    const double p = lowerSlope + q * lower.power;

    const double zeroRoot = std::sqrt(std::max(0.0, 1.0 + p));
    const double poleRoot = std::sqrt(std::max(0.0, 1.0 + q));
    feedforward0_ = (1.0 + zeroRoot) / (1.0 + poleRoot);
    feedforward1_ = (1.0 - zeroRoot) / (1.0 + poleRoot);
    feedback_ = (poleRoot - 1.0) / (1.0 + poleRoot);
    // Slope of the section's phase at 0 Hz: feedforward1 / (feedforward0 + feedforward1) +
    // feedback / (1 - feedback).
    delaySamples_ = 0.5 * (poleRoot - zeroRoot);
}

void OutputStage::process(OutputStageStateOf<analog::math::DoublePair> &state,
                          analog::math::DoublePair *volts, int count) const noexcept {
    using analog::math::splat;
    const auto solvedLoopSamples = splat(solvedLoopSamples_);
    const auto feedforward0 = splat(feedforward0_);
    const auto feedforward1 = splat(feedforward1_);
    const auto feedback = splat(feedback_);
    auto now = state;
    for (int i = 0; i < count; ++i) {
        const auto loadVolts = volts[i];
        // The exact inverse of the loss that the amplifier's own backward difference adds.
        const auto restored = loadVolts + solvedLoopSamples * (splat(1.5) * loadVolts -
                                                               splat(2.0) * now.lastLoadVolts +
                                                               splat(0.5) * now.olderLoadVolts);
        now.olderLoadVolts = now.lastLoadVolts;
        now.lastLoadVolts = loadVolts;

        volts[i] = feedforward0 * restored + now.high;
        now.high = feedforward1 * restored + feedback * volts[i];
    }
    state = now;
}

double OutputStage::processSample(OutputStageState &state, double loadVolts) const noexcept {
    return processAlone(*this, state, loadVolts);
}

} // namespace analog::pullteq_m5e
