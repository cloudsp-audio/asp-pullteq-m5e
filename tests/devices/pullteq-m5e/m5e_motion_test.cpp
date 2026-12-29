// Plan pullteq-m5e-A-T03: controls that move while audio runs.
// Not applicable: gain reduction, attack and release (no dynamics); aliasing and phase (judged
// with oversampling, a later stage).
//
// Click rule. A click is energy far above the tone that plays while the control moves. The spec
// gives no click level, so the limit comes from the plan's shortest allowed transition, 10 ms: the
// output may not hold more energy above 4 x the tone than an ideal 10 ms move between the two
// steady outputs. The ideal move is a straight line for the selectors and the key, and for the
// pots a 10 ms smoother updated every 16 samples (the plan's update interval). Below -120 dBFS
// (the null tolerance of the test standard) nothing counts as a click.
#include "common/DeviceHarness.h"
#include "devices/pullteq-m5e/PullteqM5e.h"
#include "devices/pullteq-m5e/PullteqM5eParameters.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <numbers>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using namespace analog::pullteq_m5e;
using analog_test::Buffer;
using analog_test::Channel;
using analog_test::dbToGain;
using analog_test::gainToDb;
using analog_test::Rng;
using analog_test::samplesFor;

namespace {

constexpr int kMaxBlock = 2048;
constexpr double kShortestSeconds = 0.010;
constexpr double kLongestSeconds = 0.020;
// Test standard, "Time constants": +-10 %.
constexpr double kTimeTolerance = 0.10;
// Test standard, "Envelope error": 0.5 dB peak.
constexpr double kEnvelopeToleranceDb = 0.5;
const double kNull = dbToGain(-120.0);

using Settings = std::array<double, parameterCount>;

struct Event {
    std::size_t at;
    Parameter parameter;
    double value;
};

struct Rendered {
    Buffer out;
    int tail = 0;
};

// Events are applied exactly at their sample, between two process() calls.
Rendered renderMoving(const Settings &start, const std::vector<Event> &events, const Buffer &input,
                      double rate, int blockSize) {
    PullteqM5e device;
    for (std::size_t i = 0; i < parameterCount; ++i)
        REQUIRE(device.setParameter(parameterInfo[i].id, start[i]));
    device.prepare(rate, kMaxBlock, static_cast<int>(input.size()));
    analog_test::BlockRenderer renderer(device, input);
    std::size_t position = 0;
    std::size_t next = 0;
    while (!renderer.finished()) {
        for (; next < events.size() && events[next].at == position; ++next)
            REQUIRE(
                device.setParameter(parameterInfo[events[next].parameter].id, events[next].value));
        std::size_t count =
            std::min(static_cast<std::size_t>(blockSize), input[0].size() - position);
        if (next < events.size())
            count = std::min(count, events[next].at - position);
        renderer.step(static_cast<int>(count));
        position += count;
    }
    CHECK(renderer.allocationEvents() == 0u);
    CHECK(device.getStageResetCount() == 0u);
    CHECK(analog_test::allFinite(renderer.output()));
    return {renderer.output(), device.getTailSamples()};
}

Settings with(Settings settings, Parameter parameter, double value) {
    settings[parameter] = value;
    return settings;
}

// 12th-order Butterworth high-pass: takes the tone down by about 144 dB at 4 x its frequency.
std::vector<double> highPassed(std::vector<double> x, double cutoffHz, double rate) {
    constexpr int kSections = 6;
    const double w = 2.0 * std::numbers::pi * cutoffHz / rate;
    for (int s = 0; s < kSections; ++s) {
        const double q = 0.5 / std::cos(std::numbers::pi * (2 * s + 1) / (4.0 * kSections));
        const double alpha = std::sin(w) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        const double b = 0.5 * (1.0 + std::cos(w)) / a0;
        const double a1 = -2.0 * std::cos(w) / a0;
        const double a2 = (1.0 - alpha) / a0;
        double s1 = 0.0;
        double s2 = 0.0;
        for (double &v : x) {
            const double y = b * v + s1;
            s1 = -2.0 * b * v - a1 * y + s2;
            s2 = b * v - a2 * y;
            v = y;
        }
    }
    return x;
}

enum class Move { pot, fade };

// Weight of the new setting in the ideal 10 ms move, n samples after the change.
double idealWeight(Move move, std::size_t n, double rate) {
    if (move == Move::fade)
        return std::min(1.0, static_cast<double>(n) / (kShortestSeconds * rate));
    const double updates = std::floor(static_cast<double>(n) / 16.0) + 1.0;
    return 1.0 - std::exp(-updates * 16.0 / (kShortestSeconds * rate));
}

double peakBetween(const std::vector<double> &x, std::size_t from, std::size_t to) {
    double peak = 0.0;
    for (std::size_t i = from; i < std::min(to, x.size()); ++i)
        peak = std::max(peak, std::abs(x[i]));
    return peak;
}

struct Worst {
    double marginDb = -1000.0;
    std::string where = "none";
};

// One change under a tone and under noise.
void checkChange(const std::string &name, Move move, const Settings &from, Parameter parameter,
                 double value, double rate, double toneHz, Worst &worst) {
    INFO(name << ", rate " << rate << ", tone " << toneHz << " Hz");
    const Settings to = with(from, parameter, value);
    const std::size_t change = samplesFor(rate, 0.3);
    const std::size_t window = samplesFor(rate, 0.1);
    const double cutoff = 4.0 * toneHz;
    double measured = 0.0;
    double allowed = kNull;
    const std::size_t length = change + samplesFor(rate, 0.2);
    const Buffer tone{analog_test::sine(rate, length, toneHz, dbToGain(-12.0))};
    const Buffer steadyFrom = renderMoving(from, {}, tone, rate, 64).out;
    const Buffer steadyTo = renderMoving(to, {}, tone, rate, 64).out;
    // Four moments spread over one period of the tone.
    for (int quarter = 0; quarter < 4; ++quarter) {
        const std::size_t at = change + static_cast<std::size_t>(0.25 * quarter * rate / toneHz);
        const Buffer moved = renderMoving(from, {{at, parameter, value}}, tone, rate, 64).out;
        std::vector<double> actual(length);
        std::vector<double> ideal(length);
        bool sameBefore = true;
        for (std::size_t i = 0; i < length; ++i) {
            actual[i] = moved[0][i];
            const double weight = i < at ? 0.0 : idealWeight(move, i - at, rate);
            ideal[i] = (1.0 - weight) * steadyFrom[0][i] + weight * steadyTo[0][i];
            sameBefore = sameBefore && (i >= at || moved[0][i] == steadyFrom[0][i]);
        }
        CHECK(sameBefore);
        measured =
            std::max(measured, peakBetween(highPassed(actual, cutoff, rate), at, at + window));
        allowed = std::max(allowed, peakBetween(highPassed(ideal, cutoff, rate), at, at + window));
    }
    INFO("energy above " << cutoff << " Hz: " << gainToDb(measured) << " dBFS, limit "
                         << gainToDb(allowed) << " dBFS");
    CHECK(measured <= allowed);
    const double margin = gainToDb(measured / allowed);
    if (margin > worst.marginDb)
        worst = {margin, name};

    // Noise: never louder than the louder of the two settings, and it ends on the new one.
    Rng rng(0x4015E);
    PullteqM5e probe;
    probe.prepare(rate, kMaxBlock, 1);
    const std::size_t end = change + samplesFor(rate, 0.5) +
                            static_cast<std::size_t>(std::max(0, probe.getTailSamples()));
    const Buffer noise{analog_test::whiteNoise(rng, end + samplesFor(rate, 0.1), dbToGain(-12.0))};
    const Buffer noiseFrom = renderMoving(from, {}, noise, rate, 64).out;
    const Buffer noiseTo = renderMoving(to, {}, noise, rate, 64).out;
    const Buffer noiseMoved =
        renderMoving(from, {{change + 5, parameter, value}}, noise, rate, 64).out;
    double loudest = 0.0;
    double movedPeak = 0.0;
    for (std::size_t i = change; i < change + window; ++i) {
        loudest =
            std::max({loudest, std::abs(double{noiseFrom[0][i]}), std::abs(double{noiseTo[0][i]})});
        movedPeak = std::max(movedPeak, std::abs(double{noiseMoved[0][i]}));
    }
    INFO("noise peak while moving " << gainToDb(movedPeak) << " dBFS, louder steady setting "
                                    << gainToDb(loudest) << " dBFS");
    CHECK(movedPeak <= loudest * dbToGain(kEnvelopeToleranceDb));
    const double left = analog_test::maxAbsDifference(noiseMoved, noiseTo, end);
    INFO("difference from the new setting after the move " << gainToDb(left) << " dBFS");
    CHECK(left <= kNull);
}

// Progress 0..1 from the old to the new steady output, over one tone period around each sample.
// Fades: time from 1 % to 99 %. Pots: time to 63 %, the smoother's time constant.
double transitionSeconds(Move move, const Settings &from, Parameter parameter, double value,
                         double rate) {
    const Settings to = with(from, parameter, value);
    const std::size_t change = samplesFor(rate, 0.3);
    const std::size_t length = change + samplesFor(rate, 0.3);
    double toneHz = 0.0;
    double largest = 0.0;
    Buffer tone, steadyFrom, steadyTo;
    // The tone where the two settings differ most gives the clearest reading.
    for (const double hertz : {500.0, 1000.0, 2000.0, 4000.0, 6000.0}) {
        const Buffer input{analog_test::sine(rate, length, hertz, dbToGain(-12.0))};
        Buffer a = renderMoving(from, {}, input, rate, 64).out;
        Buffer b = renderMoving(to, {}, input, rate, 64).out;
        const double difference = analog_test::maxAbsDifference(a, b, change);
        if (difference > largest) {
            largest = difference;
            toneHz = hertz;
            tone = input;
            steadyFrom = std::move(a);
            steadyTo = std::move(b);
        }
    }
    REQUIRE(largest > 0.0);
    const Buffer moved = renderMoving(from, {{change, parameter, value}}, tone, rate, 64).out;
    const auto half = static_cast<std::size_t>(0.5 * rate / toneHz);
    const auto progress = [&](std::size_t centre) {
        double top = 0.0;
        double bottom = 0.0;
        for (std::size_t i = centre - half; i < centre + half; ++i) {
            const double span = double{steadyTo[0][i]} - steadyFrom[0][i];
            top += (double{moved[0][i]} - steadyFrom[0][i]) * span;
            bottom += span * span;
        }
        return top / bottom;
    };
    const auto firstAbove = [&](double level) {
        std::size_t i = change - half;
        while (i + half < length && progress(i) < level)
            ++i;
        return static_cast<double>(i) / rate;
    };
    if (move == Move::pot)
        return firstAbove(1.0 - std::exp(-1.0)) - static_cast<double>(change) / rate;
    return firstAbove(0.99) - firstAbove(0.01);
}

void checkTransitionTime(const std::string &name, Move move, const Settings &from,
                         Parameter parameter, double value, double rate) {
    const double seconds = transitionSeconds(move, from, parameter, value, rate);
    INFO(name << ", rate " << rate << ": transition " << 1000.0 * seconds << " ms");
    CHECK(seconds >= kShortestSeconds * (1.0 - kTimeTolerance));
    CHECK(seconds <= kLongestSeconds * (1.0 + kTimeTolerance));
}

constexpr Settings kAllUp{500.0, 10.0, 1500.0, 10.0, 3000.0, 10.0, 1.0};
constexpr Settings kHalf{500.0, 5.0, 1500.0, 5.0, 3000.0, 5.0, 1.0};
constexpr double kRates[] = {44100.0, 48000.0, 192000.0};

void checkSelector(const char *name, Parameter selector, Parameter amount,
                   const std::vector<double> &panel) {
    Worst worst;
    const auto check = [&](double a, double b, double rate) {
        const std::string label =
            std::string(name) + " " + std::to_string(int(a)) + " to " + std::to_string(int(b));
        const Settings from = with(with(kHalf, amount, 10.0), selector, a);
        checkChange(label, Move::fade, from, selector, b, rate, std::min({a, b, 2000.0}), worst);
        checkTransitionTime(label, Move::fade, from, selector, b, rate);
    };
    for (std::size_t i = 0; i + 1 < panel.size(); ++i) {
        check(panel[i], panel[i + 1], 48000.0);
        check(panel[i + 1], panel[i], 48000.0);
    }
    for (const double rate : kRates) {
        check(panel.front(), panel.back(), rate);
        check(panel.back(), panel.front(), rate);
    }
    std::cout << name << ": closest to the click limit " << worst.marginDb << " dB (" << worst.where
              << ")\n";
}

} // namespace

