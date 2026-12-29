#pragma once

#include "devices/pullteq-m5e/AmplifierCircuit.h"
#include "devices/pullteq-m5e/TablePoints.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace analog::pullteq_m5e {

// Spec S3 to S5: the solved tube stages as tables. Every voltage and current is a deviation from
// idle, and idle lies exactly on a table point, so silence reads exactly 0.
//
// The main axis, "drive", is the grid voltage that would give this state with the coupling and
// output capacitors at their idle charge. Cubic Hermite along it, a straight line across.
//
// About 1.1 MB, the same for every sample rate and instance: use shared().
class AmplifierTables {
  public:
    // Built on the first call, which takes milliseconds: not for the audio thread. Null if the
    // circuit did not converge.
    [[nodiscard]] static const AmplifierTables *shared() noexcept;

    // Place on the load axis, per channel. The end columns hold beyond the table.
    struct LoadPlaces {
        std::size_t leftColumn, rightColumn;
        double leftFraction, rightFraction;
    };
    [[nodiscard]] static LoadPlaces placeLoads(analog::math::DoublePair loadVolts) noexcept;

    // The slopes are per volt of drive. Beyond +-8 V only the second grid moves on.
    struct RearState {
        PairPoint secondGridVolts, gridAmps, secondPlateVolts, followerVolts;
    };
    // WARNING: neither read accepts not-a-number, which would become a table index.
    [[nodiscard]] RearState rearState(analog::math::DoublePair drive,
                                      const LoadPlaces &loads) const noexcept;

    // Grid volts the first tube needs for this plate voltage and current, follower at idle.
    struct FirstStage {
        analog::math::DoublePair volts, perPlateVolt, perAmp;
    };
    [[nodiscard]] FirstStage firstStage(analog::math::DoublePair plateVolts,
                                        analog::math::DoublePair plateAmps) const noexcept;

    // Grid volts needed per volt at the follower.
    [[nodiscard]] double feedback() const noexcept { return feedback_; }

  private:
    AmplifierTables() noexcept;
    [[nodiscard]] bool fillRearStages() noexcept;
    [[nodiscard]] bool fillRearRow(std::size_t row, double secondGridVolts,
                                   double gridVoltsPerDriveVolt) noexcept;
    void fillFirstStage() noexcept;

    // Fine steps up to just past both limits. Powers of two, so idle lies exactly on a point.
    static constexpr double centreStepsPerVolt = 256.0;
    static constexpr double centreReachVolts = 1.25;
    static constexpr double endStepsPerVolt = 16.0;
    static constexpr double reachVolts = 8.0;
    static constexpr auto centreIntervals =
        static_cast<std::size_t>(2.0 * centreReachVolts * centreStepsPerVolt);
    static constexpr auto endIntervals =
        static_cast<std::size_t>((reachVolts - centreReachVolts) * endStepsPerVolt);
    static constexpr std::size_t driveCount = 2 * endIntervals + centreIntervals + 1;
    static constexpr std::size_t idleRow = endIntervals + centreIntervals / 2;

    // Voltage steps are powers of two, so multiplying by the inverse is exact.
    static constexpr double lowestLoadVolts = -80.0;
    static constexpr double loadStepVolts = 8.0;
    static constexpr std::size_t loadCount = 31;
    static constexpr std::size_t idleColumn = 10;

    // Absolute plate volts and amps.
    static constexpr double lowestPlateVolts = -64.0;
    static constexpr double plateStepVolts = 8.0;
    static constexpr std::size_t plateCount = 57;
    static constexpr double ampsStep = 8.0e-6;
    static constexpr std::size_t ampsCount = 257;

    [[nodiscard]] static double driveOf(std::size_t row) noexcept;
    // The table interval that holds this position, which must not be negative.
    // WARNING: int on purpose. x64 has no direct conversion between double and an unsigned type.
    [[nodiscard]] static int intervalAt(double position, std::size_t pointCount) noexcept {
        return std::min(static_cast<int>(position), static_cast<int>(pointCount) - 2);
    }

