// Light.cpp, 28/11/2026
#include <format>

#include "componentsV2/Light.hpp"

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
    cell.Val.Component = { .cr = this, .index = index };
    cell.Type = Reflection::ValueType::Component;

    return cell;
}

void PointLightComponentRecord::setData(uint64_t index, const Reflection::GenericValue& value)
{
    value.ForEachMapPair([&](const Reflection::GenericValue& k, const Reflection::GenericValue& v)
    {
        std::string_view field = k.AsStringView();

        if (field == "color")
            data[index].color = v.AsColor();
        else if (field == "brightness")
            data[index].brightness = v.AsDouble();
        else
            throw std::runtime_error(std::format("Invalid field '{}'", field));
    });
}

const Reflection::FieldMap& PointLightComponentRecord::getFields()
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
    cell.Val.Component = { .cr = this, .index = index };
    cell.Type = Reflection::ValueType::Component;

    return cell;
}

void SpotLightComponentRecord::setData(uint64_t index, const Reflection::GenericValue& value)
{
    value.ForEachMapPair([&](const Reflection::GenericValue& k, const Reflection::GenericValue& v)
    {
        std::string_view field = k.AsStringView();

        if (field == "color")
            data[index].color = v.AsColor();
        else if (field == "brightness")
            data[index].brightness = v.AsDouble();
        else if (field == "spread")
            data[index].spread = v.AsDouble();
        else
            throw std::runtime_error(std::format("Invalid field '{}'", field));
    });
}

const Reflection::FieldMap& SpotLightComponentRecord::getFields()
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
    cell.Val.Component = { .cr = this, .index = index };
    cell.Type = Reflection::ValueType::Component;

    return cell;
}

void DirectionalLightComponentRecord::setData(uint64_t index, const Reflection::GenericValue& value)
{
    value.ForEachMapPair([&](const Reflection::GenericValue& k, const Reflection::GenericValue& v)
    {
        std::string_view field = k.AsStringView();

        if (field == "direction")
            data[index].direction = v.AsVector3();
        else if (field == "color")
            data[index].color = v.AsColor();
        else if (field == "brightness")
            data[index].brightness = v.AsDouble();
        else
            throw std::runtime_error(std::format("Invalid field '{}'", field));
    });
}

const Reflection::FieldMap& DirectionalLightComponentRecord::getFields()
{
    return fields;
}

