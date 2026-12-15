#include "UI/OutputComponent.h"

OutputComponent::OutputComponent(int moduleId, const Module& module)
    : ModuleComponent(moduleId, module.getDisplayName(), module, 8, 8)
{
}
