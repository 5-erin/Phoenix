// Camera.hpp, 12/11/2026
#pragma once

#include "datatype/Ecs.hpp"

struct CameraComponent
{
    float fieldOfView = 90.f;
    bool flycam = false;
};

struct CameraComponentRecord : ComponentRecord<CameraComponent>
{
    CameraComponentRecord();

    Reflection::GenericValue getData(uint64_t index) override;
    void setData(uint64_t index, const Reflection::GenericValue& value) override;
    const Reflection::FieldMap& getFields() override;

    Reflection::FieldMap fields;
};
