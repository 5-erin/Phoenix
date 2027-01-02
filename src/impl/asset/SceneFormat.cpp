// TODO: cleanup code!

#include <charconv>
#include <chrono>
#include <nljson.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <tracy/Tracy.hpp>

#include "asset/SceneFormat.hpp"

#include "asset/MaterialManager.hpp"
#include "asset/ModelImporter.hpp"
#include "datatype/ComponentDependencies.hpp"
#include "datatype/JsonGenerics.hpp"
#include "component/Transform.hpp"
#include "component/RigidBody.hpp"
#include "component/Light.hpp"
#include "component/Mesh.hpp"
#include "Utilities.hpp"
#include "Log.hpp"

#include "ecs/BuiltinComponents.hpp"
#include "geometry/DecomposeTRS.hpp"
#include "ecs/RigidBody.hpp"
#include "ecs/Transform.hpp"
#include "ecs/Light.hpp"
#include "ecs/Mesh.hpp"
#include "ecs/Name.hpp"
#include "Engine.hpp"

#define SF_WARN(err, ...) Log.WarningF( \
    "Deserialization warning: " err,    \
    __VA_ARGS__                         \
)                                       \

static glm::vec2 getVector2FromJson(const nlohmann::json& Json)
{
    glm::vec2 Vec2;

    try
    {
        Vec2 = glm::vec2(
            Json[0],
            Json[1]
        );
    }
    catch (const nlohmann::json::type_error& TErr)
    {
        Log.WarningF(
            "Could not read Vector2: {}",
            TErr.what()
        );
    }

    return Vec2;
}

static glm::vec3 getVector3FromJson(const nlohmann::json& Json)
{
    glm::vec3 Vec3;

    try
    {
        Vec3 = glm::vec3(
            Json[0],
            Json[1],
            Json[2]
        );
    }
    catch (const nlohmann::json::type_error& TErr)
    {
        Log.WarningF(
            "Could not read Vector3: {}",
            TErr.what()
        );
    }

    return Vec3;
}

static Color getColorFromJson(const nlohmann::json& Json)
{
    Color col;

    try
    {
        col = Color(
            Json[0],
            Json[1],
            Json[2]
        );
    }
    catch (const nlohmann::json::type_error& TErr)
    {
        Log.WarningF(
            "Could not read Color: {}",
            TErr.what()
        );
    }

    return col;
}

static glm::mat4 getMatrixFromJson(const nlohmann::json& Json)
{
    glm::mat4 mat;

    try
    {
        // 01/09/2024:
        // not even explicitly saying they're `float`s with
        // "<4, 4, float>" will get GLM to cast them :pensive:
        // like bro they'll listen to you if you tell them
        // don't be angry at them they don't even know what you want them to do
        // :,(

        for (int col = 0; col < 4; col++)
            for (int row = 0; row < 4; row++)
                mat[col][row] = float(Json[col][row]);
    }
    catch (const nlohmann::json::type_error& TErr)
    {
        Log.WarningF(
            "Could not read Matrix: {}",
            TErr.what()
        );
    }

    return mat;
}

static float getVersion(const std::string_view& MapFileContents)
{
    size_t matchLocation = MapFileContents.find("#Version");

    float version = 1.f;

    if (matchLocation != std::string::npos)
    {
        std::string_view subStr = MapFileContents.substr(matchLocation + 9, 4);
        std::from_chars(subStr.data(), subStr.data() + subStr.size(), version);
    }

    return version;
}