TEST_CASE("pullteq-m5e motion: pots", "[pots]") {
    struct Pot {
        const char *name;
        Parameter amount;
        double toneHz;
    };
    Worst worst;
    for (const Pot &pot :
         {Pot{"low_peak_boost", lowPeakBoost, 500.0}, Pot{"dip_atten", dipAtten, 1500.0},
          Pot{"high_peak_boost", highPeakBoost, 2000.0}})
        for (const double rate : kRates) {
            const Settings low = with(kHalf, pot.amount, 0.0);
            const Settings high = with(kHalf, pot.amount, 10.0);
            checkChange(std::string(pot.name) + " 0 to 10", Move::pot, low, pot.amount, 10.0, rate,
                        pot.toneHz, worst);
            checkChange(std::string(pot.name) + " 10 to 0", Move::pot, high, pot.amount, 0.0, rate,
                        pot.toneHz, worst);
            // A small step, where the dial law is close to a straight line.
            checkTransitionTime(std::string(pot.name) + " 5 to 5.2", Move::pot, kHalf, pot.amount,
                                5.2, rate);
            checkTransitionTime(std::string(pot.name) + " 5 to 4.8", Move::pot, kHalf, pot.amount,
                                4.8, rate);

            // Host automation: 0 to 10 and back in one second, a new value every 64 samples.
            INFO(pot.name << " swept, rate " << rate);
            const std::size_t length = samplesFor(rate, 1.3);
            const std::size_t start = samplesFor(rate, 0.2);
            const std::size_t sweep = samplesFor(rate, 1.0);
            std::vector<Event> events;
            for (std::size_t i = 0; i <= sweep; i += 64) {
                const double t = static_cast<double>(i) / static_cast<double>(sweep);
                events.push_back({start + i, pot.amount, 10.0 * (1.0 - std::abs(2.0 * t - 1.0))});
            }
            const Buffer tone{analog_test::sine(rate, length, pot.toneHz, dbToGain(-12.0))};
            const Buffer swept = renderMoving(low, events, tone, rate, 64).out;
            const Buffer steadyLow = renderMoving(low, {}, tone, rate, 64).out;
            const Buffer steadyHigh = renderMoving(high, {}, tone, rate, 64).out;
            // The ideal pot move at the speed of this sweep, held for 16 samples per update.
            std::vector<double> actual(swept[0].begin(), swept[0].end());
            std::vector<double> ideal(length);
            for (std::size_t i = 0; i < length; ++i) {
                const double weight = i < start ? 0.0 : idealWeight(Move::pot, i - start, rate);
                ideal[i] = (1.0 - weight) * steadyLow[0][i] + weight * steadyHigh[0][i];
            }
            const double cutoff = 4.0 * pot.toneHz;
            const double measured = peakBetween(highPassed(actual, cutoff, rate), start, length);
            const double allowed =
                std::max(kNull, peakBetween(highPassed(ideal, cutoff, rate), start, length));
            INFO("sweep: " << gainToDb(measured) << " dBFS above " << cutoff << " Hz, limit "
                           << gainToDb(allowed) << " dBFS");
            CHECK(measured <= allowed);
        }
    std::cout << "pots: closest to the click limit " << worst.marginDb << " dB (" << worst.where
              << ")\n";
}

