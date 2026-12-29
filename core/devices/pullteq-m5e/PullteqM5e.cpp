// Spec sections 3 (controls), 4 (stages S1 to S6) and 5 (whole-device behaviour).
#include "devices/pullteq-m5e/PullteqM5e.h"

#include "components/realtime/ScopedDenormalFlush.h"
#include "devices/pullteq-m5e/DialLaw.h"
#include "devices/pullteq-m5e/NetworkValues.h"
#include "devices/pullteq-m5e/PairStates.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace analog::pullteq_m5e {

namespace {

// Controls are read, and the network recalculated if they moved, once per this many samples.
constexpr int controlInterval = 16;
constexpr double smoothingSeconds = 0.02;
constexpr double settledDialDistance = 1.0e-4;
constexpr double fadeSeconds = 0.015;
// Measured with tones that do not clip and 1000 H: at most 2.14 s to -120 dB after 20 Hz, 1.8 s
// after 200 Hz. The last part is the coupling capacitor, which recovers with about 0.34 s inside
// the feedback loop. After clipping it holds more charge and needs up to 4.4 s.
constexpr double normalTailSeconds = 2.2;
// With MatchedAmplifier, whose low corners recover with 0.24 s: at most 3.73 s until the output
// stays below -120 dBFS after a +12 dBFS tone, every amount at 10.
constexpr double matchedTailSeconds = 3.8;
// At most 3.03 s to -120 dB after tones at 0 dBFS. Apart from the tail because an oversampling
// switch runs two instances for this long.
constexpr double matchedSettleSeconds = 3.1;

// A state below this in silence is cleared. The smallest input is about 1e-45, and 1e-80 is far
// below the last digit of a double made from it and of the float output, so no output value
// changes.
constexpr double restLimit = 1.0e-80;

template <class State> bool clearIfFadedOut(State &state) noexcept {
    using namespace analog::math;
    using Pairs = std::array<DoublePair, sizeof(State) / sizeof(DoublePair)>;
    for (const DoublePair value : std::bit_cast<Pairs>(state))
        if (bitsOf(abs(value) < splat(restLimit)) != 3)
            return false;
    state = {};
    return true;
}

// Integers, because -0 and denormals compare equal to 0.
bool isPositiveZero(float sample) noexcept { return std::bit_cast<std::uint32_t>(sample) == 0; }

// std::isfinite is a function call in MSVC.
bool isFinite(float sample) noexcept {
    return std::abs(sample) <= std::numeric_limits<float>::max();
}

float finiteOrZero(float sample) noexcept { return isFinite(sample) ? sample : 0.0f; }

template <std::size_t Size>
int nearestPosition(const std::array<BranchValues, Size> &table, double hz) noexcept {
    const auto distance = [hz](const BranchValues &branch) {
        return std::abs(branch.panelHz - hz);
    };
    const auto nearest =
        std::min_element(table.begin(), table.end(),
                         [&](const auto &a, const auto &b) { return distance(a) < distance(b); });
    return static_cast<int>(nearest - table.begin());
}

bool sameSwitches(const NetworkControls &a, const NetworkControls &b) noexcept {
    return a.lowPosition == b.lowPosition && a.dipPosition == b.dipPosition &&
           a.highPosition == b.highPosition && a.keyIn == b.keyIn;
}

// Equal-gain smoothstep: starts and ends with zero slope.
double incomingWeight(double t) noexcept { return t * t * (3.0 - 2.0 * t); }

} // namespace

PullteqM5e::PullteqM5e(const PullteqM5eConfig &config)
    : config_(config), usesMatchedAmplifier_(usesMatchedAmplifier(config)) {
    if (!isValid(config))
        throw std::invalid_argument("PullteqM5e: configuration out of range");
    for (std::size_t i = 0; i < parameterCount; ++i)
        targets_[i].store(parameterInfo[i].defaultValue);
}