static std::expected<std::vector<Id>, std::string> loadSceneVersion1(
    World& world,
    const std::string_view& data
)
{
    ZoneScoped;

    nlohmann::json JsonData;

    try
    {
        ZoneScopedN("ParseJson");
        JsonData = nlohmann::json::parse(data);
    }
    catch (const nlohmann::json::parse_error& e)
    {
        return std::unexpected(std::format(
            "JSON Parsing error: {}",
            e.what()
        ));
    }

    std::string sceneName = JsonData.value("SceneName", "<UNNAMED SCENE>");

    const nlohmann::json& PartsNode = JsonData["parts"];
    const nlohmann::json& ModelsNode = JsonData.value("props", nlohmann::json{});
    const nlohmann::json& LightsNode = JsonData["lights"];

    std::vector<Id> entities;
    entities.reserve(PartsNode.size() + ModelsNode.size() + LightsNode.size());

    for (uint32_t Index = 0; Index < ModelsNode.size(); Index++)
    {
        nlohmann::json PropObject;

        try
        {
            PropObject = ModelsNode[Index];
        }
        catch (const nlohmann::json::type_error& e)
        {
            RAISE_RT("Failed to decode map data: {}", e.what());
        }

        std::string ModelPath = PropObject["path"];

        glm::vec3 Position = getVector3FromJson(PropObject["position"]);
        //Vector3 Orientation = GetVector3FromJson(PropObject["orient"]);
        glm::vec3 Size = getVector3FromJson(PropObject["size"]);

        ModelLoader Loader = ModelLoader(ModelPath.c_str(), PHX_GAMEOBJECT_NULL_ID);
        if (EcTransform* trans = Loader.Model->FindComponent<EcTransform>())
        {
            trans->Transform = glm::translate(glm::mat4(1.f), Position);
            trans->SetWorldSize(Size);
        }

        std::string modelName = PropObject.value("name", "<UN-NAMED>");
        Loader.Model->Name = modelName;
        entities.push_back(Loader.Model);

        for (const ObjectHandle& obj : Loader.Model->GetDescendants())
        {
            auto prop_3d = obj->FindComponent<EcMesh>();

            if (!prop_3d)
                continue;

            if (PropObject.find("facecull") != PropObject.end())
            {
                std::string facecullNameStr = std::string(PropObject["facecull"]);
                const char* facecullName = facecullNameStr.c_str();

                if (strcmp(facecullName, "none") == 0)
                    prop_3d->FaceCulling = FaceCullingMode::None;

                else if (strcmp(facecullName, "front") == 0)
                    prop_3d->FaceCulling = FaceCullingMode::FrontFace;

                else if (strcmp(facecullName, "back") == 0)
                    prop_3d->FaceCulling = FaceCullingMode::BackFace;

                else
                    prop_3d->FaceCulling = FaceCullingMode::BackFace;
            }

            if (EcRigidBody* crb = obj->FindComponent<EcRigidBody>())
                crb->PhysicsDynamics = PropObject.value("computePhysics", 0) == 1 ? true : false;
        }
    }

    MaterialManager* mtlManager = MaterialManager::Get();

    for (uint32_t Index = 0; Index < PartsNode.size(); Index++)
    {
        const nlohmann::json& Object = PartsNode[Index];

        Id e = world.entity();
        World::ComponentData mcd = world.add(e, Ec::Mesh);
        World::ComponentData tcd = world.add(e, Ec::Transform);
        World::ComponentData rcd = world.add(e, Ec::RigidBody);
        entities.push_back(e);

        MeshComponent& mesh = ((MeshComponentRecord*)mcd.cr)->data[mcd.index];

        if (const auto& it = Object.find("name"); it != Object.end())
        {
            World::ComponentData ncd = world.add(e, Ec::Name);
            ncd.cr->setData(ncd.index, (std::string)it.value());
        }

        glm::vec3 Position = getVector3FromJson(Object["position"]);
        glm::vec3 Orientation{};

        if (Object.find("orient") != Object.end())
        {
            Orientation = getVector3FromJson(Object["orient"]);
            /*
            Orientation = Vector3(
                Orientation.Y,
                Orientation.Z,
                Orientation.X
            );
            */
        }

        glm::mat4 trans = glm::mat4(1.f);
        trans = glm::scale(trans, getVector3FromJson(Object["size"]));
        trans = glm::translate(trans, (glm::vec3)Position);

        // YXZ Rotation order
        trans = glm::rotate(
            trans,
            glm::radians(Orientation.y),
            glm::vec3(0.f, 1.f, 0.f)
        );
        trans = glm::rotate(
            trans,
            glm::radians(Orientation.x),
            glm::vec3(1.f, 0.f, 0.f)
        );
        trans = glm::rotate(
            trans,
            glm::radians(Orientation.z),
            glm::vec3(0.f, 0.f, 1.f)
        );

        tcd.cr->setData(tcd.index, trans);

        if (Object.find("color") != Object.end())
            mesh.tint = getColorFromJson(Object["color"]);

        if (Object.find("material") != Object.end())
        {
            std::string material = (std::string)Object["material"];
            uint32_t MeshMaterial = mtlManager->LoadFromPath(material);
            mesh.materialId = MeshMaterial;
            mesh.material = material;
        }
        else if (Object.find("textures") != Object.end())
        {

        }

        RigidBodyComponent& rigid = ((RigidBodyComponentRecord*)rcd.cr)->data[rcd.index];
        rigid.dynamics = Object.value("computePhysics", 0) == 1 ? true : false;
    }

    for (uint32_t LightIndex = 0; LightIndex < LightsNode.size(); LightIndex++)
    {
        const nlohmann::json& LightObject = LightsNode[LightIndex];

        std::string LightType = LightObject["type"];

        Id e = world.entity();
        entities.push_back(e);

        glm::vec3 position = getVector3FromJson(LightObject["position"]);

        if (LightType == "PointLight")
        {
            World::ComponentData plcd = world.add(e, Ec::PointLight);
            World::ComponentData trcd = world.add(e, Ec::Transform);

            PointLightComponent& Pointlight = ((PointLightComponentRecord*)plcd.cr)->data[plcd.index];
            Pointlight.color = getColorFromJson(LightObject["color"]);
            Pointlight.brightness = LightObject["range"];

            glm::mat4& trans = ((TransformComponentRecord*)trcd.cr)->data[trcd.index];
            trans = glm::translate(glm::mat4(1.f), position);
        }
        else if (LightType == "DirectionalLight")
        {
            World::ComponentData dlcd = world.add(e, Ec::DirectionalLight);
            DirectionalLightComponent& directional = ((DirectionalLightComponentRecord*)dlcd.cr)->data[dlcd.index];

            directional.direction = position;
        }
    }

    return entities;
}

