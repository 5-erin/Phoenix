#pragma once

#include <expected>

#include "ecs/Ecs.hpp"

namespace SceneFormat
{
    // Serializes the provided entities to the scene format,
    // load-able through `SceneFormat::Deserialize`
    // @param World
    // @param Root entities
    // @param Scene name
    // @return Scene file contents
    std::string serialize(const World& world, const std::vector<Id>& entities, const std::string_view& name);
    // Returns a vector of the entities in the scene with their descendants
    // @param World
    // @param Scene file contents
    // @return Root entities or error message
    std::expected<std::vector<Id>, std::string> deserialize(World& world, const std::string_view& data);
};
