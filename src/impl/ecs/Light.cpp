// Light.cpp, 28/11/2026
#include "ecs/Light.hpp"

PointLightComponentRecord::PointLightComponentRecord()
{
    fields = {
        { "color", ECS_FIELD(PointLightComponentRecord, color, Color) },
        { "brightness", ECS_FIELD(PointLightComponentRecord, brightness, Double) },
    };
}

const Reflection::FieldMap& PointLightComponentRecord::getFields() const
{
    return fields;
}

SpotLightComponentRecord::SpotLightComponentRecord()
{
    fields = {
        { "color", ECS_FIELD(SpotLightComponentRecord, color, Color) },
        { "brightness", ECS_FIELD(SpotLightComponentRecord, brightness, Double) },
        { "spread", ECS_FIELD(SpotLightComponentRecord, spread, Double) },
    };
}

const Reflection::FieldMap& SpotLightComponentRecord::getFields() const
{
    return fields;
}

DirectionalLightComponentRecord::DirectionalLightComponentRecord()
{
    fields = {
        { "direction", ECS_FIELD(DirectionalLightComponentRecord, direction, Vector3) },
        { "color", ECS_FIELD(DirectionalLightComponentRecord, color, Color) },
        { "brightness", ECS_FIELD(DirectionalLightComponentRecord, brightness, Double) },
    };
}

const Reflection::FieldMap& DirectionalLightComponentRecord::getFields() const
{
    return fields;
}
