#include "UI/ModuleComponentFactory.h"

#include "Modules/Oscillator.h"
#include "Modules/Output.h"
#include "UI/OscillatorComponent.h"
#include "UI/OutputComponent.h"

#include <cstring>

namespace ModuleComponentFactory
{
std::unique_ptr<ModuleComponent>
create(ModularSynthProcessor& processor, int moduleId, Module& module)
{
    const char* typeId = module.getTypeId();

    if (std::strcmp(typeId, "oscillator") == 0)
        return std::make_unique<OscillatorComponent>(processor, moduleId, module);

    if (std::strcmp(typeId, "output") == 0)
        return std::make_unique<OutputComponent>(moduleId, module);

    return std::make_unique<ModuleComponent>(moduleId, module.getDisplayName(), module);
}
} // namespace ModuleComponentFactory