void PullteqM5e::prepare(double sampleRate, int maxBlockSize, int numChannels) {
    sampleRate_ = sampleRate;
    maxBlockSize_ = std::max(maxBlockSize, 0);
    numChannels_ =
        static_cast<std::size_t>(std::clamp(numChannels, 0, static_cast<int>(maxChannels)));
    smoothingStep_ = 1.0 - std::exp(-controlInterval / (smoothingSeconds * sampleRate));
    fadeLength_ = std::max(1, static_cast<int>(std::lround(fadeSeconds * sampleRate)));
    network_.prepare(config_, sampleRate);
    outputStage_.prepare(config_, sampleRate);
    // Spec section 3 "Flat gain": the trim that makes flat 0 dB at 1 kHz for small signals.
    // OutputStage has gain 1 there, and so has MatchedAmplifier, which needs the trim before it.
    if (usesMatchedAmplifier_) {
        matchedAmplifier_.prepare(sampleRate);
        driveScale_ = 1.0 / (network_.flatGain() * config_.fullScaleVolts);
    } else {
        if (!amplifier_.prepare(sampleRate, config_.outputInductanceHenries))
            throw std::runtime_error("PullteqM5e: the amplifier did not converge");
        const double trim = 1.0 / (network_.flatGain() * amplifier_.smallSignalGain());
        outputScale_ = trim / config_.fullScaleVolts;
    }
    reset();
}

// stageResetCount_ counts over the instance's life and is not cleared.
void PullteqM5e::reset() noexcept {
    channels_ = {};
    restingStages_ = 0;
    readTargets_ = loadTargets();
    appliedControls_ = readControls(1.0);
    network_.setControls(appliedControls_);
    fadeIndex_ = fadeLength_;
    samplesUntilUpdate_ = 0;
}

PullteqM5e::Targets PullteqM5e::loadTargets() const noexcept {
    Targets targets{};
    for (std::size_t i = 0; i < parameterCount; ++i)
        targets[i] = targets_[i].load();
    return targets;
}

NetworkControls PullteqM5e::readControls(double smoothingStep) noexcept {
    constexpr std::array<Parameter, dialCount> dialParameters{lowPeakBoost, dipAtten,
                                                              highPeakBoost};
    controlsSettled_ = true;
    for (std::size_t dial = 0; dial < dialCount; ++dial) {
        const double target = readTargets_[dialParameters[dial]];
        const double distance = target - smoothedDials_[dial];
        const bool arrives = smoothingStep >= 1.0 || std::abs(distance) < settledDialDistance;
        smoothedDials_[dial] = arrives ? target : smoothedDials_[dial] + smoothingStep * distance;
        controlsSettled_ = controlsSettled_ && arrives;
    }
    const bool isReference = config_.eqParts == EqParts::secondaryReference;
    const Taper peakTaper = config_.eqParts == EqParts::drawing ? Taper::linear : Taper::fittedPeak;
    const Taper lowTaper = isReference ? Taper::referenceLowPeak : peakTaper;
    const Taper dipTaper = isReference ? Taper::referenceDip : Taper::counterClockwiseLog;
    const Taper highTaper = isReference ? Taper::referenceHighPeak : peakTaper;
    return {.lowFraction = potFraction(lowTaper, smoothedDials_[0]),
            .dipFraction = potFraction(dipTaper, smoothedDials_[1]),
            .highFraction = potFraction(highTaper, smoothedDials_[2]),
            .lowPosition = nearestPosition(lowPeakBranches, readTargets_[lowPeakFreq]),
            .dipPosition = nearestPosition(dipBranches, readTargets_[dipFreq]),
            .highPosition = nearestPosition(highPeakBranches, readTargets_[highPeakFreq]),
            .keyIn = readTargets_[eqIn] >= 0.5};
}

// Pots are smoothed. A selector or key change is a crossfade between two networks, because sweeping
// the parts would sweep the peak through the frequencies in between. A change during a fade waits
// for its end; the latest value then wins.
void PullteqM5e::updateControls() noexcept {
    const Targets targets = loadTargets();
    if (controlsSettled_ && targets == readTargets_)
        return;
    readTargets_ = targets;
    NetworkControls controls = readControls(smoothingStep_);
    if (!sameSwitches(controls, appliedControls_)) {
        if (isFading()) {
            controls.lowPosition = appliedControls_.lowPosition;
            controls.dipPosition = appliedControls_.dipPosition;
            controls.highPosition = appliedControls_.highPosition;
            controls.keyIn = appliedControls_.keyIn;
            controlsSettled_ = false;
        } else {
            startFade();
        }
    }
    if (controls != appliedControls_) {
        network_.setControls(controls);
        appliedControls_ = controls;
    }
}

