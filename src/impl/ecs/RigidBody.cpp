// RigidBody.cpp, 17/12/2026
#include <format>
#include <nljson.hpp>

#include "ecs/RigidBody.hpp"
#include "asset/MeshProvider.hpp"
#include "FileRW.hpp"
#include "Log.hpp"

RigidBodyComponentRecord::RigidBodyComponentRecord()
{
    fields = {
        { "linearVelocity", ECS_FIELD(RigidBodyComponentRecord, linearVelocity, Vector3) },
        { "angularVelocity", ECS_FIELD(RigidBodyComponentRecord, angularVelocity, Vector3) },
        { "density", ECS_FIELD(RigidBodyComponentRecord, density, Double) },
        { "friction", ECS_FIELD(RigidBodyComponentRecord, friction, Double) },
        { "resitution", ECS_FIELD(RigidBodyComponentRecord, restitution, Double) },
        { "gravityFactor", ECS_FIELD(RigidBodyComponentRecord, gravityFactor, Double) },
        { "hullsFile", Reflection::FieldDescriptor{
            .Name = "hullsFile",
            .Read = ECS_FIELD_READ(RigidBodyComponentRecord, hullsFile),
            .Write = [](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value, const void*)
            {
                RigidBodyComponentRecord* rbcr = (RigidBodyComponentRecord*)cr;
                RigidBodyComponent& rb = rbcr->data[index];
                rb.hullsFile = value.AsString();
                rb.loadHullsFile();
            }
        } },
        { "collider", Reflection::FieldDescriptor{
            .Name = "collider",
            .Read = [](ComponentRecordBase* cr, uint64_t index) -> Reflection::GenericValue
            {
                const RigidBodyComponentRecord* rbcr = (RigidBodyComponentRecord*)cr;
                return (int64_t)(rbcr->data[index].collider);
            },
            .Write = [](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value, const void*)
            {
                RigidBodyComponentRecord* rbcr = (RigidBodyComponentRecord*)cr;
                int64_t collider = value.AsInteger();

                if (collider < 0 || collider >= (int64_t)Collider::count)
                    throw std::runtime_error(std::format("Invalid collider type '{}'", collider));

                rbcr->data[index].collider = (Collider)collider;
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
            it->second.Write(this, index, v, &it->second);
        else
            throw std::runtime_error(std::format("Invalid field '{}'", field));
    });
}

Reflection::FieldMap& RigidBodyComponentRecord::getFields()
{
    return fields;
}

static glm::mat4 getMatrixFromJson(const nlohmann::json& Json)
{
    glm::mat4 mat;
    for (int col = 0; col < 4; col++)
        for (int row = 0; row < 4; row++)
            mat[col][row] = float(Json[col][row]);

    return mat;
}

void RigidBodyComponent::loadHullsFile()
{
    hulls.clear();

    if (hullsFile.empty())
        return;

    bool readSuccess = true;
    const std::string& hullsContent = FileRW::ReadFile(hullsFile, &readSuccess);

    if (!readSuccess)
    {
        Log.ErrorF("Failed to read Hulls File '{}': {}", hullsFile, hullsContent);
        return;
    }

    nlohmann::json data;

    try
    {
        data = nlohmann::json::parse(hullsContent);
    }
    catch (const nlohmann::json::parse_error& err)
    {
        Log.ErrorF("Failed to parse Hulls File '{}': {}", hullsFile, err.what());
        return;
    }

    try
    {
        MeshProvider* meshProv = MeshProvider::Get();

        for (size_t index = 0; index < data["Hulls"].size(); index++)
        {
            const nlohmann::json& hullData = data["Hulls"][index];

            if (hullData.type() == nlohmann::json::value_t::string)
                hulls.push_back(Hull{ .mesh = meshProv->LoadFromPath((std::string)hullData) });
            else
                hulls.push_back(Hull{
                    .transform = getMatrixFromJson(hullData["Transform"]),
                    .mesh = data["Mesh"]
                });
        }
    }
    catch (const nlohmann::json::type_error& err)
    {
        Log.ErrorF("Error loading Hulls File '{}': {}", hullsFile, err.what());
        hulls.clear();
        return;
    }
}
