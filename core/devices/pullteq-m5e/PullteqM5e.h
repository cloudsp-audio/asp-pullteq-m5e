#pragma once

#include "components/DeviceProcessor.h"
#include "devices/pullteq-m5e/MatchedAmplifier.h"
#include "devices/pullteq-m5e/OutputStage.h"
#include "devices/pullteq-m5e/PassiveNetwork.h"
#include "devices/pullteq-m5e/PullteqM5eConfig.h"
#include "devices/pullteq-m5e/PullteqM5eParameters.h"
#include "devices/pullteq-m5e/TubeAmplifier.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace analog::pullteq_m5e {

// The whole unit, spec section 4: S1 + S2 network, S3 to S6 tube amplifier, high end and
// the 0 dB trim. The hardware is mono, so the channels are independent and identical.
class PullteqM5e final : public analog::DeviceProcessor {
  public:
    // Config is fixed per instance. Throws std::invalid_argument if it is out of range.
    explicit PullteqM5e(const PullteqM5eConfig &config = {});

    // numChannels 1..2. Throws std::runtime_error if the amplifier cannot be solved.
    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    // Clears all state and goes straight to the latest parameter values.
    void reset() noexcept override;
    // numSamples 0..maxBlockSize; numChannels <= the prepared count.
    void process(float *const *io, int numChannels, int numSamples) noexcept override;
    // IDs and units: PullteqM5eParameters.h. Values are clamped. Safe from any thread.
    bool setParameter(std::string_view id, double value) noexcept override;

    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }
    // Until the output stays below -120 dBFS after signals up to +12 dBFS; with the circuit
    // amplifier only after signals that do not clip.
    [[nodiscard]] int getTailSamples() const noexcept override;
    [[nodiscard]] int getSettleSamples() const noexcept override;
    // Spec S6: the high end of the output stage, both amplifiers. Leaves out the network, which is
    // not quite flat at amount 0 with the reference parts: below 1 us at 3 kHz, nothing at 7 kHz.
    [[nodiscard]] double getFilterDelaySamples() const noexcept override {
        return outputStage_.delaySamples();
    }
    [[nodiscard]] std::uint64_t getStageResetCount() const noexcept override {
        return stageResetCount_;
    }

  private:
    static constexpr std::size_t maxChannels = 2;
    static constexpr std::size_t dialCount = 3;
    static constexpr int stageCount = 3;

    template <class Value> struct ChannelStateOf {
        NetworkStateOf<Value> network{};
        NetworkStateOf<Value> fadingNetwork{}; // the outgoing network's, used during a fade only
        TubeAmplifierStateOf<Value> amplifier{};
        MatchedAmplifierStateOf<Value> matchedAmplifier{};
        OutputStageStateOf<Value> output{};
    };
    using ChannelState = ChannelStateOf<double>;
    using PairState = ChannelStateOf<analog::math::DoublePair>;

    using Targets = std::array<double, parameterCount>;
    [[nodiscard]] Targets loadTargets() const noexcept;
    // From readTargets_. smoothingStep: the part of the remaining way each pot moves now; 1 jumps
    // to the target. Sets controlsSettled_ if every pot has arrived.
    [[nodiscard]] NetworkControls readControls(double smoothingStep) noexcept;
    void updateControls() noexcept;
    void startFade() noexcept;
    [[nodiscard]] bool isFading() const noexcept { return fadeIndex_ < fadeLength_; }
    // Up to controlInterval samples. One of the two may be null; its state then stays as it is.
    void processRun(float *left, float *right, int numSamples) noexcept;
    [[nodiscard]] bool isSilentRun(const float *left, const float *right,
                                   int numSamples) const noexcept;
    // For a silent run: clears the stages that have faded out, in signal order.
    void restStages() noexcept;
    // False and nothing changed if a value was invalid; processChannel() then sorts it out.
    [[nodiscard]] bool processPair(PairState &state, float *left, float *right,
                                   int numSamples) const noexcept;
    void processChannel(ChannelState &state, float *samples, int numSamples) noexcept;
    [[nodiscard]] double processNetwork(ChannelState &state, double inputVolts,
                                        int fadeIndex) const noexcept;

    PullteqM5eConfig config_;
    PassiveNetwork network_;
    PassiveNetwork fadingNetwork_; // the outgoing selector and key setting during a fade
    TubeAmplifier amplifier_;      // prepared and used only without the matched one
    MatchedAmplifier matchedAmplifier_;
    OutputStage outputStage_;
    PairState channels_{};
    std::array<std::atomic<double>, parameterCount> targets_;
    Targets readTargets_{};
    bool controlsSettled_ = false; // appliedControls_ is all that readTargets_ asks for
    std::array<double, dialCount> smoothedDials_{};
    NetworkControls appliedControls_;
    bool usesMatchedAmplifier_ = true;
    double driveScale_ = 1.0;  // network volts to the amplifier's input unit
    double outputScale_ = 1.0; // amplifier output to output sample
    double smoothingStep_ = 1.0;
    double sampleRate_ = 48000.0;
    int fadeLength_ = 1;
    int fadeIndex_ = 1;          // samples faded so far; fadeLength_ when idle
    int samplesUntilUpdate_ = 0; // runs on across process() calls
    // Network, matched amplifier, output stage: the first so many have state 0 and input 0, so
    // their output is 0 and they are skipped.
    int restingStages_ = 0;
    int maxBlockSize_ = 0;
    std::size_t numChannels_ = 0;
    std::uint64_t stageResetCount_ = 0;
};

} // namespace analog::pullteq_m5e
