// RigidBody.cpp, 17/12/2026
#include <format>

#include "ecs/RigidBody.hpp"

RigidBodyComponentRecord::RigidBodyComponentRecord()
{
    fields = {
        { "linearVelocity", ECS_FIELD(RigidBodyComponentRecord, linearVelocity, Vector3) },
        { "angularVelocity", ECS_FIELD(RigidBodyComponentRecord, angularVelocity, Vector3) },
        { "density", ECS_FIELD(RigidBodyComponentRecord, density, Double) },
        { "friction", ECS_FIELD(RigidBodyComponentRecord, friction, Double) },
        { "resitution", ECS_FIELD(RigidBodyComponentRecord, restitution, Double) },
        { "gravityFactor", ECS_FIELD(RigidBodyComponentRecord, gravityFactor, Double) },
        { "hulls", ECS_FIELD(RigidBodyComponentRecord, hulls, String) },
        { "collider", Reflection::FieldDescriptor{
            .Name = "collider",
            .Read = [](ComponentRecordBase* cr, uint64_t index) -> Reflection::GenericValue
            {
                const RigidBodyComponentRecord* rbcr = (RigidBodyComponentRecord*)cr;
                return (int64_t)(rbcr->data[index].collider);
            },
            .Write = [](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value)
            {
                RigidBodyComponentRecord* rbcr = (RigidBodyComponentRecord*)cr;
                rbcr->data[index].collider = (Collider)value.AsInteger();
            },
            .Type = Reflection::ValueType::Integer,
        } },
        { "dynamics", ECS_FIELD(RigidBodyComponentRecord, dynamics, Boolean) },
        { "collides", ECS_FIELD(RigidBodyComponentRecord, collides, Boolean) },
    };
}

Reflection::GenericValue RigidBodyComponentRecord::getData(uint64_t index)
{
    Reflection::GenericValue value;
    value.Type = Reflection::ValueType::Component;
    value.Val.Component = { .cr = this, .index = index };

    return value;
}

void RigidBodyComponentRecord::setData(uint64_t index, const Reflection::GenericValue& value)
{
    value.ForEachMapPair([&](const Reflection::GenericValue& k, const Reflection::GenericValue& v)
    {
        const std::string_view field = k.AsStringView();

        if (const auto& it = fields.find(field); it != fields.end())
            it->second.Write(this, index, v);
        else
            throw std::runtime_error(std::format("Invalid field '{}'", field));
    });
}

const Reflection::FieldMap& RigidBodyComponentRecord::getFields()
{
    return fields;
}