// Both networks go on from the present currents and charges.
void PullteqM5e::startFade() noexcept {
    fadingNetwork_ = network_;
    channels_.fadingNetwork = channels_.network;
    fadeIndex_ = 0;
}

void PullteqM5e::process(float *const *io, int numChannels, int numSamples) noexcept {
    const analog::realtime::ScopedDenormalFlush denormalGuard;
    if (io == nullptr)
        return;
    const std::size_t channels =
        std::min(static_cast<std::size_t>(std::max(numChannels, 0)), numChannels_);
    const int samples = std::min(numSamples, maxBlockSize_);
    for (int start = 0; start < samples;) {
        if (samplesUntilUpdate_ == 0) {
            updateControls();
            samplesUntilUpdate_ = controlInterval;
        }
        const int count = std::min(samplesUntilUpdate_, samples - start);
        const auto samplesOf = [&](std::size_t channel) {
            return channel < channels && io[channel] != nullptr ? io[channel] + start : nullptr;
        };
        processRun(samplesOf(0), samplesOf(1), count);
        fadeIndex_ = std::min(fadeIndex_ + count, fadeLength_);
        samplesUntilUpdate_ -= count;
        start += count;
    }
}

void PullteqM5e::processRun(float *left, float *right, int numSamples) noexcept {
    if (left == nullptr && right == nullptr)
        return;
    if (isSilentRun(left, right, numSamples)) {
        restStages();
        if (restingStages_ == stageCount)
            return; // the samples are 0 already
    } else {
        restingStages_ = 0;
    }
    const bool isAlone = left == nullptr || right == nullptr;
    std::array<float, controlInterval> silence{};
    const PairState before = channels_;
    if (processPair(channels_, left != nullptr ? left : silence.data(),
                    right != nullptr ? right : silence.data(), numSamples)) {
        if (isAlone)
            channels_ =
                left != nullptr ? takeSides(channels_, before) : takeSides(before, channels_);
        return;
    }
    ChannelState leftState{};
    ChannelState rightState{};
    splitStates(channels_, leftState, rightState);
    if (left != nullptr)
        processChannel(leftState, left, numSamples);
    if (right != nullptr)
        processChannel(rightState, right, numSamples);
    channels_ = joinStates(leftState, rightState);
}

// Only with the matched amplifier: the circuit amplifier is not known to settle at exactly 0.
bool PullteqM5e::isSilentRun(const float *left, const float *right, int numSamples) const noexcept {
    return usesMatchedAmplifier_ && left != nullptr && right != nullptr && controlsSettled_ &&
           !isFading() && std::all_of(left, left + numSamples, isPositiveZero) &&
           std::all_of(right, right + numSamples, isPositiveZero);
}

void PullteqM5e::restStages() noexcept {
    if (restingStages_ == 0 && clearIfFadedOut(channels_.network))
        restingStages_ = 1;
    if (restingStages_ == 1 && clearIfFadedOut(channels_.matchedAmplifier))
        restingStages_ = 2;
    if (restingStages_ == 2 && clearIfFadedOut(channels_.output))
        restingStages_ = 3;
}

