#pragma once

#include "UI/ModuleComponent.h"

class OutputComponent final : public ModuleComponent
{
public:
    OutputComponent(int moduleId, const Module& module);

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OutputComponent)
};
