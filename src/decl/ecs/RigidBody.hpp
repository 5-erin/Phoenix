// RigidBody.hpp, 17/12/2026
#pragma once

#include "ecs/Ecs.hpp"

enum class Collider : uint8_t
{
    Cube,          // Cube
    Sphere,        // Sphere
    Hulls,         // Hulls file
    MeshComponent, // Use the mesh from the attached `Mesh` component directly (usually a bad idea)
    count
};

struct RigidBodyComponent
{
    void loadHullsFile();

    glm::vec3 linearVelocity = {};
    glm::vec3 angularVelocity = {};

    float mass = 1.f;
    float density = 1.f;
    float friction = 50.f;
    float restitution = 0.2;
    float gravityFactor = 1.f;

    struct
    {
        glm::vec3 position = {};
        glm::vec3 size = { 1.f, 1.f, 1.f };
    } aabb;

    std::string hullsFile;

    struct Hull
    {
        glm::mat4 transform = { 1.f };
        uint32_t mesh = UINT32_MAX;
    };

    std::vector<Hull> hulls;

    Collider collider = Collider::Cube;

    bool dynamics = false;
    bool collides = true;
};

struct RigidBodyComponentRecord : ComponentRecord<RigidBodyComponent>
{
    RigidBodyComponentRecord();

    Reflection::GenericValue getData(uint64_t index) override;
    void setData(uint64_t index, const Reflection::GenericValue& value) override;
    const Reflection::FieldMap& getFields() override;

    Reflection::FieldMap fields;
};
