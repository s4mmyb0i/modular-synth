#include "Modules/Output.h"
#include "Engine/Port.h"

void Output::prepare(double sampleRate, [[maybe_unused]] int maxBlockSize)
{
    sampleRate_ = static_cast<float>(sampleRate);
}

void Output::process(AudioProcessContext& context)
{
    for (int ch = 0; ch < 8; ++ch)
    {
        const InputPortBuffer& audioIn = context.inputs[ch];
        const InputPortBuffer& amountIn = context.inputs[ch + 8];
        const OutputPortBuffer& audioOut = context.outputs[ch];

        float* out = audioOut.channels[0];

        for (int i = 0; i < context.numSamples; ++i)
        {
            const float x = audioIn.connected ? audioIn.channels[0][i] : 0.0f;
            const float amount = amountIn.connected ? amountIn.channels[0][i] : 1.0f;
            out[i] = x * amount;
        }
    }
}

void Output::reset() {}
