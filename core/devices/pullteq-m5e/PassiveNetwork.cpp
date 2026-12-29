// Spec S1 + S2: the passive network with its source, solved as one circuit.
#include "devices/pullteq-m5e/PassiveNetwork.h"

#include "devices/pullteq-m5e/FittedEqValues.h"
#include "devices/pullteq-m5e/InputSource.h"
#include "devices/pullteq-m5e/NetworkValues.h"
#include "devices/pullteq-m5e/PairStates.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace analog::pullteq_m5e {

namespace {

using analog::math::DoublePair;
using analog::math::splat;
using analog::network::SeriesRlcValues;

constexpr std::size_t nodeCount = 7;
using Matrix = analog::math::SquareMatrix<nodeCount>;

// Spec S2 node names: N_IN, W1, N1, N2, W3, W2, N3.
enum Node : int { ground = -1, input, lowWiper, node1, node2, dipWiper, highWiper, output };

struct NodePair {
    Node from;
    Node to;
};

enum Branch : std::size_t { lowPeak, dip, highPeak };

constexpr std::array<NodePair, networkBranchCount> branchEnds{{
    {lowWiper, node1},
    {dipWiper, ground},
    {highWiper, output},
}};

constexpr double highestCorrectionRatio = 0.45; // of the sample rate; keeps cos(theta) above 0
constexpr double dipMatchHz = 20000.0;
constexpr double highestDipMatchRatio = 0.46; // of the sample rate; keeps the tangent finite

void stamp(Matrix &conductances, NodePair ends, double conductance) noexcept {
    const auto from = static_cast<std::size_t>(ends.from);
    conductances[from][from] += conductance;
    if (ends.to == ground)
        return;
    const auto to = static_cast<std::size_t>(ends.to);
    conductances[to][to] += conductance;
    conductances[from][to] -= conductance;
    conductances[to][from] -= conductance;
}

void stampResistor(Matrix &conductances, NodePair ends, double ohms) noexcept {
    stamp(conductances, ends, 1.0 / ohms);
}

// The track from top to bottom; fraction 1 puts the wiper at the top.
void stampPot(Matrix &conductances, NodePair track, Node wiper, double trackOhms,
              double fraction) noexcept {
    const double lower = std::clamp(fraction, 0.0, 1.0);
    stampResistor(conductances, {track.from, wiper},
                  std::max((1.0 - lower) * trackOhms, wiperEndOhms));
    stampResistor(conductances, {wiper, track.to}, std::max(lower * trackOhms, wiperEndOhms));
}

// Volts across `across` per ampere driven into drive.from and out of drive.to.
double transferOhms(const Matrix &inverse, NodePair across, NodePair drive) noexcept {
    const auto element = [&](Node row, Node column) {
        return row == ground || column == ground
                   ? 0.0
                   : inverse[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)];
    };
    return (element(across.from, drive.from) - element(across.to, drive.from)) -
           (element(across.from, drive.to) - element(across.to, drive.to));
}

template <std::size_t Size>
BranchValues branchAt(const std::array<BranchValues, Size> &drawing,
                      const std::array<BranchFit, Size> &fits, EqParts parts,
                      int position) noexcept {
    const auto i = static_cast<std::size_t>(std::clamp(position, 0, static_cast<int>(Size) - 1));
    BranchValues branch = drawing[i];
    if (parts != EqParts::drawing) {
        branch.henries *= fits[i].henriesFactor;
        branch.farads *= fits[i].faradsFactor;
    }
    if (parts == EqParts::secondaryReference)
        branch.coilOhms = 0.0;
    return branch;
}

// Spec S2, modeling method: L and C that give the sampled branch the resonance and the reactance
// slope of the given parts. This corrects the trapezoidal rule only; their resonance stays.
SeriesRlcValues correctForSampling(SeriesRlcValues branch, double sampleRate) noexcept {
    const double resonanceHz =
        1.0 / (2.0 * std::numbers::pi * std::sqrt(branch.henries * branch.farads));
    const double theta =
        std::numbers::pi * std::min(resonanceHz / sampleRate, highestCorrectionRatio);
    const double cosine = std::cos(theta);
    const double inverseSinc = theta / std::sin(theta);
    branch.henries *= cosine * cosine;
    branch.farads *= inverseSinc * inverseSinc;
    return branch;
}

