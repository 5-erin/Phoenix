// Mesh.hpp, 06/11/2026
#pragma once

#include "ecs/Ecs.hpp"
#include "datatype/Color.hpp"
#include "asset/FaceCullingMode.hpp"

struct MeshComponent
{
    std::string asset = "phoenix://meshes/Cube";
    std::string material = "phoenix://materials/Checkered.mtl";
    uint32_t assetId = 0;
    uint32_t materialId = 0;
    Color tint = { 1.f, 1.f, 1.f };

    float opacity = 1.f;

    FaceCullingMode culling = FaceCullingMode::BackFace;
    bool castsShadows = true;
};

struct MeshComponentRecord : public ComponentRecord<MeshComponent>
{
    MeshComponentRecord();

    const Reflection::FieldMap& getFields() const override;
    Reflection::FieldMap fields;
};
