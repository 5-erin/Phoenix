// Light.hpp, 28/11/2026
#include "datatype/Ecs.hpp"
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

    Reflection::GenericValue getData(uint64_t index) override;
    void setData(uint64_t index, const Reflection::GenericValue& value) override;
    const Reflection::FieldMap& getFields() override;

    Reflection::FieldMap fields;
};

struct SpotLightComponentRecord : public ComponentRecord<SpotLightComponent>
{
    SpotLightComponentRecord();

    Reflection::GenericValue getData(uint64_t index) override;
    void setData(uint64_t index, const Reflection::GenericValue& value) override;
    const Reflection::FieldMap& getFields() override;

    Reflection::FieldMap fields;
};

struct DirectionalLightComponentRecord : public ComponentRecord<DirectionalLightComponent>
{
    DirectionalLightComponentRecord();

    Reflection::GenericValue getData(uint64_t index) override;
    void setData(uint64_t index, const Reflection::GenericValue& value) override;
    const Reflection::FieldMap& getFields() override;

    Reflection::FieldMap fields;
};
