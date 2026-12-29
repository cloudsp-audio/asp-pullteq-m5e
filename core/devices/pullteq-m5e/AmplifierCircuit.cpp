// Spec S3 to S5: node equations of the three tube stages.
#include "devices/pullteq-m5e/AmplifierCircuit.h"

#include "components/math/SquareMatrix.h"
#include "devices/pullteq-m5e/AmpValues.h"
#include "devices/pullteq-m5e/TubeValues.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace analog::pullteq_m5e {

namespace {

// solve<N>() finds the first N voltages; the others are given.
enum Node : std::size_t {
    secondCathode,
    secondPlate, // also the follower's grid
    followerCathode,
    rearUnknowns,
    firstPlate = rearUnknowns,
    firstCathode,
    rail,
    idleUnknowns,
    ground = idleUnknowns, // also both grids at idle: their currents are far below 1 nA there
    supply,
    secondGrid,
    load,
    nodeCount
};

using NodeVolts = std::array<double, nodeCount>;

constexpr double firstCathodeShare = firstCathodeOhms / (firstCathodeOhms + feedbackOhms);
constexpr double firstCathodeSourceOhms = firstCathodeShare * feedbackOhms;

double softplus(double x) noexcept { return std::max(x, 0.0) + std::log1p(std::exp(-std::abs(x))); }
double logistic(double x) noexcept { return 1.0 / (1.0 + std::exp(-x)); }

struct GridCurrent {
    double amps, siemens;
};

// A smooth knee at 0 V followed by a resistance.
GridCurrent gridCurrent(double gridVolts) noexcept {
    const double knee = gridKneePerVolt * gridVolts;
    return {softplus(knee) / (gridKneePerVolt * gridOhms), logistic(knee) / gridOhms};
}

// Currents out of every node and their derivatives by every node voltage.
class NodeEquations {
  public:
    explicit NodeEquations(const NodeVolts &volts) noexcept : volts_(volts) {}

    // A resistor from a to b, with a battery of batteryVolts in series.
    void connect(Node a, Node b, double conductance, double batteryVolts = 0.0) noexcept {
        addCurrent(a, b, conductance * (volts_[a] - volts_[b] - batteryVolts));
        addSlope(a, b, a, conductance);
        addSlope(a, b, b, -conductance);
    }

    // Koren's triode law with grid current.
    void addTriode(const Triode &tube, Node plate, Node grid, Node cathode) noexcept {
        constexpr double lowestPlateVolts = 1.0e-3;
        constexpr double lowestDriveVolts = 1.0e-30;
        const double gridVolts = volts_[grid] - volts_[cathode];
        const double plateVolts = std::max(volts_[plate] - volts_[cathode], lowestPlateVolts);
        const double shiftedGridVolts = gridVolts + tube.gridShiftVolts;
        const double root = std::sqrt(tube.kvb + plateVolts * plateVolts);
        const double u = tube.kp * (1.0 / tube.mu + shiftedGridVolts / root);
        const double drive = std::max(plateVolts / tube.kp * softplus(u), lowestDriveVolts);
        const double plateAmps = 2.0 * std::pow(drive, tube.exponent) / tube.kg1;
        const double ampsPerDriveVolt = tube.exponent * plateAmps / drive;
        const double gridSlope = ampsPerDriveVolt * plateVolts * logistic(u) / root;
        const double plateSlope = ampsPerDriveVolt * (softplus(u) / tube.kp -
                                                      plateVolts * logistic(u) * shiftedGridVolts *
                                                          plateVolts / (root * root * root));
        addCurrent(plate, cathode, plateAmps);
        addSlope(plate, cathode, plate, plateSlope);
        addSlope(plate, cathode, grid, gridSlope);
        addSlope(plate, cathode, cathode, -(plateSlope + gridSlope));

        const GridCurrent current = gridCurrent(gridVolts);
        addCurrent(grid, cathode, current.amps);
        addSlope(grid, cathode, grid, current.siemens);
        addSlope(grid, cathode, cathode, -current.siemens);
    }

    std::array<double, nodeCount> amps{};
    analog::math::SquareMatrix<nodeCount> siemens{};

