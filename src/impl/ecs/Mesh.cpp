// Mesh.cpp, 06/11/2026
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
    };
}

Reflection::GenericValue MeshComponentRecord::getData(uint64_t index)
{
    Reflection::GenericValue cell;
    cell.as.component = { .cr = this, .index = index };
    cell.Type = Reflection::ValueType::Component;

    return cell;
}

Reflection::FieldMap& MeshComponentRecord::getFields()
{
    return fields;
}
