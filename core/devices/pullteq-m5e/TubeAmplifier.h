#pragma once

#include "devices/pullteq-m5e/AmplifierTables.h"

namespace analog::pullteq_m5e {

// Deviations from idle, so a cleared state is the idle amplifier.
template <class Value> struct TubeAmplifierStateOf {
    Value couplingVolts{};
    Value outputCapacitorVolts{};
    Value magnetisingAmps{};
    Value feedbackCapacitorVolts{}; // second grid to second plate, at the last two samples
    Value olderFeedbackCapacitorVolts{};
    Value driveMinusInput{}; // start of the next solve
};
using TubeAmplifierState = TubeAmplifierStateOf<double>;

// Spec S3 to S6: the three tube stages in their feedback loop, with the output capacitor and the
// HS-50's inductance. The coupling capacitor, the output capacitor and the capacitor between the
// second plate and grid move; one unknown is solved per sample.
class TubeAmplifier {
  public:
    // Precondition: both > 0. The first call in the process builds the shared tables, which takes
    // milliseconds: not for the audio thread. False if the circuit did not converge; the
    // amplifier must not be used then.
    [[nodiscard]] bool prepare(double sampleRate, double outputInductanceHenries) noexcept;

    using PairState = TubeAmplifierStateOf<analog::math::DoublePair>;

    // N3 volts (open circuit) to volts at the 600 ohm load, in place. False and useless values
    // if an input or the state is invalid.
    bool process(PairState &state, analog::math::DoublePair *volts, int count) const noexcept;

    // The same for one sample of one channel. An invalid input or state clears the state and
    // gives 0.
    [[nodiscard]] double processSample(TubeAmplifierState &state, double gridVolts) const noexcept;

    // Grid to load at mid-band, without the high-end loss.
    [[nodiscard]] double smallSignalGain() const noexcept { return smallSignalGain_; }

  private:
    using DoublePair = analog::math::DoublePair;

    // What stays fixed while one sample is solved.
    struct SampleInputs {
        DoublePair gridVolts;
        DoublePair couplingVolts;
        DoublePair capacitorSiemens; // the small capacitor as a conductance and a current source
        DoublePair capacitorHistoryAmps;
        AmplifierTables::LoadPlaces loads;
    };
    struct Evaluation {
        PairPoint couplingAmps, capacitorVolts, followerVolts; // slopes per volt of drive
        PairPoint inputError;                                  // grid volts
    };
    struct Solution {
        DoublePair drive, couplingAmps, capacitorVolts, followerVolts;
    };
    [[nodiscard]] Evaluation evaluate(const SampleInputs &inputs, DoublePair drive) const noexcept;
    [[nodiscard]] Solution solve(const SampleInputs &inputs, DoublePair startDrive) const noexcept;

    const AmplifierTables *tables_ = nullptr;
    double capacitorSiemensPerStep_ = 0.0; // C / h
    double couplingVoltsPerAmp_ = 0.0;     // h / C
    double outputVoltsPerAmp_ = 0.0;       // h / C
    double magnetisingAmpsPerVolt_ = 0.0;  // h / L
    double smallSignalGain_ = 0.0;
    double idleSlope_ = 0.0; // of the input error, with the small capacitor
};

} // namespace analog::pullteq_m5e
