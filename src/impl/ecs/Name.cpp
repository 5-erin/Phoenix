// Name.cpp, 12/11/2026
#include "ecs/Name.hpp"

NameComponentRecord::NameComponentRecord(World& world)
    : world(world)
{
}

Reflection::GenericValue NameComponentRecord::getData(uint64_t index)
{
    return data[index];
}

void NameComponentRecord::setData(uint64_t index, const Reflection::GenericValue& value)
{
    std::string name = value.AsString();

    data[index] = name;
    // We do this in `World::initialize` as well.
    world.named[name] = dense[index];
}
