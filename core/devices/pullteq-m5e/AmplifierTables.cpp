// Spec S3 to S5: filling the amplifier's tables from its circuit equations.
#include "devices/pullteq-m5e/AmplifierTables.h"

#include "devices/pullteq-m5e/TubeValues.h"

#include <cmath>

namespace analog::pullteq_m5e {

namespace {

RearStages startAtIdle(const AmplifierIdle &idle) noexcept {
    RearStages stages{};
    stages.secondCathode = idle.secondCathode;
    stages.secondPlate = idle.secondPlate;
    stages.followerCathode = idle.followerCathode;
    return stages;
}

// The second-grid voltage that belongs to a drive, with both capacitors at their idle charge.
class DriveInverter {
  public:
    explicit DriveInverter(const AmplifierIdle &idle) noexcept
        : idle_(idle), feedback_(feedbackFraction(idle)), stages_(startAtIdle(idle)) {}

    // Call once, with the inverter still at idle.
    [[nodiscard]] bool setIdleDrive() noexcept {
        TablePoint drive{};
        const bool converged = driveAt(0.0, drive);
        idleDrive_ = drive.value;
        slope_ = 1.0 / drive.slope;
        return converged;
    }

    // Newton from the last solution, so the wanted drives must come in small steps.
    [[nodiscard]] bool moveTo(double wantedDrive) noexcept {
        constexpr int maxRounds = 100;
        constexpr double stepLimitVolts = 10.0;
        constexpr double lastStepVolts = 1.0e-9;
        for (int round = 0; round < maxRounds; ++round) {
            TablePoint drive{};
            if (!driveAt(secondGridVolts_, drive))
                return false;
            slope_ = 1.0 / drive.slope;
            const double step = (wantedDrive - (drive.value - idleDrive_)) * slope_;
            if (!std::isfinite(step))
                return false;
            secondGridVolts_ += std::clamp(step, -stepLimitVolts, stepLimitVolts);
            if (std::abs(step) < lastStepVolts)
                return true;
        }
        return false;
    }

    [[nodiscard]] double secondGridVolts() const noexcept { return secondGridVolts_; }
    [[nodiscard]] double gridVoltsPerDriveVolt() const noexcept { return slope_; }

  private:
    [[nodiscard]] bool driveAt(double secondGridVolts, TablePoint &drive) noexcept {
        if (!solveRearStages(idle_, secondGridVolts, idle_.followerCathode, stages_))
            return false;
        const double plateVolts = secondGridVolts + idle_.firstPlate;
        const double plateAmps = (idle_.rail - plateVolts) / firstPlateOhms - stages_.gridAmps;
        const FirstStageInput input = firstStageInput(idle_, plateVolts, plateAmps);
        drive = {input.volts + feedback_ * (stages_.followerCathode - idle_.followerCathode),
                 input.perPlateVolt -
                     input.perAmp * (1.0 / firstPlateOhms + stages_.gridAmpsSlope) +
                     feedback_ * stages_.followerCathodeSlope};
        return true;
    }

