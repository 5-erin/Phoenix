// Mesh.cpp, 06/11/2026
#include <format>

#include "ecs/Mesh.hpp"
#include "asset/MaterialManager.hpp"
#include "asset/MeshProvider.hpp"

MeshComponentRecord::MeshComponentRecord()
{
    fields = {
        { "asset", Reflection::FieldDescriptor{
            .Read = ECS_FIELD_READ(MeshComponentRecord, asset),
            .Write = [](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value)
            {
                MeshComponentRecord* mcr = (MeshComponentRecord*)cr;
                MeshComponent& target = mcr->data[index];
                std::string newAsset = value.AsString();

                target.asset = newAsset;
                target.assetId = MeshProvider::Get()->LoadFromPath(newAsset);
            },
            .Type = Reflection::ValueType::String
        } },
        { "material", Reflection::FieldDescriptor{
            .Read = ECS_FIELD_READ(MeshComponentRecord, material),
            .Write = [](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value)
            {
                MeshComponentRecord* mcr = (MeshComponentRecord*)cr;
                MeshComponent& target = mcr->data[index];
                std::string newMaterial = value.AsString();

                target.material = newMaterial;
                target.materialId = MaterialManager::Get()->LoadFromPath(newMaterial);
            },
            .Type = Reflection::ValueType::String
        } },
        { "tint", ECS_FIELD(MeshComponentRecord, tint, Color) },
        { "opacity", ECS_FIELD(MeshComponentRecord, opacity, Double) },
        { "culling", Reflection::FieldDescriptor{
            .Read = ECS_FIELD_READ(MeshComponentRecord, culling),
            .Write = [](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value)
            {
                MeshComponentRecord* mcr = (MeshComponentRecord*)cr;
                int64_t culling = value.AsInteger();

                if (culling >= FaceCullingMode::start && culling < FaceCullingMode::count)
                    mcr->data[index].culling = (FaceCullingMode)culling;
                else
                    throw std::runtime_error(std::format("Invalid culling mode '{}'", culling));
            },
        } },
        { "castsShadows", ECS_FIELD(MeshComponentRecord, castsShadows, Boolean) },
    };
}

const Reflection::FieldMap& MeshComponentRecord::getFields() const
{
    return fields;
}