// For Versions < 2.12, certain components would automatically add other components
// Such as `Mesh` adding `Transform`. Replicate this behaviour for older scenes
static void addLegacyComponentDependencies(const ObjectHandle& object)
{
    for (const ReflectorRef& r : object->Components)
    {
        for (EntityComponent ecx : GetCommonDependenciesForComponent(r.Type))
        {
            if (!object->FindComponentByType(ecx))
                object->AddComponent(ecx);
        }
    }
}

static Id createEntityFromJsonItem(World& world, const nlohmann::json& Item, uint32_t ItemIndex, float Version)
{
    if (Version == 2.f)
    {
        const auto& classNameJson = Item.find("$_class");

        if (classNameJson == Item.end())
        {
            SF_WARN("Object #{} was missing its '$_class' key, skipping", ItemIndex);
            return 0;
        }

        std::string className = classNameJson.value();
        if (className == "Primitive")
            className = "Mesh";

        ObjectHandle object = GameObjectManager::s_Create(className);
        addLegacyComponentDependencies(object);

        return object;
    }
    else
    {
        const auto& components = Item.find("$_components");

        if (components == Item.end())
        {
            SF_WARN("Object #{} was missing its '$_components' key, skipping", ItemIndex);
            return 0;
        }

        Id e = world.entity();

        for (auto it = components.value().begin(); it != components.value().end(); it++)
        {
            std::string name = it.value();

            if (Version < 2.15f && name == "AnimationAsset")
                name = "Animation";

            Id c = 0;

            for (Id ci = Ec::start; ci < Ec::count; ci++)
            {
                if (name == EcNames[ci].data() + strlen("phoenix."))
                {
                    c = ci;
                    break;
                }
            }

            if (c != 0)
            {
                world.add(e, c);

                if (c == Ec::Mesh)
                    world.add(e, Ec::Transform);
            }
            else
                SF_WARN("Invalid component '{}'", name);
        }

        /*
        if (const auto& tagIt = Item.find("$_tags"); tagIt != Item.end())
        {
            for (size_t i = 0; i < tagIt.value().size(); i++)
                object->AddTag(tagIt.value()[i]);
        }
        */

        return e;
    }
}