    // Two neighbouring rows for each channel, and where between them the drive lies.
    struct DrivePlaces {
        std::size_t leftRow, rightRow;
        analog::math::DoublePair fraction, stepsPerVolt, voltsPerStep;
    };
    [[nodiscard]] static DrivePlaces placeDrives(analog::math::DoublePair insideVolts) noexcept;

    // A part of the drive axis with equal steps.
    struct DriveRegion {
        double startVolts, stepsPerVolt, voltsPerStep;
        std::size_t firstRow;
    };
    [[nodiscard]] static const DriveRegion &regionOf(double insideVolts) noexcept;
    [[nodiscard]] static PairPoint interpolate(const PairPoint &low, const PairPoint &high,
                                               analog::math::DoublePair fraction,
                                               analog::math::DoublePair stepsPerUnit,
                                               analog::math::DoublePair unitsPerStep) noexcept;

    struct GridEntry {
        TablePoint volts, amps;
    };
    struct RearEntry {
        TablePoint plate, follower;
    };
    template <TablePoint GridEntry::*curve>
    [[nodiscard]] PairPoint readGrid(const DrivePlaces &drives) const noexcept;
    template <TablePoint RearEntry::*curve>
    [[nodiscard]] PairPoint readRear(const DrivePlaces &drives,
                                     const LoadPlaces &loads) const noexcept;
    template <TablePoint RearEntry::*curve>
    [[nodiscard]] static analog::math::DoublePair
    readAcross(const RearEntry *entry, analog::math::DoublePair fraction) noexcept;

    std::array<GridEntry, driveCount> grid_{};
    std::array<std::array<RearEntry, loadCount>, driveCount> rear_{};
    std::array<std::array<TablePoint, plateCount>, ampsCount> first_{}; // slope per amp
    AmplifierIdle idle_{};
    double idleAmps_ = 0.0;
    double firstStageOffset_ = 0.0;
    double feedback_ = 0.0;
    bool isValid_ = false;
};

PULLTEQ_M5E_HOT PairPoint AmplifierTables::interpolate(
    const PairPoint &low, const PairPoint &high, analog::math::DoublePair fraction,
    analog::math::DoublePair stepsPerUnit, analog::math::DoublePair unitsPerStep) noexcept {
    using analog::math::splat;
    const auto rise = high.value - low.value;
    const auto lowRise = low.slope * unitsPerStep;
    const auto highRise = high.slope * unitsPerStep;
    const auto square = splat(3.0) * rise - splat(2.0) * lowRise - highRise;
    const auto cube = lowRise + highRise - splat(2.0) * rise;
    return {low.value + fraction * (lowRise + fraction * (square + fraction * cube)),
            (lowRise + fraction * (splat(2.0) * square + fraction * splat(3.0) * cube)) *
                stepsPerUnit};
}

PULLTEQ_M5E_HOT AmplifierTables::LoadPlaces
AmplifierTables::placeLoads(analog::math::DoublePair loadVolts) noexcept {
    using namespace analog::math;
    constexpr double lastColumn = loadCount - 1;
    const DoublePair position = limitPair(
        (loadVolts - splat(lowestLoadVolts)) * splat(1.0 / loadStepVolts), 0.0, lastColumn);
    const int left = intervalAt(leftOf(position), loadCount);
    const int right = intervalAt(rightOf(position), loadCount);
    return {static_cast<std::size_t>(left), static_cast<std::size_t>(right),
            leftOf(position) - left, rightOf(position) - right};
}

PULLTEQ_M5E_HOT const AmplifierTables::DriveRegion &
AmplifierTables::regionOf(double insideVolts) noexcept {
    static constexpr DriveRegion lowEnd{-reachVolts, endStepsPerVolt, 1.0 / endStepsPerVolt, 0};
    static constexpr DriveRegion centre{-centreReachVolts, centreStepsPerVolt,
                                        1.0 / centreStepsPerVolt, endIntervals};
    static constexpr DriveRegion highEnd{centreReachVolts, endStepsPerVolt, 1.0 / endStepsPerVolt,
                                         endIntervals + centreIntervals};
    if (insideVolts >= centreReachVolts)
        return highEnd;
    return insideVolts >= -centreReachVolts ? centre : lowEnd;
}

