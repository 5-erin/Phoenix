// Transform.cpp, 24/10/2026
#include "componentsV2/Transform.hpp"

Reflection::GenericValue TransformComponentRecord::getData(uint64_t index)
{
    return data[index];
}

void TransformComponentRecord::setData(uint64_t index, const Reflection::GenericValue& value)
{
    data[index] = value.AsMatrix();
}
