// Camera.hpp, 12/11/2026
#pragma once

#include "ecs/Ecs.hpp"

struct CameraComponent
{
    float fieldOfView = 90.f;
    bool flycam = false;
};

struct CameraComponentRecord : ComponentRecord<CameraComponent>
{
    CameraComponentRecord();

    const Reflection::FieldMap& getFields() const override;
    Reflection::FieldMap fields;
};
