// Transform.cpp, 24/10/2026
#include "ecs/Transform.hpp"

void TransformComponentRecord::insertData()
{
    data.emplace_back(1.f);
}

Reflection::GenericValue TransformComponentRecord::getData(uint64_t index)
{
    return data[index];
}

void TransformComponentRecord::setData(uint64_t index, const Reflection::GenericValue& value)
{
    data[index] = value.AsMatrix();
}
