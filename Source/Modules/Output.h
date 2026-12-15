#pragma once

#include "Engine/Module.h"
#include "Engine/Port.h"

class Output final : public Module
{
public:
    const char* getTypeId() const override
    {
        return "output";
    }
    const char* getDisplayName() const override
    {
        return "Output";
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
        return 16;
    }

    const Port* outputs() const override
    {
        return kOutputs;
    }

    int numOutputs() const override
    {
        return 8;
    }

private:
    static constexpr Port kInputs[]{
        { "Audio 1 In", PortKind::audio, PortDirection::input, 1 },
        { "Audio 2 In", PortKind::audio, PortDirection::input, 1 },
        { "Audio 3 In", PortKind::audio, PortDirection::input, 1 },
        { "Audio 4 In", PortKind::audio, PortDirection::input, 1 },
        { "Audio 5 In", PortKind::audio, PortDirection::input, 1 },
        { "Audio 6 In", PortKind::audio, PortDirection::input, 1 },
        { "Audio 7 In", PortKind::audio, PortDirection::input, 1 },
        { "Audio 8 In", PortKind::audio, PortDirection::input, 1 },

        { "Audio 1 Amount", PortKind::modulation, PortDirection::input, 1 },
        { "Audio 2 Amount", PortKind::modulation, PortDirection::input, 1 },
        { "Audio 3 Amount", PortKind::modulation, PortDirection::input, 1 },
        { "Audio 4 Amount", PortKind::modulation, PortDirection::input, 1 },
        { "Audio 5 Amount", PortKind::modulation, PortDirection::input, 1 },
        { "Audio 6 Amount", PortKind::modulation, PortDirection::input, 1 },
        { "Audio 7 Amount", PortKind::modulation, PortDirection::input, 1 },
        { "Audio 8 Amount", PortKind::modulation, PortDirection::input, 1 },
    };

    static constexpr Port kOutputs[]{
        { "Audio 1 Out", PortKind::audio, PortDirection::output, 1 },
        { "Audio 2 Out", PortKind::audio, PortDirection::output, 1 },
        { "Audio 3 Out", PortKind::audio, PortDirection::output, 1 },
        { "Audio 4 Out", PortKind::audio, PortDirection::output, 1 },
        { "Audio 5 Out", PortKind::audio, PortDirection::output, 1 },
        { "Audio 6 Out", PortKind::audio, PortDirection::output, 1 },
        { "Audio 7 Out", PortKind::audio, PortDirection::output, 1 },
        { "Audio 8 Out", PortKind::audio, PortDirection::output, 1 },
    };

    float sampleRate_ = 44100.0f;
};
