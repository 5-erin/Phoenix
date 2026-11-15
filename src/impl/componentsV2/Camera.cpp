// Camera.cpp, 12/11/2026
#include <format>

#include "componentsV2/Camera.hpp"

CameraComponentRecord::CameraComponentRecord()
{
    fields = {
        { "fieldOfView", ECS_FIELD(CameraComponentRecord, fieldOfView, Double) },
        { "flycam", ECS_FIELD(CameraComponentRecord, flycam, Boolean) },
    };
}

Reflection::GenericValue CameraComponentRecord::getData(uint64_t index)
{
    Reflection::GenericValue value;
    value.Type = Reflection::ValueType::Component;
    value.Val.Component = { .cr = this, .index = index };

    return value;
}

void CameraComponentRecord::setData(uint64_t index, const Reflection::GenericValue& value)
{
    value.ForEachMapPair([&](const Reflection::GenericValue& k, const Reflection::GenericValue& v)
    {
        const std::string_view field = k.AsStringView();

        if (field == "fieldOfView")
            data[index].fieldOfView = (float)v.AsDouble();
        else if (field == "flycam")
            data[index].flycam = v.AsBoolean();
        else
            throw std::runtime_error(std::format("Invalid field '{}'", field));
    });
}

const Reflection::FieldMap& CameraComponentRecord::getFields()
{
    return fields;
}
