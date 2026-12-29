#pragma once

#include "components/math/DoublePair.h"

#include <array>
#include <bit>
#include <cstddef>
#include <limits>

namespace analog::pullteq_m5e {

// The stages work on both channels at once. Between runs each channel keeps its own state, so a
// channel can be reset, or left out, by itself. Both conversions need a State that holds nothing
// but its value type.

template <template <class> class State>
[[nodiscard]] State<analog::math::DoublePair> joinStates(const State<double> &left,
                                                         const State<double> &right) noexcept {
    constexpr std::size_t count = sizeof(State<double>) / sizeof(double);
    using Values = std::array<double, count>;
    const auto leftValues = std::bit_cast<Values>(left);
    const auto rightValues = std::bit_cast<Values>(right);
    std::array<analog::math::DoublePair, count> joined{};
    for (std::size_t i = 0; i < count; ++i)
        joined[i] = analog::math::pairOf(leftValues[i], rightValues[i]);
    return std::bit_cast<State<analog::math::DoublePair>>(joined);
}

template <template <class> class State>
void splitStates(const State<analog::math::DoublePair> &joined, State<double> &left,
                 State<double> &right) noexcept {
    constexpr std::size_t count = sizeof(State<double>) / sizeof(double);
    const auto pairs = std::bit_cast<std::array<analog::math::DoublePair, count>>(joined);
    std::array<double, count> leftValues{};
    std::array<double, count> rightValues{};
    for (std::size_t i = 0; i < count; ++i) {
        leftValues[i] = analog::math::leftOf(pairs[i]);
        rightValues[i] = analog::math::rightOf(pairs[i]);
    }
    left = std::bit_cast<State<double>>(leftValues);
    right = std::bit_cast<State<double>>(rightValues);
}

// The left channel of one state with the right channel of another.
template <template <class> class State>
[[nodiscard]] State<analog::math::DoublePair>
takeSides(const State<analog::math::DoublePair> &left,
          const State<analog::math::DoublePair> &right) noexcept {
    constexpr std::size_t count = sizeof(State<double>) / sizeof(double);
    using Pairs = std::array<analog::math::DoublePair, count>;
    auto pairs = std::bit_cast<Pairs>(left);
    const auto rightPairs = std::bit_cast<Pairs>(right);
    const analog::math::PairMask leftOnly = analog::math::maskOf(1);
    for (std::size_t i = 0; i < count; ++i)
        pairs[i] = analog::math::select(leftOnly, pairs[i], rightPairs[i]);
    return std::bit_cast<State<analog::math::DoublePair>>(pairs);
}

// Neither channel is infinite or not-a-number.
[[nodiscard]] inline bool areFinite(analog::math::DoublePair values) noexcept {
    const auto largest = analog::math::splat(std::numeric_limits<double>::max());
    return analog::math::bitsOf(analog::math::abs(values) <= largest) == 3;
}

// One channel's sample through a stage that works on pairs; the other channel stays at idle.
template <template <class> class State, class Stage>
[[nodiscard]] double processAlone(const Stage &stage, State<double> &state, double value) noexcept {
    State<double> idle{};
    auto states = joinStates(state, idle);
    auto values = analog::math::pairOf(value, 0.0);
    stage.process(states, &values, 1);
    splitStates(states, state, idle);
    return analog::math::leftOf(values);
}

} // namespace analog::pullteq_m5e