PULLTEQ_M5E_HOT AmplifierTables::DrivePlaces
AmplifierTables::placeDrives(analog::math::DoublePair insideVolts) noexcept {
    using namespace analog::math;
    const DriveRegion &left = regionOf(leftOf(insideVolts));
    const DriveRegion &right = regionOf(rightOf(insideVolts));
    const DoublePair stepsPerVolt = pairOf(left.stepsPerVolt, right.stepsPerVolt);
    const DoublePair position =
        (insideVolts - pairOf(left.startVolts, right.startVolts)) * stepsPerVolt;
    const int leftStep = intervalAt(leftOf(position), driveCount - left.firstRow);
    const int rightStep = intervalAt(rightOf(position), driveCount - right.firstRow);
    return {left.firstRow + static_cast<std::size_t>(leftStep),
            right.firstRow + static_cast<std::size_t>(rightStep),
            position - pairOf(leftStep, rightStep), stepsPerVolt,
            pairOf(left.voltsPerStep, right.voltsPerStep)};
}

template <TablePoint AmplifierTables::GridEntry::*curve>
PULLTEQ_M5E_HOT PairPoint AmplifierTables::readGrid(const DrivePlaces &drives) const noexcept {
    const GridEntry *left = &grid_[drives.leftRow];
    const GridEntry *right = &grid_[drives.rightRow];
    return interpolate(sortChannels(loadPoint(left[0].*curve), loadPoint(right[0].*curve)),
                       sortChannels(loadPoint(left[1].*curve), loadPoint(right[1].*curve)),
                       drives.fraction, drives.stepsPerVolt, drives.voltsPerStep);
}

template <TablePoint AmplifierTables::RearEntry::*curve>
PULLTEQ_M5E_HOT analog::math::DoublePair
AmplifierTables::readAcross(const RearEntry *entry, analog::math::DoublePair fraction) noexcept {
    return blend(loadPoint(entry[0].*curve), loadPoint(entry[1].*curve), fraction);
}

template <TablePoint AmplifierTables::RearEntry::*curve>
PULLTEQ_M5E_HOT PairPoint AmplifierTables::readRear(const DrivePlaces &drives,
                                                    const LoadPlaces &loads) const noexcept {
    const RearEntry *left = &rear_[drives.leftRow][loads.leftColumn];
    const RearEntry *right = &rear_[drives.rightRow][loads.rightColumn];
    const auto leftFraction = analog::math::splat(loads.leftFraction);
    const auto rightFraction = analog::math::splat(loads.rightFraction);
    return interpolate(sortChannels(readAcross<curve>(left, leftFraction),
                                    readAcross<curve>(right, rightFraction)),
                       sortChannels(readAcross<curve>(left + loadCount, leftFraction),
                                    readAcross<curve>(right + loadCount, rightFraction)),
                       drives.fraction, drives.stepsPerVolt, drives.voltsPerStep);
}

PULLTEQ_M5E_HOT AmplifierTables::RearState
AmplifierTables::rearState(analog::math::DoublePair drive, const LoadPlaces &loads) const noexcept {
    using namespace analog::math;
    const DoublePair inside = limitPair(drive, -reachVolts, reachVolts);
    const DrivePlaces drives = placeDrives(inside);
    RearState state{readGrid<&GridEntry::volts>(drives), readGrid<&GridEntry::amps>(drives),
                    readRear<&RearEntry::plate>(drives, loads),
                    readRear<&RearEntry::follower>(drives, loads)};
    const PairMask isOutside = (inside < drive) | (drive < inside);
    if (bitsOf(isOutside) != 0) {
        const DoublePair none = splat(0.0);
        state.secondGridVolts = {state.secondGridVolts.value - (drive - inside),
                                 select(isOutside, splat(-1.0), state.secondGridVolts.slope)};
        state.gridAmps.slope = select(isOutside, none, state.gridAmps.slope);
        state.secondPlateVolts.slope = select(isOutside, none, state.secondPlateVolts.slope);
        state.followerVolts.slope = select(isOutside, none, state.followerVolts.slope);
    }
    return state;
}

