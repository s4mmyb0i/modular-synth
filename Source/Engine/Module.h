#pragma once

#include "Engine/Port.h"

enum class ParamId
{
    frequencyHz,
};

struct AudioProcessContext
{
    InputPortBuffer* inputs = nullptr;
    OutputPortBuffer* outputs = nullptr;
    int numInputs = 0;
    int numOutputs = 0;
    int numSamples = 0;
};

class Module
{
public:
    virtual ~Module() = default;

    virtual const char* getTypeId() const = 0;
    virtual const char* getDisplayName() const = 0;

    virtual void prepare(double sampleRate, int maxBlockSize) = 0;
    virtual void process(AudioProcessContext& context) = 0;
    virtual void reset() = 0;

    virtual const Port* inputs() const = 0;
    virtual int numInputs() const = 0;
    virtual const Port* outputs() const = 0;
    virtual int numOutputs() const = 0;

    virtual bool setParameter(ParamId, float)
    {
        return false;
    }

    virtual bool getParameter(ParamId, float& value) const
    {
        value = 0.0f;
        return false;
    }
};
