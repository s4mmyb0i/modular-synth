#include "Engine/Module.h"

#include <cstring>

bool Module::setParameter(int, float)
{
    return false;
}

bool Module::getParameter(int, float& value) const
{
    value = 0.0f;
    return false;
}

int Module::findParamIndex(const char* paramId) const
{
    if (paramId == nullptr)
        return -1;

    const Param* table = params();
    const int count = numParams();

    for (int i = 0; i < count; ++i)
        if (std::strcmp(table[i].id, paramId) == 0)
            return i;

    return -1;
}

bool Module::setParameter(const char* paramId, float value)
{
    const int index = findParamIndex(paramId);
    return index >= 0 ? setParameter(index, value) : false;
}

bool Module::getParameter(const char* paramId, float& value) const
{
    const int index = findParamIndex(paramId);
    return index >= 0 ? getParameter(index, value) : false;
}
