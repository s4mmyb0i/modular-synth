#include "Modules/Output.h"
#include "Engine/Port.h"

#include <algorithm>

void Output::prepare(double sampleRate, [[maybe_unused]] int maxBlockSize)
{
    sampleRate_ = static_cast<float>(sampleRate);
}

void Output::process(AudioProcessContext& context)
{
    for (int ch = 0; ch < kNumChannels; ++ch)
    {
        const InputPortBuffer& audioIn = context.inputs[ch];
        const InputPortBuffer& amountIn = context.inputs[ch + kNumChannels];
        const OutputPortBuffer& audioOut = context.outputs[ch];

        float* out = audioOut.channels[0];
        const float amountKnob = amounts_[ch].load(std::memory_order_relaxed);

        for (int i = 0; i < context.numSamples; ++i)
        {
            const float x = audioIn.connected ? audioIn.channels[0][i] : 0.0f;
            const float amountCv = amountIn.connected ? amountIn.channels[0][i] : 1.0f;
            out[i] = x * amountKnob * amountCv;
        }
    }
}

void Output::reset() {}

void Output::setVisibleChannelCount(int count)
{
    visibleChannelCount_ = std::clamp(count, 1, kNumChannels);
}

bool Output::setParameter(int index, float value)
{
    if (index < 0 || index >= kNumChannels)
        return false;

    amounts_[index].store(std::clamp(value, kParams[index].minValue, kParams[index].maxValue),
                          std::memory_order_relaxed);
    return true;
}

bool Output::getParameter(int index, float& value) const
{
    if (index < 0 || index >= kNumChannels)
        return false;

    value = amounts_[index].load(std::memory_order_relaxed);
    return true;
}
