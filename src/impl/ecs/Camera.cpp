// Camera.cpp, 12/11/2026
#include "ecs/Camera.hpp"

CameraComponentRecord::CameraComponentRecord()
{
    fields = {
        { "fieldOfView", ECS_FIELD(CameraComponentRecord, fieldOfView, Double) },
        { "flycam", ECS_FIELD(CameraComponentRecord, flycam, Boolean) },
    };
}

const Reflection::FieldMap& CameraComponentRecord::getFields() const
{
    return fields;
}