static Reflection::GenericValue castJsonToGeneric(const std::string_view& propName, Reflection::ValueType propType, const nlohmann::json& memberValue)
{
    switch (propType)
    {
    case Reflection::ValueType::String:
        return (std::string)memberValue;

    case Reflection::ValueType::Boolean:
        return (bool)memberValue;

    case Reflection::ValueType::Double:
        return (double)memberValue;

    case Reflection::ValueType::Integer:
        return (int)memberValue;

    case Reflection::ValueType::Color:
        return getColorFromJson(memberValue);

    case Reflection::ValueType::Vector2:
        return getVector2FromJson(memberValue);

    case Reflection::ValueType::Vector3:
        return getVector3FromJson(memberValue);

    case Reflection::ValueType::Matrix:
        return getMatrixFromJson(memberValue);

    case Reflection::ValueType::Array:
    {
        std::vector<Reflection::GenericValue> array;
        array.resize(memberValue.size());

        for (size_t i = 0; i < array.size(); i++)
            array[i] = JsonToGeneric(memberValue[i]);

        return array;
    }

    case Reflection::ValueType::Any:
        return JsonToGeneric(memberValue);

    [[unlikely]] default:
    {
        SF_WARN(
            "Property '{}' cannot be deserialized because its type ({}) is not supported",
            propName,
            Reflection::TypeAsString(propType)
        );

        return Reflection::GenericValue::Null();
    }

    }
}

// kill with fire
static std::expected<std::vector<Id>, std::string> loadSceneVersion2(World& world, const std::string_view& Contents, float Version)
{
    ZoneScoped;
    nlohmann::json jsonData;

    try
    {
        ZoneScopedN("ParseJson");
        jsonData = nlohmann::json::parse(Contents);
    }
    catch (const nlohmann::json::parse_error& e)
    {
        return std::unexpected(std::format(
            "V2 - JSON Parsing error: {}",
            e.what()
        ));
    }

    std::string sceneName = jsonData.value("SceneName", "<UNNAMED SCENE>");

    if (jsonData.find("GameObjects") == jsonData.end())
    {
        return std::unexpected(std::format(
            "The `GameObjects` key is not present in scene '{}'",
            sceneName
        ));
    }

    const nlohmann::json& gameObjectsNode = jsonData["GameObjects"];

    std::unordered_map<uint32_t, Id> sceneIdToEntityId;
    std::vector<Id> entities;
    std::vector<Id> roots;

    sceneIdToEntityId.reserve(gameObjectsNode.size());
    entities.reserve(gameObjectsNode.size());

    for (uint32_t itemIndex = 0; itemIndex < gameObjectsNode.size(); itemIndex++)
    {
        const nlohmann::json& item = gameObjectsNode[itemIndex];
        Id e = createEntityFromJsonItem(world, item, itemIndex, Version);
        entities.push_back(e);
        roots.push_back(e);

        /*
        if (const auto& link = item.find("$_sceneLink"); link != item.end())
        {
            bool subSceneExists = true;
            std::string subSceneContents = FileRW::ReadFile(link.value());

            if (!subSceneExists)
            {
                bool dess = true;
                std::vector<ObjectHandle> subRoots = SceneFormat::Deserialize(subSceneContents, &dess);

                if (dess)
                {
                    for (const ObjectHandle& sub : subRoots)
                        sub->SetParent(newObject);
                }
                else
                {
                    SF_WARN("Sub-scene '{}' failed to deserialize: {}", (std::string)link.value(), SceneFormat::GetLastErrorString());
                }
            }
            else
            {
                SF_WARN("Sub-scene file '{}' not found", (std::string)link.value());
            }
        }
        */

        if (const auto& idIt = item.find("$_objectId"); idIt != item.end())
            sceneIdToEntityId[(uint32_t)idIt.value()] = e;

        // https://json.nlohmann.me/features/iterators/#access-object-key-during-iteration
        for (auto propIt = item.begin(); propIt != item.end(); propIt++)
        {
            std::string propName = propIt.key();

            // reserved prefix for data which needs to be saved but isn't a property
            if (propName.size() > 2 && propName[0] == '$' && propName[1] == '_')
                continue;

            if (Version < 2.11f && propName == "Asset")
                propName = "MeshAsset";

            if (Version < 2.13f && propName == "MetallnessFactor")
                propName = "MetalnessFactor";

            if (propName == "LocalSize")
            {
                // TODO SetLocalSize
                glm::mat4 already = { 1.f };

                if (std::optional<World::ComponentData> cd = world.find(e, Ec::Transform))
                    already = cd->cr->getData(cd->index).AsMatrix();

                World::ComponentData cd = world.add(e, Ec::Transform);
                ((TransformComponentRecord*)cd.cr)->data[cd.index] = glm::scale(already, getVector3FromJson(propIt.value()));
                continue;
            }

            if (propName == "MeshAsset")
            {
                propName = "asset";
                world.add(e, Ec::Mesh);
            }
            else if (propName == "Transparency")
            {
                propName = "opacity";
            }
            else if (propName == "Transform")
            {
                glm::mat4 already = { 1.f };

                if (std::optional<World::ComponentData> cd = world.find(e, Ec::Transform))
                    already = cd->cr->getData(cd->index).AsMatrix();

                World::ComponentData cd = world.add(e, Ec::Transform);
                cd.cr->setData(cd.index, already * getMatrixFromJson(propIt.value()));
                continue;
            }

            propName[0] = tolower(propName[0]);

            const nlohmann::json& memberValue = propIt.value();
            bool foundField = false;

            if (propName == "name")
            {
                World::ComponentData cd = world.add(e, Ec::Name);
                cd.cr->setData(cd.index, (std::string)memberValue);
            }
            else
            {
                for (Id c = Ec::start; c < Ec::count; c++)
                {
                    ComponentRecordBase* cr = world.predicates.at(c);
                    const Reflection::FieldMap& fields = cr->getFields();
                    const auto& fieldIt = fields.find(propName);

                    if (fieldIt != fields.end())
                    {
                        foundField = true;

                        if (!fieldIt->second.Read)
                        {
                            SF_WARN("'{}' is read-only!", fieldIt->first);
                            break;
                        }

                        World::ComponentData target = world.add(e, c);

                        Reflection::GenericValue assignment = castJsonToGeneric(propName, fieldIt->second.Type, memberValue);
                        if (propName == "opacity")
                            assignment = 1.0 - assignment.AsDouble();

                        fieldIt->second.Write(cr, target.index, assignment);
                        break;
                    }
                }

                if (!foundField)
                    SF_WARN("Field '{}' not found", propName);
            }

            /*
            Reflection::ValueType propType = prop ? prop->Type : Reflection::ValueType::Vector3; // Size, LocalSize
            propType = Reflection::ValueType(propType & ~Reflection::ValueType::Null);

            if (propType == Reflection::ValueType::GameObject)
            {
                objectProps[newObject->ObjectId].insert(std::pair(
                    propName,
                    memberValue.is_null() ? PHX_GAMEOBJECT_NULL_ID : (uint32_t)memberValue
                ));
            }
            */
        }
    }

    for (uint32_t itemIndex = 0; itemIndex < gameObjectsNode.size(); itemIndex++)
    {
        const nlohmann::json& item = gameObjectsNode[itemIndex];

        if (const auto& parentIt = item.find("Parent"); parentIt != item.end())
        {
            Id e = entities.at(itemIndex);
            world.add(e, pair(Ec::ChildOf, sceneIdToEntityId.at(parentIt.value())));

            if (const auto& it = std::find(roots.begin(), roots.end(), e); it != roots.end())
                roots.erase(it);
        }
    }

    return roots;
}

