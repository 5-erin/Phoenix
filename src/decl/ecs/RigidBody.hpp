// RigidBody.hpp, 17/12/2026
#pragma once

#include "ecs/Ecs.hpp"

struct Collider_
{
    enum C : uint8_t
    {
        start,

        Cube = start,  // Cube
        Sphere,        // Sphere
        Hulls,         // Hulls file
        MeshComponent, // Use the mesh from the attached `Mesh` component directly (usually a bad idea)

        count
    };
};

using Collider = Collider_::C;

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

    const Reflection::FieldMap& getFields() const override;
    Reflection::FieldMap fields;
};
