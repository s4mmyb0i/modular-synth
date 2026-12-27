#include "Modules/ModuleRegistry.h"

#include "Modules/Oscillator.h"
#include "Modules/Output.h"
#include "Modules/Mixer.h"

#include <cstring>

namespace ModuleRegistry
{
const std::vector<ModuleDescriptor>& all()
{
    static const std::vector<ModuleDescriptor> descriptors{
        { "oscillator", "Oscillator", [] { return std::make_unique<Oscillator>(); } },
        { "output", "Output", [] { return std::make_unique<Output>(); } },
        { "mixer", "Mixer", [] { return std::make_unique<Mixer>(); } },
    };

    return descriptors;
}

const ModuleDescriptor* find(const char* typeId)
{
    if (typeId == nullptr)
        return nullptr;

    for (const ModuleDescriptor& descriptor : all())
        if (std::strcmp(descriptor.typeId, typeId) == 0)
            return &descriptor;

    return nullptr;
}

std::unique_ptr<Module> create(const char* typeId)
{
    if (const ModuleDescriptor* descriptor = find(typeId))
        return descriptor->create();

    return nullptr;
}
} // namespace ModuleRegistry
