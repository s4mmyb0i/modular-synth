#pragma once

#include "Plugin/PluginProcessor.h"
#include "UI/ModuleComponent.h"

#include <memory>

namespace ModuleComponentFactory
{
std::unique_ptr<ModuleComponent>
create(ModularSynthProcessor& processor, int moduleId, Module& module);
}
