// Light.cpp, 28/11/2026
#include "ecs/Light.hpp"

PointLightComponentRecord::PointLightComponentRecord()
{
    fields = {
        { "color", ECS_FIELD(PointLightComponentRecord, color, Color) },
        { "brightness", ECS_FIELD(PointLightComponentRecord, brightness, Double) },
    };
}

Reflection::GenericValue PointLightComponentRecord::getData(uint64_t index)
{
    Reflection::GenericValue cell;
    cell.as.component = { .cr = this, .index = index };
    cell.Type = Reflection::ValueType::Component;

    return cell;
}

Reflection::FieldMap& PointLightComponentRecord::getFields()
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

Reflection::GenericValue SpotLightComponentRecord::getData(uint64_t index)
{
    Reflection::GenericValue cell;
    cell.as.component = { .cr = this, .index = index };
    cell.Type = Reflection::ValueType::Component;

    return cell;
}

Reflection::FieldMap& SpotLightComponentRecord::getFields()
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

Reflection::GenericValue DirectionalLightComponentRecord::getData(uint64_t index)
{
    Reflection::GenericValue cell;
    cell.as.component = { .cr = this, .index = index };
    cell.Type = Reflection::ValueType::Component;

    return cell;
}

Reflection::FieldMap& DirectionalLightComponentRecord::getFields()
{
    return fields;
}