// Spec S2, modeling method, with dipCoilFarads across the coil: keeps the dip centre, the reactance
// slope there and the reactance at dipMatchHz. Closed form, coil resistance ignored.
SampledDipParts correctDipForSampling(const BranchValues &branch, double sampleRate) noexcept {
    const double doubleRate = 2.0 * sampleRate;
    const auto warped = [doubleRate](double omega) {
        return doubleRate * std::tan(omega / doubleRate);
    };
    const auto squared = [](double value) { return value * value; };

    const double centreSquared = 1.0 / (branch.henries * (branch.farads + dipCoilFarads));
    const double coilResonanceSquared = 1.0 / (branch.henries * dipCoilFarads);
    const double centre = std::sqrt(centreSquared);
    const double match =
        2.0 * std::numbers::pi * std::min(dipMatchHz, highestDipMatchRatio * sampleRate);
    const double warpedCentreSquared = squared(warped(centre));
    const double warpedMatch = warped(match);
    const double cosineSquared = squared(std::cos(centre / doubleRate));

    const double centreRatio = 1.0 - centreSquared / coilResonanceSquared;
    const double matchRatio = 1.0 - squared(match) / coilResonanceSquared;
    const double n = centreRatio * (squared(match) - centreSquared) * warpedMatch;
    const double m =
        matchRatio * match * cosineSquared * (squared(warpedMatch) - warpedCentreSquared);
    // WARNING: keep the 0 case. The exact match then needs a negative capacitor, which is unstable.
    const double coilProduct = matchRatio > 0.0 && n <= m
                                   ? 0.0
                                   : (n - m) / (n * squared(warpedMatch) - m * warpedCentreSquared);

    const double warpedCentreRatio = 1.0 - warpedCentreSquared * coilProduct;
    const double henries =
        branch.henries * cosineSquared * squared(warpedCentreRatio / centreRatio);
    return {henries, warpedCentreRatio / (warpedCentreSquared * henries), coilProduct / henries};
}

// One branch's companion model for both channels, see SeriesRlcBranch.h.
struct PairCompanion {
    DoublePair conductance, capacitorStep, inductorStep, historyOhms;

    explicit PairCompanion(const analog::network::SeriesRlcCompanion &companion) noexcept
        : conductance(splat(companion.conductance)), capacitorStep(splat(companion.capacitorStep)),
          inductorStep(splat(companion.inductorStep)),
          historyOhms(splat(companion.capacitorStep - companion.inductorStep)) {}

    [[nodiscard]] DoublePair historyVolts(const BranchStateOf<DoublePair> &state) const noexcept {
        return state.capacitorVolts + historyOhms * state.amps - state.inductorVolts;
    }
    // history: historyVolts() of the same state.
    void advance(BranchStateOf<DoublePair> &state, DoublePair branchVolts,
                 DoublePair history) const noexcept {
        const DoublePair amps = conductance * (branchVolts - history);
        state.inductorVolts = inductorStep * (amps - state.amps) - state.inductorVolts;
        state.capacitorVolts = state.capacitorVolts + capacitorStep * (amps + state.amps);
        state.amps = amps;
    }
};

} // namespace

void PassiveNetwork::prepare(const PullteqM5eConfig &config, double sampleRate) noexcept {
    source_ = makeInputSource(config);
    extraOhms_[lowPeak] = config.lowExtraOhms;
    extraOhms_[dip] = networkResistors(config.eqParts).dipSeries + config.dipExtraOhms;
    extraOhms_[highPeak] = config.highExtraOhms;
    eqParts_ = config.eqParts;
    sampleRate_ = sampleRate;
    if (hasDipCapacitance())
        for (std::size_t i = 0; i < sampledDips_.size(); ++i)
            sampledDips_[i] = correctDipForSampling(
                branchAt(dipBranches, dipFitsWithCapacitance, eqParts_, static_cast<int>(i)),
                sampleRate);
    // With every fraction at 0 the wipers short the branches out, so only resistors act.
    setControls(NetworkControls{});
    flatGain_ = transfer_[0][0];
}

