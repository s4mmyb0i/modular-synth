#pragma once

#include "Engine/Module.h"
#include "Engine/Port.h"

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

    bool setParameter(ParamId id, float value) override;
    bool getParameter(ParamId id, float& value) const override;

private:
    static constexpr Port kInputs[]{
        { "Pitch CV", PortKind::modulation, PortDirection::input, 1 },
        { "FM In", PortKind::audio, PortDirection::input, 1 },
    };

    static constexpr Port kOutputs[]{
        { "Audio Out", PortKind::audio, PortDirection::output, 1 },
    };

    float sampleRate_ = 44100.0f;
    float frequencyHz_ = 220.0f;
    float phase_ = 0.0f;
};