TEST_CASE("pullteq-m5e motion: low peak selector", "[selectors][selector_low]") {
    checkSelector("low_peak_freq", lowPeakFreq, lowPeakBoost, {200, 300, 500, 700, 1000});
}

TEST_CASE("pullteq-m5e motion: dip selector", "[selectors][selector_dip]") {
    checkSelector("dip_freq", dipFreq, dipAtten,
                  {200, 300, 500, 700, 1000, 1500, 2000, 3000, 4000, 5000, 7000});
}

TEST_CASE("pullteq-m5e motion: high peak selector", "[selectors][selector_high]") {
    checkSelector("high_peak_freq", highPeakFreq, highPeakBoost, {1500, 2000, 3000, 4000, 5000});
}

TEST_CASE("pullteq-m5e motion: EQ key", "[key]") {
    Worst worst;
    for (const double rate : kRates)
        for (const auto &[name, before, after] :
             {std::tuple{"key IN to OUT", 1.0, 0.0}, std::tuple{"key OUT to IN", 0.0, 1.0}}) {
            const Settings from = with(kAllUp, eqIn, before);
            for (const double toneHz : {200.0, 500.0, 2000.0})
                checkChange(name, Move::fade, from, eqIn, after, rate, toneHz, worst);
            checkTransitionTime(name, Move::fade, from, eqIn, after, rate);
        }
    std::cout << "key: closest to the click limit " << worst.marginDb << " dB (" << worst.where
              << ")\n";
}