void PassiveNetwork::setControls(const NetworkControls &controls) noexcept {
    namespace reference = secondary_reference;
    const bool isReference = eqParts_ == EqParts::secondaryReference;
    const std::array<BranchValues, networkBranchCount> values{
        branchAt(lowPeakBranches, isReference ? reference::lowPeakFits : lowPeakFits, eqParts_,
                 controls.lowPosition),
        branchAt(dipBranches, isReference ? reference::dipFits : dipFits, eqParts_,
                 controls.dipPosition),
        branchAt(highPeakBranches, isReference ? reference::highPeakFits : highPeakFits, eqParts_,
                 controls.highPosition)};
    const NetworkResistors ohms = networkResistors(eqParts_);
    // With the reference parts EQ OUT acts as all amounts at 0, without the key resistors.
    const bool amountsAtZero = isReference && !controls.keyIn;
    const double keyOhms = controls.keyIn || isReference ? 0.0 : keyOutOhms;
    const double lowFraction =
        amountsAtZero ? reference::lowPeakTrack.front() : controls.lowFraction;
    const double dipFraction = amountsAtZero ? reference::dipTrack.front() : controls.dipFraction;
    const double highFraction =
        amountsAtZero ? reference::highPeakTrack.front() : controls.highFraction;

    Matrix conductances{};
    for (std::size_t branch = 0; branch < networkBranchCount; ++branch) {
        if (branch == dip && hasDipCapacitance()) {
            dipLegs_ = makeDipLegs(controls.dipPosition, keyOhms);
            companions_[dip] = {1.0 / (1.0 / dipLegs_.outer.conductance + dipLegs_.tapOhms), 0.0,
                                0.0};
        } else {
            const SeriesRlcValues parts{values[branch].coilOhms + extraOhms_[branch] + keyOhms,
                                        values[branch].henries, values[branch].farads};
            companions_[branch] = analog::network::makeCompanion(
                correctForSampling(parts, sampleRate_), 1.0 / sampleRate_);
        }
        stamp(conductances, branchEnds[branch], companions_[branch].conductance);
    }
    stampResistor(conductances, {input, ground}, source_.seriesOhms); // 620 ohm included, spec S1
    stampPot(conductances, {input, node1}, lowWiper, ohms.lowPeakPot, lowFraction);
    stampResistor(conductances, {node1, ground}, node1ShuntOhms);
    stampResistor(conductances, {node1, node2}, node1ToNode2Ohms);
    stampPot(conductances, {node2, ground}, dipWiper, ohms.dipPot, dipFraction);
    stampPot(conductances, {node2, output}, highWiper, ohms.highPeakPot, highFraction);
    stampResistor(conductances, {output, ground}, ohms.outputShunt);

    // Every node has a resistive path to ground, so the matrix is never singular.
    Matrix inverse{};
    if (!analog::math::invert(conductances, inverse))
        return;

    const auto fillRow = [&](std::size_t row, NodePair across) {
        transfer_[row][0] =
            transferOhms(inverse, across, {input, ground}) * source_.emfGain / source_.seriesOhms;
        for (std::size_t branch = 0; branch < networkBranchCount; ++branch)
            transfer_[row][1 + branch] =
                transferOhms(inverse, across, branchEnds[branch]) * companions_[branch].conductance;
    };
    fillRow(0, {output, ground});
    for (std::size_t branch = 0; branch < networkBranchCount; ++branch)
        fillRow(1 + branch, branchEnds[branch]);
}

PassiveNetwork::DipLegs PassiveNetwork::makeDipLegs(int position, double keyOhms) const noexcept {
    const auto i = static_cast<std::size_t>(
        std::clamp(position, 0, static_cast<int>(sampledDips_.size()) - 1));
    const SampledDipParts &parts = sampledDips_[i];
    const double samplePeriod = 1.0 / sampleRate_;
    DipLegs legs;
    legs.outer = analog::network::makeCompanion({extraOhms_[dip] + keyOhms, 0.0, parts.farads},
                                                samplePeriod);
    legs.coil = analog::network::makeCompanion(
        {dipBranches[i].coilOhms, parts.henries, std::numeric_limits<double>::infinity()},
        samplePeriod);
    if (parts.coilFarads > 0.0) // else the leg stays open: its step would be infinite
        legs.capacitor = analog::network::makeCompanion({0.0, 0.0, parts.coilFarads}, samplePeriod);
    legs.tapOhms = 1.0 / (legs.coil.conductance + legs.capacitor.conductance);
    return legs;
}