PULLTEQ_M5E_HOT AmplifierTables::FirstStage
AmplifierTables::firstStage(analog::math::DoublePair plateVolts,
                            analog::math::DoublePair plateAmps) const noexcept {
    using namespace analog::math;
    constexpr double lastRow = ampsCount - 1;
    constexpr double lastColumn = plateCount - 1;
    constexpr double stepsPerAmp = 1.0 / ampsStep;
    const DoublePair amps = splat(idleAmps_) + plateAmps;
    const DoublePair rowPosition = limitPair(amps / splat(ampsStep), 0.0, lastRow);
    const DoublePair columnPosition =
        limitPair((splat(idle_.firstPlate) + plateVolts - splat(lowestPlateVolts)) *
                      splat(1.0 / plateStepVolts),
                  0.0, lastColumn);
    const int leftRow = intervalAt(leftOf(rowPosition), ampsCount);
    const int rightRow = intervalAt(rightOf(rowPosition), ampsCount);
    const int leftColumn = intervalAt(leftOf(columnPosition), plateCount);
    const int rightColumn = intervalAt(rightOf(columnPosition), plateCount);
    const DoublePair rowFraction = rowPosition - pairOf(leftRow, rightRow);
    const DoublePair columnFraction = columnPosition - pairOf(leftColumn, rightColumn);

    const TablePoint *leftPoints =
        &first_[static_cast<std::size_t>(leftRow)][static_cast<std::size_t>(leftColumn)];
    const TablePoint *rightPoints =
        &first_[static_cast<std::size_t>(rightRow)][static_cast<std::size_t>(rightColumn)];
    const DoublePair leftAcross = splat(leftOf(columnFraction));
    const DoublePair rightAcross = splat(rightOf(columnFraction));
    const DoublePair leftLow = loadPoint(leftPoints[0]);
    const DoublePair rightLow = loadPoint(rightPoints[0]);
    const DoublePair leftHigh = loadPoint(leftPoints[plateCount]);
    const DoublePair rightHigh = loadPoint(rightPoints[plateCount]);
    // From this column to the next.
    const DoublePair leftLowRise = loadPoint(leftPoints[1]) - leftLow;
    const DoublePair rightLowRise = loadPoint(rightPoints[1]) - rightLow;
    const DoublePair leftHighRise = loadPoint(leftPoints[plateCount + 1]) - leftHigh;
    const DoublePair rightHighRise = loadPoint(rightPoints[plateCount + 1]) - rightHigh;
    const PairPoint low =
        sortChannels(leftLow + leftAcross * leftLowRise, rightLow + rightAcross * rightLowRise);
    const PairPoint high =
        sortChannels(leftHigh + leftAcross * leftHighRise, rightHigh + rightAcross * rightHighRise);
    const DoublePair lowRise = sortChannels(leftLowRise, rightLowRise).value;
    const DoublePair highRise = sortChannels(leftHighRise, rightHighRise).value;
    const PairPoint input =
        interpolate(low, high, rowFraction, splat(stepsPerAmp), splat(1.0 / stepsPerAmp));
    const DoublePair perPlateVolt =
        (lowRise + rowFraction * (highRise - lowRise)) * splat(1.0 / plateStepVolts);
    const PairMask isCutOff = amps < splat(0.0);
    return {select(isCutOff, input.value + splat(cutoffOhms) * amps, input.value) -
                splat(firstStageOffset_),
            perPlateVolt, select(isCutOff, splat(cutoffOhms), input.slope)};
}

} // namespace analog::pullteq_m5e
