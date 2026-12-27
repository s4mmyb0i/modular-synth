#pragma once

#include "Engine/Param.h"
#include "Engine/Port.h"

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

    virtual const Param* params() const
    {
        return nullptr;
    }
    virtual int numParams() const
    {
        return 0;
    }

    virtual bool setParameter(int index, float value);
    virtual bool getParameter(int index, float& value) const;

    int findParamIndex(const char* paramId) const;
    bool setParameter(const char* paramId, float value);
    bool getParameter(const char* paramId, float& value) const;

    virtual int hostOutputChannelCount() const
    {
        return 0;
    }
};