static Id findByName(const World& world, std::unordered_map<std::string, Id>& cached, const std::string& name)
{
    if (const auto& it = cached.find(name); it == cached.end())
    {
        Id c = 0;

        const Id namedQuery[] = { Ec::Name };
        world.query(namedQuery, [name, &cached, &c](Id e, const std::vector<World::ComponentData>& datas)
        {
            const std::string& thisName = ((NameComponentRecord*)datas[0].cr)->data[datas[0].index];

            if (thisName == name)
            {
                cached[name] = e;
                c = e;

                return false;
            }
            else
            {
                return true;
            }
        });

        return c;
    }
    else
    {
        return it->second;
    }
}

static std::expected<std::vector<Id>, std::string> loadSceneVersion3(World& world, const std::string_view& data, float version)
{
    ZoneScoped;
    nlohmann::json json;

    try
    {
        ZoneScopedN("ParseJson");
        json = nlohmann::json::parse(data);
    }
    catch (const nlohmann::json::parse_error& e)
    {
        return std::unexpected(std::format(
            "V3 - JSON parsing error: {}",
            e.what()
        ));
    }

    std::unordered_map<std::string, Id> namedCache;
    std::unordered_map<uint64_t, Id> sceneToReal;
    std::vector<Id> roots;

    const nlohmann::json& entities = json.value("entities", nlohmann::json::array());
    const nlohmann::json& components = json.value("components", nlohmann::json::array());
    const nlohmann::json& relationships = json.value("relationships", nlohmann::json::array());

    for (uint64_t i = 0; i < entities.size(); i++)
    {
        Id e = world.entity();

        sceneToReal[(uint64_t)entities[i]] = e;
        roots.push_back(e);
    }

    for (uint64_t i = 0; i < components.size(); i++)
    {
        const nlohmann::json& component = components[i];

        Id e = sceneToReal.at(component.at("entity"));
        const std::string name = component.at("name");

        if (Id c = findByName(world, namedCache, name))
        {
            World::ComponentData cd = world.add(e, c);

            if (const auto& it = component.find("value"); it != component.end())
            {
                const Reflection::GenericValue value = JsonToGeneric(it.value());
                cd.cr->setData(cd.index, value);
            }

            if (c == Ec::ChildOf)
            {
                if (const auto& it = std::find(roots.begin(), roots.end(), e); it != roots.end())
                    roots.erase(it);
            }
        }
        else
        {
            SF_WARN("Invalid component '{}'", name);
        }
    }

    for (uint64_t i = 0; i < relationships.size(); i++)
    {
        const nlohmann::json& relationship = relationships[i];

        const auto& targetIt = sceneToReal.find(relationship.at("target"));
        if (targetIt == sceneToReal.end())
            // TODO: We should not be serializing relationships that refer to entities not serialized. `e` is always part of the serialized set, though.
            continue;

        Id e = sceneToReal.at(relationship.at("entity"));
        Id target = sceneToReal.at(relationship.at("target"));
        const std::string relation = relationship.at("relation");

        if (Id c = findByName(world, namedCache, relation))
        {
            Id relationshipId = pair(c, target);
            World::ComponentData cd = world.add(e, relationshipId);

            if (const auto& it = relationship.find("value"); it != relationship.end())
            {
                const Reflection::GenericValue value = JsonToGeneric(it.value());
                cd.cr->setData(cd.index, value);
            }
        }
        else
        {
            SF_WARN("Invalid relation '{}'", relation);
        }
    }

    return roots;
}

