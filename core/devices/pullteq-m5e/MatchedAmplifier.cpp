// Spec section 4, S3 to S6: fit to a secondary reference, not hardware validation.
#include "devices/pullteq-m5e/MatchedAmplifier.h"

#include "devices/pullteq-m5e/MatchedAmplifierValues.h"
#include "devices/pullteq-m5e/PairStates.h"

#include <cmath>
#include <numbers>

namespace analog::pullteq_m5e {

using namespace analog::math;

namespace {

DoublePair squared(DoublePair a) noexcept { return a * a; }

DoublePair gridCurrent(DoublePair grid) noexcept {
    const DoublePair excess = maxPair(grid - splat(matched::gridThreshold), splat(0.0));
    const DoublePair ratio = squared(squared(excess * splat(1.0 / matched::gridKnee)));
    return excess * ratio / (splat(1.0) + ratio);
}

DoublePair bend(DoublePair grid) noexcept {
    return squared(grid) * (splat(matched::bendSquare) + splat(matched::bendCube) * grid);
}

// drive / (1 + (drive / limit)^16)^(1/16)
DoublePair limitTube(DoublePair drive) noexcept {
    const DoublePair perLimit = select(drive > splat(0.0), splat(1.0 / matched::positiveLimit),
                                       splat(1.0 / matched::negativeLimit));
    const DoublePair power = squared(squared(squared(squared(drive * perLimit))));
    return drive / sqrt(sqrt(sqrt(sqrt(splat(1.0) + power))));
}

} // namespace

void MatchedAmplifier::prepare(double sampleRate) noexcept {
    cornerStep_ = std::tan(std::numbers::pi * matched::lowCornerHz / sampleRate);
    cornerGain_ = 1.0 / (1.0 + cornerStep_);
    chargeStep_ = 1.0 / (sampleRate * matched::chargeSeconds);
    releaseStep_ = 1.0 / (sampleRate * matched::releaseSeconds);
}

bool MatchedAmplifier::process(PairState &state, DoublePair *samples, int count) const noexcept {
    const DoublePair cornerStep = splat(cornerStep_);
    const DoublePair cornerGain = splat(cornerGain_);
    const DoublePair chargeStep = splat(chargeStep_);
    const DoublePair releaseStep = splat(releaseStep_);
    const DoublePair fluxScale = splat(matched::fluxReferenceHz / matched::lowCornerHz);
    const DoublePair fluxWidth = splat(matched::fluxWidth);
    const DoublePair gridLimit = splat(matched::gridLimit);
    const DoublePair inputLimit = splat(matched::inputLimit);

    PairState now = state;
    bool isValid = true;
    for (int i = 0; i < count; ++i) {
        isValid = isValid && areFinite(samples[i]);
        const DoublePair input = clampPair(samples[i], splat(0.0) - inputLimit, inputLimit);
        // A transformer passes no constant offset, so only the flux is kept free of it.
        const DoublePair moving = (input - now.offset) * cornerGain;
        now.offset = now.offset + splat(2.0) * cornerStep * moving;
        const DoublePair fluxStep = cornerStep * ((moving - now.flux) * cornerGain);
        const DoublePair low = now.flux + fluxStep;
        now.flux = low + fluxStep;
        const DoublePair flux = minPair(abs(low * fluxScale), splat(matched::fluxLimit));
        const DoublePair fluxSize = sqrt(squared(flux) + squared(fluxWidth)) - fluxWidth;
        const DoublePair transformed = input * (splat(1.0) + splat(matched::fluxGain) * fluxSize);

        const DoublePair grid =
            clampPair(transformed - now.bias, splat(0.0) - gridLimit, gridLimit);
        const DoublePair current = gridCurrent(grid);
        now.bias = now.bias + (current * chargeStep - now.bias * releaseStep);

        const DoublePair plate = limitTube(grid - splat(matched::gridDrop) * current + bend(grid));
        const DoublePair output = (plate - now.corner) * cornerGain;
        now.corner = now.corner + splat(2.0) * cornerStep * output;
        samples[i] = output;
    }
    state = now;
    return isValid && areFinite(now.offset) && areFinite(now.flux) && areFinite(now.bias) &&
           areFinite(now.corner);
}

double MatchedAmplifier::processSample(MatchedAmplifierState &state, double sample) const noexcept {
    const double output = processAlone(*this, state, sample);
    if (std::isfinite(sample) && std::isfinite(state.offset) && std::isfinite(state.flux) &&
        std::isfinite(state.bias) && std::isfinite(state.corner))
        return output;
    state = {};
    return 0.0;
}

} // namespace analog::pullteq_m5e
