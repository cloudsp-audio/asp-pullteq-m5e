#include "ParameterLayout.h"

#include "devices/pullteq-m5e/NetworkValues.h"
#include "devices/pullteq-m5e/PullteqM5eParameters.h"
#include "parameters/ParameterText.h"
#include "parameters/ShortNamedParameter.h"

#include <cmath>
#include <memory>
#include <vector>

namespace analog::pullteq_m5e::shell {

namespace {

using analog::parameters::ShortNamed;
using analog::parameters::ShortNames;
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

constexpr int versionHint = 1;

juce::String idOf(Parameter parameter) {
    const auto id = parameterInfo[parameter].id;
    return juce::String(id.data(), id.size());
}

// The shared frequency text rounds to whole kHz, which would show 1.5 kHz as 2 kHz.
juce::String selectorText(double hz) {
    if (hz < 1000.0)
        return juce::String(juce::roundToInt(hz)) + " Hz";
    const bool whole = std::fmod(hz, 1000.0) == 0.0;
    return juce::String(hz / 1000.0, whole ? 0 : 1) + " kHz";
}

template <std::size_t size>
void addSelector(Layout &layout, Parameter parameter, const juce::String &name,
                 ShortNames shortNames, const std::array<BranchValues, size> &positions) {
    juce::StringArray labels;
    std::vector<double> positionsHz;
    int defaultIndex = 0;
    for (const BranchValues &position : positions) {
        if (position.panelHz == parameterInfo[parameter].defaultValue)
            defaultIndex = labels.size();
        labels.add(selectorText(position.panelHz));
        positionsHz.push_back(position.panelHz);
    }
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterChoice>>(
        std::move(shortNames), juce::ParameterID{idOf(parameter), versionHint}, name, labels,
        defaultIndex,
        analog::parameters::frequencyChoiceAttributes(std::move(positionsHz), defaultIndex)));
}

void addDial(Layout &layout, Parameter parameter, const juce::String &name, ShortNames shortNames) {
    const ParameterInfo &info = parameterInfo[parameter];
    const auto minimum = static_cast<float>(info.minimum);
    const auto maximum = static_cast<float>(info.maximum);
    const auto defaultValue = static_cast<float>(info.defaultValue);
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterFloat>>(
        std::move(shortNames), juce::ParameterID{idOf(parameter), versionHint}, name,
        juce::NormalisableRange<float>(minimum, maximum, 0.01f), defaultValue,
        analog::parameters::dialAttributes(minimum, maximum, defaultValue)));
}

void addSwitch(Layout &layout, const juce::String &id, const juce::String &name,
               ShortNames shortNames, const juce::String &whenOn, const juce::String &whenOff,
               bool defaultOn) {
    layout.add(std::make_unique<ShortNamed<juce::AudioParameterBool>>(
        std::move(shortNames), juce::ParameterID{id, versionHint}, name, defaultOn,
        analog::parameters::switchAttributes(whenOn, whenOff, defaultOn)));
}

} // namespace

Layout createParameterLayout() {
    Layout layout;
    addSelector(layout, lowPeakFreq, "Low Peak Freq", {"Lo Freq", "LFrq"}, lowPeakBranches);
    addDial(layout, lowPeakBoost, "Low Peak Boost", {"Lo Boost", "LBst"});
    addSelector(layout, dipFreq, "Dip Freq", {"Dip Freq", "DFrq"}, dipBranches);
    addDial(layout, dipAtten, "Dip Atten", {"Dip Attn", "DAtn"});
    addSelector(layout, highPeakFreq, "High Peak Freq", {"Hi Freq", "HFrq"}, highPeakBranches);
    addDial(layout, highPeakBoost, "High Peak Boost", {"Hi Boost", "HBst"});
    addSwitch(layout, idOf(eqIn), "EQ In", {"EQ In", "EQIn"}, "In", "Out",
              parameterInfo[eqIn].defaultValue >= 0.5);
    addSwitch(layout, bypassId, "Bypass", {"Bypass", "Byp"}, "Bypassed", "Active", false);
    return layout;
}

double deviceValue(std::size_t parameter, float raw) noexcept {
    const auto index = static_cast<std::size_t>(juce::roundToInt(raw));
    switch (parameter) {
    case lowPeakFreq:
        return lowPeakBranches[index].panelHz;
    case dipFreq:
        return dipBranches[index].panelHz;
    case highPeakFreq:
        return highPeakBranches[index].panelHz;
    default:
        return raw;
    }
}

} // namespace analog::pullteq_m5e::shell