// Plan A-T07: a change during a fade waits for its end; the latest value wins.
TEST_CASE("pullteq-m5e motion: changes during a fade end on the latest values", "[key]") {
    for (const double rate : kRates) {
        INFO("rate " << rate);
        const std::size_t at = samplesFor(rate, 0.2);
        const auto ms = [&](double milliseconds) { return samplesFor(rate, 0.001 * milliseconds); };
        const std::vector<Event> events{{at, eqIn, 0.0},
                                        {at + ms(2.0), dipFreq, 7000.0},
                                        {at + ms(4.0), lowPeakFreq, 200.0},
                                        {at + ms(5.0), eqIn, 1.0},
                                        {at + ms(7.0), dipFreq, 300.0},
                                        {at + ms(9.0), highPeakFreq, 5000.0}};
        Settings last = kAllUp;
        for (const Event &event : events)
            last[event.parameter] = event.value;
        Rng rng(0x1A7E);
        PullteqM5e probe;
        probe.prepare(rate, kMaxBlock, 1);
        const std::size_t end = at + samplesFor(rate, 0.5) +
                                static_cast<std::size_t>(std::max(0, probe.getTailSamples()));
        const Buffer noise{
            analog_test::whiteNoise(rng, end + samplesFor(rate, 0.1), dbToGain(-12.0))};
        const Buffer moved = renderMoving(kAllUp, events, noise, rate, 64).out;
        const Buffer steady = renderMoving(last, {}, noise, rate, 64).out;
        const double left = analog_test::maxAbsDifference(moved, steady, end);
        INFO("difference from the last settings " << gainToDb(left) << " dBFS");
        CHECK(left <= kNull);
    }
}

