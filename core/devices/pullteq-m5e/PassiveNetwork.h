#pragma once

#include "components/math/DoublePair.h"
#include "components/math/SquareMatrix.h"
#include "components/network/SeriesRlcBranch.h"
#include "components/transformer/TransformerSourceBranch.h"
#include "devices/pullteq-m5e/PullteqM5eConfig.h"

#include <array>
#include <cstddef>

namespace analog::pullteq_m5e {

// Fractions: 0 flat, 1 maximum. Positions index the tables in NetworkValues.h.
struct NetworkControls {
    double lowFraction = 0.0;
    double dipFraction = 0.0;
    double highFraction = 0.0;
    int lowPosition = 0;
    int dipPosition = 0;
    int highPosition = 0;
    bool keyIn = true;

    bool operator==(const NetworkControls &) const = default;
};

inline constexpr std::size_t networkBranchCount = 3; // low peak, dip, high peak

template <class Value> struct BranchStateOf {
    Value capacitorVolts{};
    Value amps{};
    Value inductorVolts{};
};

template <class Value> struct NetworkStateOf {
    std::array<BranchStateOf<Value>, networkBranchCount> branches{};
    // Used only with EqParts::factoryCurvesDipCapacitance.
    BranchStateOf<Value> dipCoil{};
    BranchStateOf<Value> dipCoilCapacitor{};
};
using NetworkState = NetworkStateOf<double>;

// Dip parts corrected for the sample rate; coilFarads is across the coil and may be 0.
struct SampledDipParts {
    double henries;
    double farads;
    double coilFarads;
};

// Spec S1 + S2 as one linear network: nodal analysis with trapezoidal companion models.
// setControls() inverts the 7x7 node matrix and keeps the 4x4 part a sample needs. Neither it nor
// processSample() allocates.
class PassiveNetwork {
  public:
    // Precondition: isValid(config). Leaves every amount at 0.
    void prepare(const PullteqM5eConfig &config, double sampleRate) noexcept;
    void setControls(const NetworkControls &controls) noexcept;

    using PairState = NetworkStateOf<analog::math::DoublePair>;

    // Input-terminal volts to N3 volts in place, left and right together.
    void process(PairState &state, analog::math::DoublePair *volts, int count) const noexcept;
    // The same for one sample of one channel.
    [[nodiscard]] double processSample(NetworkState &state, double inputVolts) const noexcept;

    // N3 volts per input-terminal volt with every amount at 0.
    [[nodiscard]] double flatGain() const noexcept { return flatGain_; }

  private:
    static constexpr std::size_t portCount = 1 + networkBranchCount;

    // The dip branch with capacitance across its coil: `outer` in series with (coil || capacitor).
    struct DipLegs {
        analog::network::SeriesRlcCompanion outer{};
        analog::network::SeriesRlcCompanion coil{};
        analog::network::SeriesRlcCompanion capacitor{};
        double tapOhms = 0.0; // of coil and capacitor in parallel
    };

    [[nodiscard]] bool hasDipCapacitance() const noexcept {
        return eqParts_ == EqParts::factoryCurvesDipCapacitance;
    }
    [[nodiscard]] DipLegs makeDipLegs(int position, double keyOhms) const noexcept;
    [[nodiscard]] analog::math::DoublePair
    dipTapHistoryVolts(const PairState &state) const noexcept;
    void advanceDipLegs(PairState &state, analog::math::DoublePair branchVolts) const noexcept;

    analog::transformer::TheveninSource source_{1.0, 1.0};
    std::array<double, networkBranchCount> extraOhms_{};
    EqParts eqParts_ = EqParts::secondaryReference;
    double sampleRate_ = 48000.0;
    double flatGain_ = 0.0;
    std::array<analog::network::SeriesRlcCompanion, networkBranchCount> companions_{};
    std::array<SampledDipParts, dipBranches.size()> sampledDips_{};
    DipLegs dipLegs_{};
    // Rows: N3 volts, then the volts across each branch. Columns: input volts, then each branch's
    // history volts.
    analog::math::SquareMatrix<portCount> transfer_{};
};

} // namespace analog::pullteq_m5e
