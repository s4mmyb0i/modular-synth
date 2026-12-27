#pragma once

#include "Engine/Module.h"
#include "Engine/Port.h"

#include <atomic>

class Oscillator final : public Module
{
public:
    const char* getTypeId() const override
    {
        return "oscillator";
    }
    const char* getDisplayName() const override
    {
        return "Oscillator";
    }

    void prepare(double sampleRate, int maxBlockSize) override;
    void process(AudioProcessContext& context) override;
    void reset() override;

    const Port* inputs() const override
    {
        return kInputs;
    }
    int numInputs() const override
    {
        return 2;
    }
    const Port* outputs() const override
    {
        return kOutputs;
    }
    int numOutputs() const override
    {
        return 1;
    }

    const Param* params() const override
    {
        return kParams;
    }
    int numParams() const override
    {
        return 1;
    }

    bool setParameter(int index, float value) override;
    bool getParameter(int index, float& value) const override;

private:
    static constexpr Port kInputs[]{
        { "Pitch", PortKind::modulation, PortDirection::input, 1 },
        { "FM", PortKind::audio, PortDirection::input, 1 },
    };

    static constexpr Port kOutputs[]{
        { "Out", PortKind::audio, PortDirection::output, 1 },
    };

    static constexpr Param kParams[]{
        { "frequencyHz", "Freq", 20.0f, 20000.0f, 220.0f },
    };

    float sampleRate_ = 44100.0f;
    std::atomic<float> frequencyHz_{ kParams[0].defaultValue };
    float phase_ = 0.0f;
};