std::expected<std::vector<Id>, std::string> SceneFormat::deserialize(
    World& world,
    const std::string_view& data
)
{
    ZoneScoped;

    float version = getVersion(data);
    size_t jsonStartLoc = data.find_first_of("{");

    if (jsonStartLoc == std::string::npos)
    {
        return std::unexpected(std::format(
            "Unable to find JSON section of file. Format version retrieved was {}",
            version
        ));
    }

    std::string_view jsonFileContents = data.substr(jsonStartLoc);

    if (version >= 1.f && version < 2.f)
        return loadSceneVersion1(world, jsonFileContents);

    else if (version >= 2.f && version < 3.f)
        return loadSceneVersion2(world, jsonFileContents, version);

    else if (version >= 3.f && version < 4.f)
        return loadSceneVersion3(world, jsonFileContents, version);

    else
    {
        return std::unexpected(std::format(
            "Format version '{}' not recognized",
            version
        ));
    }
}

static nlohmann::json castGenericToJson(const Reflection::GenericValue& value)
{
    switch (value.Type)
    {
    case Reflection::ValueType::Boolean:
        return value.AsBoolean();

    case Reflection::ValueType::Integer:
        return value.AsInteger();

    case Reflection::ValueType::Double:
        return value.AsDouble();

    case Reflection::ValueType::String:
        return value.AsStringView();

    case Reflection::ValueType::Color:
    {
        Color col = value.as.color;
        nlohmann::json color = nlohmann::json::object();
        color["type"] = "Color";
        color["value"] = { col.R, col.G, col.B };

        return color;
    }

    case Reflection::ValueType::Vector2:
    {
        glm::vec2 vec = value.as.vector2;
        nlohmann::json vector2 = nlohmann::json::object();
        vector2["type"] = "Vector2";
        vector2["value"] = { vec.x, vec.y };

        return vector2;
    }

    case Reflection::ValueType::Vector3:
    {
        glm::vec3 vec = value.as.vector3;
        nlohmann::json vector3 = nlohmann::json::object();
        vector3["type"] = "Vector3";
        vector3["value"] = { vec.x, vec.y, vec.z };

        return vector3;
    }

    case Reflection::ValueType::Matrix:
    {
        const glm::mat4& mat = value.AsMatrix();
        nlohmann::json matrix = nlohmann::json::object();
        nlohmann::json matrixValue = nlohmann::json::array();
        matrix["type"] = "Matrix";

        for (int col = 0; col < 4; col++)
        {
            matrixValue[col] = nlohmann::json::array();

            for (int row = 0; row < 4; row++)
                matrixValue[col][row] = mat[col][row];
        }

        matrix["value"] = matrixValue;
        return matrix;
    }

    case Reflection::ValueType::Array:
    {
        const std::span<Reflection::GenericValue>& gvArray = value.AsArray();
        nlohmann::json array = nlohmann::json::array();

        for (size_t i = 0; i < gvArray.size(); i++)
            array[i] = castGenericToJson(gvArray[i]);

        return array;
    }

    case Reflection::ValueType::Map:
    {
        nlohmann::json map = nlohmann::json::object();
        // TODO: We can technically support non-string keys, if we serialize it as an array of key-value pairs instead.
        nlohmann::json mapValue = nlohmann::json::object();
        map["type"] = "Map";

        bool allStringKeys = true;
        Reflection::GenericValue firstNonStringKey;

        value.ForEachMapPair([&allStringKeys, &firstNonStringKey](const Reflection::GenericValue& k, const Reflection::GenericValue&)
        {
            if (k.Type == Reflection::ValueType::String)
            {
                return true;
            }
            else
            {
                allStringKeys = false;
                firstNonStringKey = k;
                return false;
            }
        });

        if (!allStringKeys)
        {
            Log.ErrorF("Cannot serialize non-string key '{}'", firstNonStringKey.ToString());
            return map;
        }

        value.ForEachMapPair([&mapValue](const Reflection::GenericValue& k, const Reflection::GenericValue& v)
        {
            mapValue[k.AsString()] = castGenericToJson(v);
            return true;
        });

        map["value"] = mapValue;
        return map;
    }

    case Reflection::ValueType::Null:
        return nlohmann::json();

    [[unlikely]] default:
    {
        assert(false);
        Log.ErrorF(
            "Cannot serialize type '{}'",
            Reflection::TypeAsString(value.Type)
        );

        return nlohmann::json();
    }
    }
}

