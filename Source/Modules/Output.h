#pragma once

#include "Engine/Module.h"
#include "Engine/Port.h"

#include <atomic>

class Output final : public Module
{
public:
    static constexpr int kNumChannels = 8;
    static constexpr int kDefaultVisibleChannels = 2;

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
        return kNumChannels * 2;
    }
    const Port* outputs() const override
    {
        return kOutputs;
    }
    int numOutputs() const override
    {
        return kNumChannels;
    }

    const Param* params() const override
    {
        return kParams;
    }
    int numParams() const override
    {
        return kNumChannels;
    }

    bool setParameter(int index, float value) override;
    bool getParameter(int index, float& value) const override;

    int getVisibleChannelCount() const
    {
        return visibleChannelCount_;
    }
    void setVisibleChannelCount(int count);

    int hostOutputChannelCount() const override
    {
        return kNumChannels;
    }

private:
    static constexpr Port kInputs[]{
        { "Audio 1", PortKind::audio, PortDirection::input, 1 },
        { "Audio 2", PortKind::audio, PortDirection::input, 1 },
        { "Audio 3", PortKind::audio, PortDirection::input, 1 },
        { "Audio 4", PortKind::audio, PortDirection::input, 1 },
        { "Audio 5", PortKind::audio, PortDirection::input, 1 },
        { "Audio 6", PortKind::audio, PortDirection::input, 1 },
        { "Audio 7", PortKind::audio, PortDirection::input, 1 },
        { "Audio 8", PortKind::audio, PortDirection::input, 1 },

        { "Amount 1", PortKind::modulation, PortDirection::input, 1 },
        { "Amount 2", PortKind::modulation, PortDirection::input, 1 },
        { "Amount 3", PortKind::modulation, PortDirection::input, 1 },
        { "Amount 4", PortKind::modulation, PortDirection::input, 1 },
        { "Amount 5", PortKind::modulation, PortDirection::input, 1 },
        { "Amount 6", PortKind::modulation, PortDirection::input, 1 },
        { "Amount 7", PortKind::modulation, PortDirection::input, 1 },
        { "Amount 8", PortKind::modulation, PortDirection::input, 1 },
    };

    static constexpr Port kOutputs[]{
        { "Out 1", PortKind::audio, PortDirection::output, 1 },
        { "Out 2", PortKind::audio, PortDirection::output, 1 },
        { "Out 3", PortKind::audio, PortDirection::output, 1 },
        { "Out 4", PortKind::audio, PortDirection::output, 1 },
        { "Out 5", PortKind::audio, PortDirection::output, 1 },
        { "Out 6", PortKind::audio, PortDirection::output, 1 },
        { "Out 7", PortKind::audio, PortDirection::output, 1 },
        { "Out 8", PortKind::audio, PortDirection::output, 1 },
    };

    static constexpr Param kParams[]{
        { "amount1", "1", 0.0f, 1.0f, 1.0f }, { "amount2", "2", 0.0f, 1.0f, 1.0f },
        { "amount3", "3", 0.0f, 1.0f, 1.0f }, { "amount4", "4", 0.0f, 1.0f, 1.0f },
        { "amount5", "5", 0.0f, 1.0f, 1.0f }, { "amount6", "6", 0.0f, 1.0f, 1.0f },
        { "amount7", "7", 0.0f, 1.0f, 1.0f }, { "amount8", "8", 0.0f, 1.0f, 1.0f },
    };

    float sampleRate_ = 44100.0f;
    std::atomic<float> amounts_[kNumChannels]{
        kParams[0].defaultValue, kParams[1].defaultValue, kParams[2].defaultValue,
        kParams[3].defaultValue, kParams[4].defaultValue, kParams[5].defaultValue,
        kParams[6].defaultValue, kParams[7].defaultValue,
    };
    int visibleChannelCount_ = kDefaultVisibleChannels;
};
