// Spec S3 to S6: one implicit step of the amplifier per sample.
#include "devices/pullteq-m5e/TubeAmplifier.h"

#include "devices/pullteq-m5e/AmpValues.h"
#include "devices/pullteq-m5e/PairStates.h"
#include "devices/pullteq-m5e/TubeValues.h"

#include <limits>

namespace analog::pullteq_m5e {

using namespace analog::math;

namespace {

constexpr double primaryToLoad = loadOhms / (outputTurnsRatio * (loadOhms + outputSecondaryOhms));

// The point's value after a step back of `excess`, in the channels that take it.
PULLTEQ_M5E_HOT DoublePair followIf(PairMask isShort, const PairPoint &point,
                                    DoublePair excess) noexcept {
    return select(isShort, point.value - excess * point.slope, point.value);
}

} // namespace

// inputError: the grid voltage this drive needs, minus the one that is there. Rises with drive.
PULLTEQ_M5E_HOT TubeAmplifier::Evaluation TubeAmplifier::evaluate(const SampleInputs &inputs,
                                                                  DoublePair drive) const noexcept {
    constexpr double lowestSlope = 1.0e-3;
    const AmplifierTables::RearState rear = tables_->rearState(drive, inputs.loads);
    const PairPoint grid = rear.secondGridVolts;
    const PairPoint capacitorVolts{grid.value - rear.secondPlateVolts.value,
                                   grid.slope - rear.secondPlateVolts.slope};
    const PairPoint couplingAmps{
        rear.gridAmps.value + inputs.capacitorSiemens * capacitorVolts.value -
            inputs.capacitorHistoryAmps,
        rear.gridAmps.slope + inputs.capacitorSiemens * capacitorVolts.slope};

    const DoublePair firstPlateVolts = grid.value + inputs.couplingVolts;
    const DoublePair plateOhms = splat(firstPlateOhms);
    const AmplifierTables::FirstStage first = tables_->firstStage(
        firstPlateVolts, splat(-1.0) * firstPlateVolts / plateOhms - couplingAmps.value);
    const DoublePair feedback = splat(tables_->feedback());
    const DoublePair error = first.volts + feedback * rear.followerVolts.value - inputs.gridVolts;
    const DoublePair errorSlope = first.perPlateVolt * grid.slope -
                                  first.perAmp * (grid.slope / plateOhms + couplingAmps.slope) +
                                  feedback * rear.followerVolts.slope;
    return {couplingAmps,
            capacitorVolts,
            rear.followerVolts,
            {error, maxPair(errorSlope, splat(lowestSlope))}};
}

// Newton inside a bracket. Near the limits Newton alone can jump back and forth, so the bracket is
// halved when a step leaves it or the error did not at least halve. A step past the drive limit
// tries the limit itself, which is the solution if the error still points outward there. A channel
// that has settled keeps its solution while the other one goes on.
PULLTEQ_M5E_HOT TubeAmplifier::Solution TubeAmplifier::solve(const SampleInputs &inputs,
                                                             DoublePair startDrive) const noexcept {
    constexpr int maxRounds = 32;
    constexpr int freeRounds = 2; // before the error must halve
    constexpr double lastStepVolts = 0.003;
    // A short step alone is not enough: from a steep slope it can end past a bend with most of the
    // error left. So the curve must be nearly straight there, or the error itself small. Band and
    // reach are measured on the tables, not derived.
    constexpr double lowestStraightSlope = 0.97; // times the idle slope
    constexpr double highestStraightSlope = 1.07;
    constexpr double straightReachVolts = 0.55;
    constexpr double closeErrorVolts = 0.00003; // -80 dBFS at the largest output per grid volt
    constexpr double driveLimitVolts = 30.0;
    // Just outside the limits, so that a limit not yet tried lies inside the bracket.
    constexpr double bracketVolts = driveLimitVolts + 1.0e-9;

    DoublePair low = splat(-bracketVolts);
    DoublePair high = splat(bracketVolts);
    DoublePair lastError = splat(std::numeric_limits<double>::max());
    DoublePair drive = limitPair(startDrive, -driveLimitVolts, driveLimitVolts);
    Solution solution{};
    PairMask isOpen = maskOf(3);
    for (int round = 0;; ++round) {
        const Evaluation now = evaluate(inputs, drive);
        const DoublePair excess = now.inputError.value / now.inputError.slope; // minus the step
        const DoublePair error = abs(now.inputError.value);
        const PairMask isStraight =
            (splat(lowestStraightSlope * idleSlope_) < now.inputError.slope) &
            (now.inputError.slope < splat(highestStraightSlope * idleSlope_)) &
            (abs(drive) < splat(straightReachVolts));
        const PairMask isShort =
            (abs(excess) < splat(lastStepVolts)) & (isStraight | (error < splat(closeErrorVolts)));
        // Short enough to follow the slopes instead of reading the tables again.
        const Solution latest{select(isShort, drive - excess, drive),
                              followIf(isShort, now.couplingAmps, excess),
                              followIf(isShort, now.capacitorVolts, excess),
                              followIf(isShort, now.followerVolts, excess)};
        if (round == 0 && bitsOf(isShort) == 3)
            return latest;
        solution = {select(isOpen, latest.drive, solution.drive),
                    select(isOpen, latest.couplingAmps, solution.couplingAmps),
                    select(isOpen, latest.capacitorVolts, solution.capacitorVolts),
                    select(isOpen, latest.followerVolts, solution.followerVolts)};
        const DoublePair next = limitPair(drive - excess, -driveLimitVolts, driveLimitVolts);
        const PairMask isHeldAtLimit = (next <= drive) & (drive <= next);
        isOpen = isOpen & ~(isShort | isHeldAtLimit);
        if (bitsOf(isOpen) == 0 || round == maxRounds - 1)
            return solution;

        const PairMask isTooHigh = excess > splat(0.0);
        high = select(isTooHigh, drive, high);
        low = select(isTooHigh, low, drive);
        PairMask mustHalve = (next <= low) | (high <= next);
        if (round >= freeRounds)
            mustHalve = mustHalve |
                        ((error > splat(0.5) * lastError) & (abs(next) < splat(driveLimitVolts)));
        drive = select(mustHalve, splat(0.5) * (low + high), next);
        lastError = error;
    }
}

bool TubeAmplifier::prepare(double sampleRate, double outputInductanceHenries) noexcept {
    tables_ = AmplifierTables::shared();
    if (tables_ == nullptr)
        return false;
    capacitorSiemensPerStep_ = secondPlateToGridFarads * sampleRate;
    couplingVoltsPerAmp_ = 1.0 / (couplingFarads * sampleRate);
    outputVoltsPerAmp_ = 1.0 / (outputCapacitorFarads * sampleRate);
    magnetisingAmpsPerVolt_ = 1.0 / (outputInductanceHenries * sampleRate);

    SampleInputs idleInputs{};
    idleInputs.loads = AmplifierTables::placeLoads(splat(0.0));
    const Evaluation idle = evaluate(idleInputs, splat(0.0));
    idleInputs.capacitorSiemens = splat(1.5 * capacitorSiemensPerStep_);
    idleSlope_ = leftOf(evaluate(idleInputs, splat(0.0)).inputError.slope);
    smallSignalGain_ = leftOf(idle.followerVolts.slope) / leftOf(idle.inputError.slope) *
                       reflectedLoadOhms / outputBranchOhms * primaryToLoad;
    return true;
}

bool TubeAmplifier::process(PairState &state, DoublePair *volts, int count) const noexcept {
    const DoublePair loadOhmsSeen = splat(reflectedLoadOhms);
    const DoublePair siemensPerStep = splat(capacitorSiemensPerStep_);
    const DoublePair capacitorSiemens = splat(1.5 * capacitorSiemensPerStep_);
    PairState now = state;
    for (int i = 0; i < count; ++i) {
        // The large capacitors keep their voltage of the last sample during the solve. The small
        // one uses the second-order backward difference.
        const DoublePair gridVolts = volts[i];
        const DoublePair loadVolts = now.outputCapacitorVolts - loadOhmsSeen * now.magnetisingAmps;
        const DoublePair startDrive = gridVolts + now.driveMinusInput;
        // Not-a-number must not become a table index.
        if (!areFinite(startDrive + loadVolts + now.couplingVolts))
            return false;
        const SampleInputs inputs{
            .gridVolts = gridVolts,
            .couplingVolts = now.couplingVolts,
            .capacitorSiemens = capacitorSiemens,
            .capacitorHistoryAmps = siemensPerStep * (splat(2.0) * now.feedbackCapacitorVolts -
                                                      splat(0.5) * now.olderFeedbackCapacitorVolts),
            .loads = AmplifierTables::placeLoads(loadVolts)};
        const Solution solution = solve(inputs, startDrive);

        // Spec S6: output capacitor and transformer.
        const DoublePair outputAmps =
            (solution.followerVolts - loadVolts) / splat(outputBranchOhms);
        const DoublePair primaryVolts = (outputAmps - now.magnetisingAmps) * loadOhmsSeen;

        now.couplingVolts = now.couplingVolts + splat(couplingVoltsPerAmp_) * solution.couplingAmps;
        now.outputCapacitorVolts =
            now.outputCapacitorVolts + splat(outputVoltsPerAmp_) * outputAmps;
        now.magnetisingAmps = now.magnetisingAmps + splat(magnetisingAmpsPerVolt_) * primaryVolts;
        now.olderFeedbackCapacitorVolts = now.feedbackCapacitorVolts;
        now.feedbackCapacitorVolts = solution.capacitorVolts;
        now.driveMinusInput = solution.drive - gridVolts;
        volts[i] = primaryVolts * splat(primaryToLoad);
    }
    state = now;
    return true;
}

double TubeAmplifier::processSample(TubeAmplifierState &state, double gridVolts) const noexcept {
    TubeAmplifierState idle{};
    PairState states = joinStates(state, idle);
    DoublePair volts = pairOf(gridVolts, 0.0);
    if (!process(states, &volts, 1)) {
        state = {};
        return 0.0;
    }
    splitStates(states, state, idle);
    return leftOf(volts);
}

} // namespace analog::pullteq_m5e
