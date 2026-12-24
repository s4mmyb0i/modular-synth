#pragma once

#include "Engine/Module.h"

#include <functional>
#include <memory>
#include <vector>

struct ModuleDescriptor
{
    const char* typeId = "";
    const char* displayName = "";
    std::function<std::unique_ptr<Module>()> create;
};

namespace ModuleRegistry
{
const std::vector<ModuleDescriptor>& all();
const ModuleDescriptor* find(const char* typeId);
std::unique_ptr<Module> create(const char* typeId);
} // namespace ModuleRegistry