  private:
    void addCurrent(Node from, Node to, double value) noexcept {
        amps[from] += value;
        amps[to] -= value;
    }
    void addSlope(Node from, Node to, Node control, double value) noexcept {
        siemens[from][control] += value;
        siemens[to][control] -= value;
    }

    const NodeVolts &volts_;
};

void addSecondTube(NodeEquations &equations, Node grid) noexcept {
    equations.connect(rail, secondPlate, 1.0 / secondPlateOhms);
    equations.addTriode(secondTriode, secondPlate, grid, secondCathode);
    equations.connect(secondCathode, ground, 1.0 / secondCathodeOhms);
}

// Newton from the present `volts`. `slopes` receives the change of each unknown per volt at the
// second grid. addCircuit(equations) adds the parts.
template <std::size_t Unknowns, typename AddCircuit>
bool solve(NodeVolts &volts, std::array<double, Unknowns> &slopes,
           const AddCircuit &addCircuit) noexcept {
    constexpr int maxRounds = 200;
    constexpr double stepLimitVolts = 20.0;
    // Newton's error shrinks with the square of the step, so the result is far closer than this.
    constexpr double lastStepVolts = 1.0e-7;

    for (int round = 0; round < maxRounds; ++round) {
        NodeEquations equations(volts);
        addCircuit(equations);

        analog::math::SquareMatrix<Unknowns> siemens{}, ohms{};
        for (std::size_t row = 0; row < Unknowns; ++row)
            std::copy_n(equations.siemens[row].begin(), Unknowns, siemens[row].begin());
        if (!analog::math::invert(siemens, ohms))
            return false;

        std::array<double, Unknowns> step{};
        slopes = {};
        double largestStep = 0.0;
        for (std::size_t row = 0; row < Unknowns; ++row) {
            for (std::size_t column = 0; column < Unknowns; ++column) {
                step[row] -= ohms[row][column] * equations.amps[column];
                slopes[row] -= ohms[row][column] * equations.siemens[column][secondGrid];
            }
            if (!std::isfinite(step[row]))
                return false;
            largestStep = std::max(largestStep, std::abs(step[row]));
        }
        const double scale = std::min(1.0, stepLimitVolts / std::max(largestStep, lastStepVolts));
        for (std::size_t row = 0; row < Unknowns; ++row)
            volts[row] += scale * step[row];
        if (largestStep < lastStepVolts)
            return true;
    }
    return false;
}

} // namespace

bool solveIdle(AmplifierIdle &idle) noexcept {
    NodeVolts volts{};
    volts[supply] = supplyVolts;
    // Newton's start: the voltages printed on the drawing.
    volts[firstPlate] = 180.0;
    volts[firstCathode] = 1.5;
    volts[secondPlate] = 140.0;
    volts[secondCathode] = 1.4;
    volts[followerCathode] = 160.0;
    volts[rail] = 320.0;
    std::array<double, idleUnknowns> slopes{};
    const bool converged = solve(volts, slopes, [](NodeEquations &equations) {
        equations.connect(rail, firstPlate, 1.0 / firstPlateOhms); // spec S3
        equations.addTriode(firstTriode, firstPlate, ground, firstCathode);
        equations.connect(firstCathode, ground, 1.0 / firstCathodeOhms);
        addSecondTube(equations, ground); // spec S4
        equations.connect(supply, rail, 1.0 / railDropOhms);
        equations.addTriode(followerTriode, supply, secondPlate, followerCathode); // spec S5
        equations.connect(followerCathode, firstCathode, 1.0 / feedbackOhms);
    });
    idle = {volts[firstPlate],    volts[firstCathode],    volts[secondPlate],
            volts[secondCathode], volts[followerCathode], volts[rail]};
    return converged;
}

