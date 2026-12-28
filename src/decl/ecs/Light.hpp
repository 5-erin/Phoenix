// Light.hpp, 28/11/2026
#include "ecs/Ecs.hpp"
#include "datatype/Color.hpp"

struct PointLightComponent
{
    Color color = { 1.f, 1.f, 1.f };
    float brightness = 1.f;
};

struct SpotLightComponent
{
    Color color = { 1.f, 1.f, 1.f };
    float brightness = 1.f;
    float spread = 0.95f;
};

struct DirectionalLightComponent
{
    glm::vec3 direction = { 0.5f, 0.5f, 0.5f };
    Color color = { 1.f, 1.f, 1.f };
    float brightness = 1.f;
};

struct PointLightComponentRecord : public ComponentRecord<PointLightComponent>
{
    PointLightComponentRecord();

    const Reflection::FieldMap& getFields() const override;
    Reflection::FieldMap fields;
};

struct SpotLightComponentRecord : public ComponentRecord<SpotLightComponent>
{
    SpotLightComponentRecord();

    const Reflection::FieldMap& getFields() const override;
    Reflection::FieldMap fields;
};

struct DirectionalLightComponentRecord : public ComponentRecord<DirectionalLightComponent>
{
    DirectionalLightComponentRecord();

    const Reflection::FieldMap& getFields() const override;
    Reflection::FieldMap fields;
};