TEST_CASE("pullteq-m5e motion: moving controls give identical output at every block size",
          "[blocks]") {
    constexpr double kPanels[3][3] = {
        {200.0, 500.0, 1000.0}, {300.0, 1500.0, 7000.0}, {1500.0, 3000.0, 5000.0}};
    constexpr Parameter kSelectors[] = {lowPeakFreq, dipFreq, highPeakFreq};
    constexpr Parameter kPots[] = {lowPeakBoost, dipAtten, highPeakBoost};
    for (const double rate : analog_test::kSampleRates) {
        const Buffer input = analog_test::programSignal(rate, 2, 0xB10C5);
        // Moves at odd moments: during fades, during smoothing, and between update points.
        Rng rng(0x307E + static_cast<std::uint64_t>(rate));
        std::vector<Event> events;
        for (std::size_t at = 101; at < input[0].size();
             at += static_cast<std::size_t>(rng.uniformInt(1, 3000))) {
            const int which = rng.uniformInt(0, 6);
            const auto section = static_cast<std::size_t>(which % 3);
            if (which < 3)
                events.push_back({at, kPots[section], rng.uniform(0.0, 10.0)});
            else if (which < 6)
                events.push_back({at, kSelectors[section], kPanels[section][rng.uniformInt(0, 2)]});
            else
                events.push_back({at, eqIn, static_cast<double>(rng.uniformInt(0, 1))});
        }
        const Buffer reference = renderMoving(kHalf, events, input, rate, 1).out;
        REQUIRE_FALSE(
            analog_test::bitIdentical(reference, renderMoving(kHalf, {}, input, rate, 1).out));
        for (const int blockSize : {7, 64, 512, kMaxBlock}) {
            INFO("rate " << rate << ", block size " << blockSize << ", " << events.size()
                         << " moves");
            const Buffer out = renderMoving(kHalf, events, input, rate, blockSize).out;
            INFO(analog_test::describeDifference(reference, out));
            CHECK(analog_test::bitIdentical(reference, out));
        }
    }
}
