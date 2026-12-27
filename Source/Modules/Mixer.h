#pragma once

#include "Engine/Module.h"
#include "Engine/Port.h"

#include <atomic>

class Mixer final : public Module
{
public:
    static constexpr int kNumInputs = 8;
    static constexpr int kNumOutputs = 1;
    static constexpr int kNumChannelParams = 8;
    static constexpr int kNumParams = 9;
    static constexpr int kDefaultVisibleInputs = 2;
    static constexpr int kOutLevelParamIndex = 8;

    const char* getTypeId() const override
    {
        return "mixer";
    }
    const char* getDisplayName() const override
    {
        return "Mixer";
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
        return kNumInputs;
    }
    const Port* outputs() const override
    {
        return kOutputs;
    }
    int numOutputs() const override
    {
        return kNumOutputs;
    }

    const Param* params() const override
    {
        return kParams;
    }
    int numParams() const override
    {
        return kNumParams;
    }

    bool setParameter(int index, float value) override;
    bool getParameter(int index, float& value) const override;

    int getVisibleInputCount() const
    {
        return visibleInputCount_;
    }
    void setVisibleInputCount(int count);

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
    };

    static constexpr Port kOutputs[]{
        { "Out", PortKind::audio, PortDirection::output, 1 },
    };

    static constexpr Param kParams[]{
        { "level1", "1", 0.0f, 1.0f, 1.0f },     { "level2", "2", 0.0f, 1.0f, 1.0f },
        { "level3", "3", 0.0f, 1.0f, 1.0f },     { "level4", "4", 0.0f, 1.0f, 1.0f },
        { "level5", "5", 0.0f, 1.0f, 1.0f },     { "level6", "6", 0.0f, 1.0f, 1.0f },
        { "level7", "7", 0.0f, 1.0f, 1.0f },     { "level8", "8", 0.0f, 1.0f, 1.0f },
        { "outLevel", "Out", 0.0f, 1.0f, 1.0f },
    };

    float sampleRate_ = 44100.0f;
    std::atomic<float> levels_[kNumChannelParams]{
        kParams[0].defaultValue, kParams[1].defaultValue, kParams[2].defaultValue,
        kParams[3].defaultValue, kParams[4].defaultValue, kParams[5].defaultValue,
        kParams[6].defaultValue, kParams[7].defaultValue,
    };
    std::atomic<float> outLevel_{ kParams[kOutLevelParamIndex].defaultValue };
    int visibleInputCount_ = kDefaultVisibleInputs;
};