struct Serializer
{
    void SerializeObject(GameObject* Object, bool IsRootNode = false);
    uint32_t IdCounter = 0;
    std::unordered_map<uint32_t, uint32_t> RealIdToSceneId;
    std::unordered_map<uint32_t, std::vector<std::pair<uint32_t, std::string_view>>> PendingIdReplacement;
    nlohmann::json Items;
};

void Serializer::SerializeObject(GameObject* Object, bool IsRootNode)
{
    ZoneScoped;

    nlohmann::json item = nlohmann::json::object();
    item["$_components"] = nlohmann::json::array();
    item["$_objectId"] = IdCounter;
    RealIdToSceneId[Object->ObjectId] = IdCounter;

    if (const auto& it = PendingIdReplacement.find(Object->ObjectId); it != PendingIdReplacement.end())
    {
        for (const auto& [ index, prop ] : it->second)
            Items[index][prop] = IdCounter;
    }

    IdCounter++;

    for (const ReflectorRef& handle : Object->Components)
        item["$_components"].push_back(s_EntityComponentNames[(size_t)handle.Type]);

    for (const auto& [ propName, prop ] : Object->GetProperties())
    {
        if (!prop->Serializes)
            continue;

        if (!prop->Set)
            continue;

        // !! IMPORTANT !!
        // The `Parent` key *should not* be set for Root Nodes as their parent
        // *is not part of the scene!*
        // 04/09/2024
        if (IsRootNode && propName == "Parent")
            continue;

        Reflection::GenericValue value = Object->GetPropertyValue(propName);

        if (Object->GetDefaultPropertyValue(propName) == value)
            continue; // don't serialize properties that haven't changed

        nlohmann::json ser;

        if (value.Type == Reflection::ValueType::GameObject)
        {
            GameObject* target = GameObjectManager::Get()->FromGenericValue(value);

            if (target && !target->IsDestructionPending)
            {
                const auto& it = RealIdToSceneId.find(target->ObjectId);
                if (it != RealIdToSceneId.end())
                    ser = it->second;
                else
                {
                    ser = PHX_GAMEOBJECT_NULL_ID;
                    std::vector<std::pair<uint32_t, std::string_view>>& replacements = PendingIdReplacement[target->ObjectId];
                    replacements.push_back(std::pair((uint32_t)Items.size(), propName));
                }
            }
            else
                ser = PHX_GAMEOBJECT_NULL_ID;
        }
        else
        {
            ser = castGenericToJson(value);
        }

        item[propName] = ser;
    }

    if (Object->Tags.size() > 0)
    {
        item["$_tags"] = nlohmann::json::array();
        for (uint16_t tagId : Object->Tags)
            item["$_tags"].push_back(GameObjectManager::Get()->Collections[tagId].Name);
    }

    Items.push_back(item);
}