bool solveRearStages(const AmplifierIdle &idle, double secondGridVolts, double loadVolts,
                     RearStages &stages) noexcept {
    // The feedback resistor ends on the first cathode, whose tube keeps its idle current here.
    constexpr double feedbackSiemens = (1.0 - firstCathodeShare) / feedbackOhms;
    const double feedbackBattery =
        (idle.firstCathode - firstCathodeShare * idle.followerCathode) / (1.0 - firstCathodeShare);

    NodeVolts volts{};
    volts[secondCathode] = stages.secondCathode;
    volts[secondPlate] = stages.secondPlate;
    volts[followerCathode] = stages.followerCathode;
    volts[rail] = idle.rail;
    volts[supply] = supplyVolts;
    volts[secondGrid] = secondGridVolts;
    volts[load] = loadVolts;
    std::array<double, rearUnknowns> slopes{};
    const bool converged = solve(volts, slopes, [&](NodeEquations &equations) {
        addSecondTube(equations, secondGrid);
        equations.addTriode(followerTriode, supply, secondPlate, followerCathode);
        equations.connect(followerCathode, ground, feedbackSiemens, feedbackBattery);
        equations.connect(followerCathode, load, 1.0 / outputBranchOhms);
    });

    const GridCurrent current = gridCurrent(secondGridVolts - volts[secondCathode]);
    stages = {.secondCathode = volts[secondCathode],
              .secondPlate = volts[secondPlate],
              .followerCathode = volts[followerCathode],
              .gridAmps = current.amps + secondGridVolts / secondGridLeakOhms,
              .secondPlateSlope = slopes[secondPlate],
              .followerCathodeSlope = slopes[followerCathode],
              .gridAmpsSlope =
                  current.siemens * (1.0 - slopes[secondCathode]) + 1.0 / secondGridLeakOhms};
    return converged;
}

// Koren's law solved for the grid voltage, then the voltages between that grid and the input.
FirstStageInput firstStageInput(const AmplifierIdle &idle, double plateVolts,
                                double plateAmps) noexcept {
    constexpr double lowestPlateVolts = 1.0;
    constexpr const Triode &tube = firstTriode;
    const double amps = std::max(plateAmps, cutoffAmps);
    const double cathodeVolts =
        firstCathodeShare * idle.followerCathode + firstCathodeSourceOhms * amps;
    const double tubeVolts = std::max(plateVolts - cathodeVolts, lowestPlateVolts);
    const double drive = std::pow(amps * tube.kg1 / 2.0, 1.0 / tube.exponent);
    const double x = tube.kp * drive / tubeVolts;
    const double root = std::sqrt(tube.kvb + tubeVolts * tubeVolts);
    const double openShare = -std::expm1(-x);
    const double gridPerRoot = (x + std::log(openShare)) / tube.kp - 1.0 / tube.mu;
    const double gridVolts = root * gridPerRoot - tube.gridShiftVolts;

    const double voltsPerX = root / (tube.kp * openShare);
    const double perTubeVolt = plateVolts - cathodeVolts > lowestPlateVolts
                                   ? tubeVolts / root * gridPerRoot - voltsPerX * x / tubeVolts
                                   : 0.0;
    const double gridPerAmp =
        voltsPerX * x / (tube.exponent * amps) - perTubeVolt * firstCathodeSourceOhms;

    constexpr double gridPathOhms = networkOutputOhms + firstCathodeSourceOhms;
    const GridCurrent current = gridCurrent(gridVolts);
    const double inputPerGridVolt = 1.0 + gridPathOhms * current.siemens;
    const double volts = gridVolts + cathodeVolts + gridPathOhms * current.amps;
    const double perPlateVolt = perTubeVolt * inputPerGridVolt;
    if (plateAmps < cutoffAmps)
        return {volts - cutoffOhms * (cutoffAmps - plateAmps), perPlateVolt, cutoffOhms};
    return {volts, perPlateVolt, gridPerAmp * inputPerGridVolt + firstCathodeSourceOhms};
}

// The feedback lifts the first cathode, which also takes that much from the tube's plate voltage.
double feedbackFraction(const AmplifierIdle &idle) noexcept {
    const double idleAmps = (idle.rail - idle.firstPlate) / firstPlateOhms;
    return firstCathodeShare *
           (1.0 - firstStageInput(idle, idle.firstPlate, idleAmps).perPlateVolt);
}

} // namespace analog::pullteq_m5e