bool PullteqM5e::processPair(PairState &state, float *left, float *right,
                             int numSamples) const noexcept {
    using namespace analog::math;
    std::array<DoublePair, controlInterval> volts{};
    const DoublePair fullScaleVolts = splat(config_.fullScaleVolts);
    for (int i = 0; i < numSamples; ++i)
        volts[i] = fullScaleVolts * pairOf(finiteOrZero(left[i]), finiteOrZero(right[i]));

    PairState now = state;
    if (isFading()) {
        auto outgoing = volts;
        fadingNetwork_.process(now.fadingNetwork, outgoing.data(), numSamples);
        network_.process(now.network, volts.data(), numSamples);
        for (int i = 0; i < numSamples && fadeIndex_ + i + 1 < fadeLength_; ++i) {
            const double place = static_cast<double>(fadeIndex_ + i + 1) / fadeLength_;
            volts[i] = outgoing[i] + splat(incomingWeight(place)) * (volts[i] - outgoing[i]);
        }
    } else if (restingStages_ < 1) {
        network_.process(now.network, volts.data(), numSamples);
    }
    for (int i = 0; i < numSamples; ++i)
        volts[i] = splat(driveScale_) * volts[i];
    const bool isAmplified =
        restingStages_ >= 2 ||
        (usesMatchedAmplifier_
             ? matchedAmplifier_.process(now.matchedAmplifier, volts.data(), numSamples)
             : amplifier_.process(now.amplifier, volts.data(), numSamples));
    if (!isAmplified)
        return false;
    outputStage_.process(now.output, volts.data(), numSamples);

    std::array<float, controlInterval> leftResult{};
    std::array<float, controlInterval> rightResult{};
    bool isValid = true;
    for (int i = 0; i < numSamples; ++i) {
        const DoublePair sample = splat(outputScale_) * volts[i];
        leftResult[i] = static_cast<float>(leftOf(sample));
        rightResult[i] = static_cast<float>(rightOf(sample));
        isValid = isValid && isFinite(leftResult[i]) && isFinite(rightResult[i]);
    }
    if (!isValid)
        return false;
    std::copy_n(leftResult.begin(), numSamples, left);
    std::copy_n(rightResult.begin(), numSamples, right);
    state = now;
    return true;
}

// Sample by sample, so that an invalid one resets this channel from there on.
void PullteqM5e::processChannel(ChannelState &state, float *samples, int numSamples) noexcept {
    for (int i = 0; i < numSamples; ++i) {
        const double inputVolts = config_.fullScaleVolts * finiteOrZero(samples[i]);
        const double gridVolts =
            driveScale_ * processNetwork(state, inputVolts, fadeIndex_ + i + 1);
        const double loadVolts =
            usesMatchedAmplifier_
                ? matchedAmplifier_.processSample(state.matchedAmplifier, gridVolts)
                : amplifier_.processSample(state.amplifier, gridVolts);
        samples[i] =
            static_cast<float>(outputScale_ * outputStage_.processSample(state.output, loadVolts));
        // The amplifier turns an invalid grid voltage into 0, so that is checked by itself.
        if (!std::isfinite(gridVolts) || !std::isfinite(samples[i])) {
            state = {};
            samples[i] = 0.0f;
            ++stageResetCount_;
        }
    }
}

// fadeIndex: this sample's place in the fade, counted from 1; fadeLength_ and above is its end.
double PullteqM5e::processNetwork(ChannelState &state, double inputVolts,
                                  int fadeIndex) const noexcept {
    const double incoming = network_.processSample(state.network, inputVolts);
    if (fadeIndex >= fadeLength_)
        return incoming;
    const double outgoing = fadingNetwork_.processSample(state.fadingNetwork, inputVolts);
    const double weight = incomingWeight(static_cast<double>(fadeIndex) / fadeLength_);
    return outgoing + weight * (incoming - outgoing);
}

bool PullteqM5e::setParameter(std::string_view id, double value) noexcept {
    if (!std::isfinite(value))
        return false;
    for (std::size_t i = 0; i < parameterCount; ++i)
        if (parameterInfo[i].id == id) {
            targets_[i].store(
                std::clamp(value, parameterInfo[i].minimum, parameterInfo[i].maximum));
            return true;
        }
    return false;
}

int PullteqM5e::getTailSamples() const noexcept {
    const double seconds = usesMatchedAmplifier_ ? matchedTailSeconds : normalTailSeconds;
    return static_cast<int>(std::ceil(seconds * sampleRate_));
}

int PullteqM5e::getSettleSamples() const noexcept {
    const double seconds = usesMatchedAmplifier_ ? matchedSettleSeconds : normalTailSeconds;
    return static_cast<int>(std::ceil(seconds * sampleRate_));
}

} // namespace analog::pullteq_m5e