    const AmplifierIdle &idle_;
    double feedback_;
    RearStages stages_;
    double idleDrive_ = 0.0;
    double secondGridVolts_ = 0.0;
    double slope_ = 0.0;
};

} // namespace

const AmplifierTables *AmplifierTables::shared() noexcept {
    static const AmplifierTables tables;
    return tables.isValid_ ? &tables : nullptr;
}

AmplifierTables::AmplifierTables() noexcept {
    if (!solveIdle(idle_))
        return;
    idleAmps_ = (idle_.rail - idle_.firstPlate) / firstPlateOhms;
    feedback_ = feedbackFraction(idle_);
    fillFirstStage();
    const auto idlePoint = analog::math::splat(0.0);
    // The offset itself is still 0 here.
    firstStageOffset_ = analog::math::leftOf(firstStage(idlePoint, idlePoint).volts);
    isValid_ = fillRearStages();
}

double AmplifierTables::driveOf(std::size_t row) noexcept {
    const double position = static_cast<double>(row);
    if (row < endIntervals)
        return -reachVolts + position / endStepsPerVolt;
    if (row <= endIntervals + centreIntervals)
        return -centreReachVolts + (position - endIntervals) / centreStepsPerVolt;
    return centreReachVolts + (position - endIntervals - centreIntervals) / endStepsPerVolt;
}

bool AmplifierTables::fillRearStages() noexcept {
    DriveInverter centre(idle_);
    if (!centre.setIdleDrive() || !fillRearRow(idleRow, 0.0, centre.gridVoltsPerDriveVolt()))
        return false;
    const auto fillAt = [this](DriveInverter &inverter, std::size_t row) {
        return inverter.moveTo(driveOf(row)) &&
               fillRearRow(row, inverter.secondGridVolts(), inverter.gridVoltsPerDriveVolt());
    };
    DriveInverter upwards = centre;
    for (std::size_t row = idleRow + 1; row < driveCount; ++row)
        if (!fillAt(upwards, row))
            return false;
    DriveInverter downwards = centre;
    for (std::size_t row = idleRow; row-- > 0;)
        if (!fillAt(downwards, row))
            return false;
    return true;
}

bool AmplifierTables::fillRearRow(std::size_t row, double secondGridVolts,
                                  double gridVoltsPerDriveVolt) noexcept {
    const auto fillColumn = [&](std::size_t column, RearStages &stages) {
        const double loadVolts =
            idle_.followerCathode + lowestLoadVolts + static_cast<double>(column) * loadStepVolts;
        if (!solveRearStages(idle_, secondGridVolts, loadVolts, stages))
            return false;
        rear_[row][column] = {{stages.secondPlate - idle_.secondPlate,
                               stages.secondPlateSlope * gridVoltsPerDriveVolt},
                              {stages.followerCathode - idle_.followerCathode,
                               stages.followerCathodeSlope * gridVoltsPerDriveVolt}};
        return true;
    };

    RearStages idleLoad = startAtIdle(idle_);
    if (!fillColumn(idleColumn, idleLoad))
        return false;
    // The grid current is taken as independent of the load: the follower draws none while the
    // second grid conducts.
    grid_[row] = {{secondGridVolts, gridVoltsPerDriveVolt},
                  {idleLoad.gridAmps, idleLoad.gridAmpsSlope * gridVoltsPerDriveVolt}};

    RearStages stages = idleLoad;
    for (std::size_t column = idleColumn + 1; column < loadCount; ++column)
        if (!fillColumn(column, stages))
            return false;
    stages = idleLoad;
    for (std::size_t column = idleColumn; column-- > 0;)
        if (!fillColumn(column, stages))
            return false;

    if (row == idleRow) { // the solver's last rounding error, about 1e-13 V
        grid_[row].amps.value = 0.0;
        rear_[row][idleColumn].plate.value = 0.0;
        rear_[row][idleColumn].follower.value = 0.0;
    }
    return true;
}

void AmplifierTables::fillFirstStage() noexcept {
    for (std::size_t column = 0; column < plateCount; ++column) {
        const double plateVolts = lowestPlateVolts + static_cast<double>(column) * plateStepVolts;
        for (std::size_t row = 1; row < ampsCount; ++row) {
            const FirstStageInput input =
                firstStageInput(idle_, plateVolts, static_cast<double>(row) * ampsStep);
            first_[row][column] = {input.volts, input.perAmp};
        }
        // The law falls without limit towards 0 A. The table ends on its value at the cutoff
        // current, with slopes that keep the first interval rising.
        TablePoint &zero = first_[0][column];
        TablePoint &next = first_[1][column];
        zero.value = firstStageInput(idle_, plateVolts, cutoffAmps).volts;
        const double meanSlope = (next.value - zero.value) / ampsStep;
        zero.slope = 2.0 * meanSlope;
        next.slope = std::min(next.slope, 3.0 * meanSlope);
    }
}

} // namespace analog::pullteq_m5e