void serializeEntity(const World& world, Id e, nlohmann::json& entities, nlohmann::json& components, nlohmann::json& relationships, bool isRoot)
{
    entities.push_back(e);

    for (const auto& [ c, cr ] : world.predicates)
    {
        if (std::optional<uint64_t> index = cr->findIndex(e))
        {
            Reflection::GenericValue value = cr->serialize(*index);

            if (isPair(c))
            {
                if (pairFirst(c) != Ec::Wildcard && pairSecond(c) != Ec::Wildcard)
                {
                    if (std::optional<World::ComponentData> ncd = world.find(pairFirst(c), Ec::Name))
                    {
                        relationships.push_back({
                            { "entity", e },
                            { "target", pairSecond(c) },
                            { "relation", ncd->cr->getData(ncd->index).AsString() },
                            { "value", castGenericToJson(value) },
                        });
                    }
                }
            }
            else
            {
                if (std::optional<World::ComponentData> ncd = world.find(c, Ec::Name))
                {
                    components.push_back({
                        { "entity", e },
                        { "name", ncd->cr->getData(ncd->index).AsString() },
                        { "value", castGenericToJson(value) },
                    });
                }
            }
        }
    }

    std::vector<Id> childOfQuery = { pair(Ec::ChildOf, e) };
    world.query(childOfQuery, [&](Id child, const std::vector<World::ComponentData>&)
    {
        serializeEntity(world, child, entities, components, relationships, false);
        return true;
    });
}

std::string SceneFormat::serialize(const World& world, const std::vector<Id>& entities, const std::string_view& name)
{
    ZoneScoped;

    nlohmann::json json;
    json["SceneName"] = name;

    nlohmann::json jsonEntities = nlohmann::json::array();
    nlohmann::json jsonComponents = nlohmann::json::array();
    nlohmann::json jsonRelationships = nlohmann::json::array();

    for (Id e : entities)
        serializeEntity(world, e, jsonEntities, jsonComponents, jsonRelationships, true);

    json["entities"] = jsonEntities;
    json["components"] = jsonComponents;
    json["relationships"] = jsonRelationships;

    std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
    std::chrono::year_month_day ymd = std::chrono::floor<std::chrono::days>(now);

    std::string dateStr = std::to_string((uint32_t)ymd.day()) + "-"
                            + std::to_string((uint32_t)ymd.month()) + "-"
                            + std::to_string((int32_t)ymd.year());

    std::string data = std::format(
        "PHOENIXF\n"
        "#Version 3.00\n"
        "#Asset Scene\n"
        "#Date {}\n"
        "#SceneName {}\n"
        "\n"
        "{}",
        dateStr, name, json.dump(2)
    );

    return data;
}

#if 0
std::string SceneFormat::Serialize(std::vector<GameObject*> Objects, const std::string& SceneName)
{
    ZoneScoped;

    nlohmann::json json;
    json["SceneName"] = SceneName;

    Serializer serializer;

    for (GameObject* rootObject : Objects)
    {
        serializer.SerializeObject(rootObject, /* IsRootNode = */ true);

        rootObject->ForEachDescendant([&serializer](const ObjectHandle& desc)
        {
            if (desc->Serializes)
                serializer.SerializeObject(desc.Dereference());
            return true;
        });
    }

    json["GameObjects"] = serializer.Items;

    std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
    std::chrono::year_month_day ymd = std::chrono::floor<std::chrono::days>(now);


    std::string dateStr = std::to_string((uint32_t)ymd.day()) + "-"
                            + std::to_string((uint32_t)ymd.month()) + "-"
                            + std::to_string((int32_t)ymd.year());

    std::string contents = std::string("PHOENIXF\n")
                            + "#Version 2.17\n"
                            + "#Asset Scene\n"
                            + "#Date " + dateStr + "\n"
                            + "#SceneName " + SceneName + "\n"
                            + "\n"
                            + json.dump(2);

    return contents;
}
#endif
