#include "Modules/Mixer.h"
#include "Engine/Port.h"

#include <algorithm>

void Mixer::prepare(double sampleRate, [[maybe_unused]] int maxBlockSize)
{
    sampleRate_ = static_cast<float>(sampleRate);
}

void Mixer::process(AudioProcessContext& context)
{
    float* out = context.outputs[0].channels[0];

    for (int i = 0; i < context.numSamples; ++i)
    {
        float mix = 0.0f;
        for (int ch = 0; ch < kNumInputs; ++ch)
        {
            const InputPortBuffer& audioIn = context.inputs[ch];
            const float x = audioIn.connected ? audioIn.channels[0][i] : 0.0f;
            mix += x * levels_[ch].load(std::memory_order_relaxed);
        }
        out[i] = mix * outLevel_.load(std::memory_order_relaxed);
    }
}

void Mixer::setVisibleInputCount(int count)
{
    visibleInputCount_ = std::clamp(count, 1, kNumInputs);
}

void Mixer::reset() {}

bool Mixer::setParameter(int index, float value)
{
    if (index < 0 || index >= kNumParams)
        return false;

    const float clamped = std::clamp(value, kParams[index].minValue, kParams[index].maxValue);
    if (index == kOutLevelParamIndex)
        outLevel_.store(clamped, std::memory_order_relaxed);
    else
        levels_[index].store(clamped, std::memory_order_relaxed);
    return true;
}

bool Mixer::getParameter(int index, float& value) const
{
    if (index < 0 || index >= kNumParams)
        return false;

    value = index == kOutLevelParamIndex ? outLevel_.load(std::memory_order_relaxed)
                                         : levels_[index].load(std::memory_order_relaxed);
    return true;
}
