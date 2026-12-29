// BuiltinComponents.hpp, 20/10/2026
#pragma once

#include <string_view>
#include "Ecs.hpp"

struct Ec_
{
    enum EC : Id
    {
        start = 1,

        // Relationship wildcard.
        Wildcard = 1,
        // Exclusive relationship.
        Exclusive,
        ChildOf,
        Name,

        Transform,
        Camera,
        Mesh,
        PointLight,
        SpotLight,
        DirectionalLight,
        RigidBody,
        Sound,
        Disabled,

        afterEnd,
        count = afterEnd - 1
    };
};

using Ec = Ec_::EC;

constexpr std::string_view EcNames[] = {
    "<INVALID>",
    "phoenix.Wildcard",
    "phoenix.Exclusive",
    "phoenix.ChildOf",
    "phoenix.Name",
    "phoenix.Transform",
    "phoenix.Camera",
    "phoenix.Mesh",
    "phoenix.PointLight",
    "phoenix.SpotLight",
    "phoenix.DirectionalLight",
    "phoenix.RigidBody",
    "phoenix.Sound",
    "phoenix.Disabled",
};

static_assert(std::size(EcNames) == Ec::afterEnd);
