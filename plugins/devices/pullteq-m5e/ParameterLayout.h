#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace analog::pullteq_m5e::shell {

constexpr const char *bypassId = "x_bypass";

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

// The device's value for a host parameter's raw value: a selector index becomes its panel Hz.
double deviceValue(std::size_t parameter, float raw) noexcept;

} // namespace analog::pullteq_m5e::shell
