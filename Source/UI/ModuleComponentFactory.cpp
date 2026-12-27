#include "UI/ModuleComponentFactory.h"

#include "UI/MixerComponent.h"
#include "UI/OscillatorComponent.h"
#include "UI/OutputComponent.h"

#include <cstring>
#include <functional>

namespace ModuleComponentFactory
{
namespace
{
using Creator =
    std::function<std::unique_ptr<ModuleComponent>(ModularSynthProcessor&, int, Module&)>;

struct Entry
{
    const char* typeId;
    Creator create;
};

const Entry* findEntry(const char* typeId)
{
    static const Entry kEntries[]{
        { "oscillator",
          [](ModularSynthProcessor& processor, int moduleId, Module& module)
          { return std::make_unique<OscillatorComponent>(processor, moduleId, module); } },
        { "output",
          [](ModularSynthProcessor& processor, int moduleId, Module& module)
          { return std::make_unique<OutputComponent>(processor, moduleId, module); } },
        { "mixer",
          [](ModularSynthProcessor& processor, int moduleId, Module& module)
          { return std::make_unique<MixerComponent>(processor, moduleId, module); } },
    };

    if (typeId == nullptr)
        return nullptr;

    for (const auto& entry : kEntries)
        if (std::strcmp(entry.typeId, typeId) == 0)
            return &entry;

    return nullptr;
}
} // namespace

std::unique_ptr<ModuleComponent>
create(ModularSynthProcessor& processor, int moduleId, Module& module)
{
    if (const Entry* entry = findEntry(module.getTypeId()))
        return entry->create(processor, moduleId, module);

    return std::make_unique<ModuleComponent>(moduleId, module.getDisplayName(), module);
}
} // namespace ModuleComponentFactory
