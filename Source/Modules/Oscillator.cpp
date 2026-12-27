#include "Modules/Oscillator.h"

#include "Engine/Port.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float kTwoPi = 6.28318530718f;
constexpr float kCvReferenceHz = 261.63f;
} // namespace

void Oscillator::prepare(double sampleRate, [[maybe_unused]] int maxBlockSize)
{
    sampleRate_ = static_cast<float>(sampleRate);
}

void Oscillator::process(AudioProcessContext& context)
{
    OutputPortBuffer& audioOut = context.outputs[0];
    const InputPortBuffer& pitchCv = context.inputs[0];
    const InputPortBuffer& fmIn = context.inputs[1];

    float* out = audioOut.channels[0];

    for (int i = 0; i < context.numSamples; ++i)
    {
        const bool pitchPatched = pitchCv.connected;
        const float cv = pitchCv.channels[0][i];
        const float fm = fmIn.channels[0][i];

        const float pitchHz = pitchPatched ? kCvReferenceHz * std::pow(2.0f, cv)
                                           : frequencyHz_.load(std::memory_order_relaxed);

        const float hz = std::max(0.0f, pitchHz + fm * 200.0f);
        const float phaseInc = hz / sampleRate_;

        out[i] = std::sin(phase_ * kTwoPi);
        phase_ += phaseInc;
        phase_ -= std::floor(phase_);
    }
}

void Oscillator::reset()
{
    phase_ = 0.0f;
}

bool Oscillator::setParameter(int index, float value)
{
    if (index != 0)
        return false;

    frequencyHz_.store(std::clamp(value, kParams[0].minValue, kParams[0].maxValue),
                       std::memory_order_relaxed);
    return true;
}

bool Oscillator::getParameter(int index, float& value) const
{
    if (index != 0)
        return false;

    value = frequencyHz_.load(std::memory_order_relaxed);
    return true;
}