DoublePair PassiveNetwork::dipTapHistoryVolts(const PairState &state) const noexcept {
    const PairCompanion coil(dipLegs_.coil);
    const PairCompanion capacitor(dipLegs_.capacitor);
    return splat(dipLegs_.tapOhms) *
           (coil.conductance * coil.historyVolts(state.dipCoil) +
            capacitor.conductance * capacitor.historyVolts(state.dipCoilCapacitor));
}

void PassiveNetwork::advanceDipLegs(PairState &state, DoublePair branchVolts) const noexcept {
    const PairCompanion outer(dipLegs_.outer);
    const PairCompanion coil(dipLegs_.coil);
    const PairCompanion capacitor(dipLegs_.capacitor);
    const DoublePair tapHistory = dipTapHistoryVolts(state);
    const DoublePair outerHistory = outer.historyVolts(state.branches[dip]);
    const DoublePair amps =
        splat(companions_[dip].conductance) * (branchVolts - (outerHistory + tapHistory));
    const DoublePair tapVolts = tapHistory + splat(dipLegs_.tapOhms) * amps;
    outer.advance(state.branches[dip], branchVolts - tapVolts, outerHistory);
    coil.advance(state.dipCoil, tapVolts, coil.historyVolts(state.dipCoil));
    capacitor.advance(state.dipCoilCapacitor, tapVolts,
                      capacitor.historyVolts(state.dipCoilCapacitor));
    // Also while the leg is open, so that a later position does not start from an old charge.
    state.dipCoilCapacitor.capacitorVolts = tapVolts;
}

// Written out per branch: with loops over arrays the compiler keeps every value in memory, which
// doubled the time.
void PassiveNetwork::process(PairState &state, DoublePair *volts, int count) const noexcept {
    const PairCompanion lowCompanion(companions_[lowPeak]);
    const PairCompanion dipCompanion(companions_[dip]);
    const PairCompanion highCompanion(companions_[highPeak]);
    struct Row {
        DoublePair input, low, dip, high;

        explicit Row(const std::array<double, portCount> &row) noexcept
            : input(splat(row[0])), low(splat(row[1 + lowPeak])), dip(splat(row[1 + Branch::dip])),
              high(splat(row[1 + highPeak])) {}
        // From 0, so that a sum of negative zeros is +0.
        [[nodiscard]] DoublePair sum(DoublePair inputVolts, DoublePair lowHistory,
                                     DoublePair dipHistory, DoublePair highHistory) const noexcept {
            return splat(0.0) + input * inputVolts + low * lowHistory + dip * dipHistory +
                   high * highHistory;
        }
    };
    const Row outputRow(transfer_[0]);
    const Row lowRow(transfer_[1 + lowPeak]);
    const Row dipRow(transfer_[1 + dip]);
    const Row highRow(transfer_[1 + highPeak]);

    PairState now = state;
    auto low = state.branches[lowPeak];
    auto high = state.branches[highPeak];
    for (int i = 0; i < count; ++i) {
        const DoublePair inputVolts = volts[i];
        const DoublePair lowHistory = lowCompanion.historyVolts(low);
        const DoublePair highHistory = highCompanion.historyVolts(high);
        const DoublePair dipHistory =
            hasDipCapacitance() ? PairCompanion(dipLegs_.outer).historyVolts(now.branches[dip]) +
                                      dipTapHistoryVolts(now)
                                : dipCompanion.historyVolts(now.branches[dip]);
        const auto voltsOf = [&](const Row &row) {
            return row.sum(inputVolts, lowHistory, dipHistory, highHistory);
        };
        volts[i] = voltsOf(outputRow);
        lowCompanion.advance(low, voltsOf(lowRow), lowHistory);
        highCompanion.advance(high, voltsOf(highRow), highHistory);
        if (hasDipCapacitance())
            advanceDipLegs(now, voltsOf(dipRow));
        else
            dipCompanion.advance(now.branches[dip], voltsOf(dipRow), dipHistory);
    }
    now.branches[lowPeak] = low;
    now.branches[highPeak] = high;
    state = now;
}

double PassiveNetwork::processSample(NetworkState &state, double inputVolts) const noexcept {
    return processAlone(*this, state, inputVolts);
}

} // namespace analog::pullteq_m5e
