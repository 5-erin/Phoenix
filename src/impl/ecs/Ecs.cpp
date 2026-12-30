// Ecs.cpp, 17/10/2026
#include <format>
#include <lua.h>
#include <tracy/Tracy.hpp>

#include "ecs/Ecs.hpp"
#include "ecs/BuiltinComponents.hpp"
#include "ecs/Transform.hpp"
#include "ecs/Camera.hpp"
#include "ecs/Mesh.hpp"
#include "ecs/Name.hpp"
#include "ecs/Light.hpp"
#include "ecs/Sound.hpp"
#include "ecs/RigidBody.hpp"
#include "script/ScriptEngine.hpp"
#include "Log.hpp"

Id pair(Id relation, Id target)
{
    relation %= EcsEntityMask;
    target %= EcsEntityMask;

    return target + (relation * EcsEntityMask) + EcsPairOffset;
}

Id pairFirst(Id pair)
{
    assert(isPair(pair));
    return (pair - EcsPairOffset) / EcsEntityMask;
}

Id pairSecond(Id pair)
{
    assert(isPair(pair));
    return (pair - EcsPairOffset) % EcsEntityMask;
}

bool isPair(Id id)
{
    return id > EcsPairOffset;
}

std::optional<uint64_t> ComponentRecordBase::findIndex(Id e) const
{
    if (const auto& it = sparse.find(e); it != sparse.end())
    {
        if (dense[it->second] == e)
            return it->second;
    }

    return std::nullopt;
}

Id ComponentRecordBase::insert(Id e)
{
    if (std::optional<Id> c = findIndex(e))
        return c.value();

    uint64_t c = dense.size();
    dense.push_back(e);
    sparse.insert({ e, c });
    insertData();

    return c;
}

void ComponentRecordBase::remove(Id e)
{
    sparse.erase(e);
}

const Reflection::FieldMap& ComponentRecordBase::getFields() const
{
    static const Reflection::FieldMap fields = {};
    return fields;
}

Reflection::GenericValue ComponentRecordBase::getData(uint64_t index)
{
    Reflection::GenericValue cell;
    cell.as.component = { .cr = this, .index = index };
    cell.Type = Reflection::ValueType::Component;

    return cell;
}

Reflection::GenericValue ComponentRecordBase::stow(uint64_t index)
{
    Reflection::GenericValue data = getData(index);

    if (data.Type == Reflection::ValueType::Component)
    {
        const Reflection::FieldMap& fields = getFields();
        assert(fields.size() > 0);

        std::vector<Reflection::GenericValue> kv;
        kv.reserve(fields.size() * 2);

        for (const auto& [ field, descriptor ] : fields)
        {
            kv.emplace_back(field);
            kv.push_back(descriptor.Read(this, index));
        }

        Reflection::GenericValue gv = kv;
        gv.Type = Reflection::ValueType::Map;
        return gv;
    }
    else if (data.Type == Reflection::ValueType::LuauRef)
    {
        // Not great, not terrible.
        const auto& luauRef = data.as.luauRef;
        lua_getref(luauRef.L, luauRef.ref);

        int newRef = luauRef.ref;

        if (lua_type(luauRef.L, -1) == LUA_TTABLE)
        {
            lua_clonetable(luauRef.L, -1);
            newRef = lua_ref(luauRef.L, -1);
            lua_pop(luauRef.L, 1);
        }

        lua_pop(luauRef.L, 1);

        data.as.luauRef.ref = newRef;
        return data;
    }
    else
    {
        return data;
    }
}

Reflection::GenericValue ComponentRecordBase::serialize(uint64_t index)
{
    Reflection::GenericValue data = stow(index);

    if (data.Type == Reflection::ValueType::LuauRef)
    {
        lua_getref(data.as.luauRef.L, data.as.luauRef.ref);

        Reflection::GenericValue inner = ScriptEngine::ToGeneric(data.as.luauRef.L, -1);
        lua_pop(data.as.luauRef.L, 1);

        return inner;
    }
    else
    {
        return data;
    }
}

void ComponentRecordBase::setData(uint64_t index, const Reflection::GenericValue& value)
{
    const Reflection::FieldMap& fields = getFields();
    assert(fields.size() > 0);

    value.ForEachMapPair([&](const Reflection::GenericValue& k, const Reflection::GenericValue& v)
    {
        const std::string_view field = k.AsStringView();

        if (const auto& it = fields.find(field); it != fields.end())
        {
            if (it->second.Write)
                it->second.Write(this, index, v);
        }
        else
            throw std::runtime_error(std::format("Invalid field '{}'", field));
    });
}

LuauComponentRecord::LuauComponentRecord(lua_State* owner)
    : owner(owner)
{
    kind = RecordKind::Luau;
}

Reflection::GenericValue LuauComponentRecord::getData(uint64_t index)
{
    Reflection::GenericValue gv;
    gv.as.luauRef = { .L = owner, .ref = data[index] };
    gv.Type = Reflection::ValueType::LuauRef;

    return gv;
}

void LuauComponentRecord::setData(uint64_t index, const Reflection::GenericValue& value)
{
    int prev = data[index];

    ScriptEngine::PushGenericValue(owner, value);
    data[index] = lua_ref(owner, -1);

    lua_unref(owner, prev);
}

TagComponentRecord::TagComponentRecord()
{
    kind = RecordKind::Tag;
}

void TagComponentRecord::insertData()
{
}

Reflection::GenericValue TagComponentRecord::getData(uint64_t index)
{
    return Reflection::GenericValue::Null();
}

void TagComponentRecord::setData(uint64_t index, const Reflection::GenericValue& value)
{
    if (!value.IsNull())
        throw std::runtime_error("In ':set': Tags cannot contain any data");
}

void World::initialize(lua_State* owner)
{
    assert(predicates.size() == 0 && "World::initialize called multiple times!");
    this->owner = owner;

    NameComponentRecord* ncr = new NameComponentRecord();

    Id wildcard = component(new TagComponentRecord);
    Id exclusive = component(new TagComponentRecord);
    Id childOf = component(new TagComponentRecord);
    Id name = component(ncr);
    Id transform = component(new TransformComponentRecord);
    Id camera = component(new CameraComponentRecord);
    Id mesh = component(new MeshComponentRecord);
    Id pointLight = component(new PointLightComponentRecord);
    Id spotLight = component(new SpotLightComponentRecord);
    Id directionalLight = component(new DirectionalLightComponentRecord);
    Id rigidBody = component(new RigidBodyComponentRecord);
    Id sound = component(new SoundComponentRecord);
    Id disabled = component(new TagComponentRecord);
    assert(predicates.size() == Ec::count);

    add(childOf, exclusive);

    for (Id c = Ec::start; c <= Ec::count; c++)
    {
        ComponentData cName = add(c, name);
        ncr->data[cName.index] = EcNames[c];
    }

    assert(wildcard == Ec::Wildcard);
    assert(exclusive == Ec::Exclusive);
    assert(childOf == Ec::ChildOf);
    assert(name == Ec::Name);
    assert(transform == Ec::Transform);
    assert(camera == Ec::Camera);
    assert(mesh == Ec::Mesh);
    assert(pointLight == Ec::PointLight);
    assert(spotLight == Ec::SpotLight);
    assert(directionalLight == Ec::DirectionalLight);
    assert(rigidBody == Ec::RigidBody);
    assert(sound == Ec::Sound);
    assert(disabled == Ec::Disabled);

    (void)wildcard;
    (void)exclusive;
    (void)childOf;
    (void)name;
    (void)transform;
    (void)camera;
    (void)mesh;
    (void)pointLight;
    (void)spotLight;
    (void)directionalLight;
    (void)rigidBody;
    (void)sound;
    (void)disabled;

    camera = entity();
    add(camera, Ec::Camera);
    add(camera, Ec::Transform);
    ncr->data[add(camera, Ec::Name).index] = "camera";
}

void World::shutdown()
{
    for (auto [ c, cr ] : predicates)
        delete cr;

    predicates.clear();
    entityCount = 0;
}

Id World::entity()
{
    return component(new TagComponentRecord);
}

Id World::component(ComponentRecordBase* cr)
{
    Id c = ++entityCount;
    predicates.insert({ c, cr });

    return c;
}

static void removeTargets(World& world, Id e, Id relation)
{
    for (const auto& [ id, cr ] : world.predicates)
    {
        if (!isPair(id) || pairFirst(id) != relation)
            continue;

        Id target = pairSecond(id);
        if (target == Ec::Wildcard)
            continue;

        if (cr->findIndex(e))
            world.remove(e, id);
    }
}

static World::ComponentData addPair(World& world, Id e, Id pair)
{
    LuauComponentRecord* cr = nullptr;

    if (const auto& old = world.predicates.find(pair); old != world.predicates.end())
    {
        cr = (LuauComponentRecord*)old->second;
    }
    else
    {
        cr = new LuauComponentRecord(world.owner);
        world.predicates[pair] = cr;
    }

    return { .cr = cr, .index = cr->insert(e) };
}

World::ComponentData World::add(Id e, Id c)
{
    if (isPair(c))
    {
        Id relation = pairFirst(c);
        Id target = pairSecond(c);

        if (find(relation, Ec::Exclusive))
            removeTargets(*this, e, relation);

        addPair(*this, e, pair(relation, Ec::Wildcard));
        addPair(*this, e, pair(Ec::Wildcard, target));

        return addPair(*this, e, c);
    }
    else
    {
        ComponentRecordBase* cr = predicates.at(c);
        return { .cr = cr, .index = cr->insert(e) };
    }
}

static void removeSingle(World& world, Id e, Id c)
{
    if (const auto& it = world.predicates.find(c); it != world.predicates.end())
        it->second->remove(e);
}

void World::remove(Id e, Id c)
{
    removeSingle(*this, e, c);

    if (isPair(c))
    {
        removeSingle(*this, e, pair(pairFirst(c), Ec::Wildcard));
        removeSingle(*this, e, pair(Ec::Wildcard, pairSecond(c)));
    }
}

std::optional<World::ComponentData> World::find(Id e, Id c) const
{
    if (const auto& it = predicates.find(c); it != predicates.end())
    {
        if (std::optional<uint64_t> index = it->second->findIndex(e))
            return ComponentData{ .cr = it->second, .index = index.value() };
    }

    return std::nullopt;
}

std::optional<Id> World::targetOf(Id e, Id relation, uint64_t index) const
{
    uint64_t count = 0;

    for (const auto& [ id, cr ] : predicates)
    {
        if (!isPair(id) || pairFirst(id) != relation)
            continue;

        Id target = pairSecond(id);
        if (target == Ec::Wildcard)
            continue;

        if (cr->findIndex(e))
        {
            if (count == index)
                return target;
            count++;
        }
    }

    return std::nullopt;
}

std::optional<Id> World::sourceOf(Id relationship, uint64_t index) const
{
    const auto& it = predicates.find(relationship);

    if (it != predicates.end() && !it->second->sparse.empty())
    {
        uint64_t count = 0;

        for (Id source : it->second->dense)
        {
            if (it->second->findIndex(source))
            {
                if (count == index)
                    return source;
                count++;
            }
        }
    }

    return std::nullopt;
}

std::optional<Id> World::parentOf(Id e) const
{
    return targetOf(e, Ec::ChildOf);
}

std::optional<Id> World::childOf(Id e, uint64_t index) const
{
    return sourceOf(pair(Ec::ChildOf, e), index);
}

bool World::isEnabled(Id e) const
{
    if (find(e, Ec::Disabled))
        return false;
    if (std::optional<Id> parent = parentOf(e))
        return isEnabled(*parent);
    return true;
}

static std::string_view nameOf(World& world, Id e)
{
    if (std::optional<World::ComponentData> cd = world.find(e, Ec::Name))
    {
        return ((NameComponentRecord*)cd->cr)->data[cd->index];
    }
    else
    {
        return "";
    }
}

std::optional<Id> World::lookup(const std::string_view& path, std::optional<Id> in)
{
    if (path.size() == 0)
        return std::nullopt;

    if (path[0] == '.')
        throw std::runtime_error("Invalid path in `:lookup`: Cannot begin with '.'");

    if (path[path.size() - 1] == '.')
        throw std::runtime_error("Invalid path in `:lookup`: Cannot end in '.'");

    if (in)
    {
        std::string fullPath = std::string(path);
        Id parent = *in;

        while (parent)
        {
            fullPath = std::string(nameOf(*this, parent)) + fullPath;
            parent = parentOf(parent).value_or(0);
        }

        return lookup(fullPath, std::nullopt);
    }
    else
    {
        std::optional<Id> at;
        size_t pos = 0;

        while (pos < path.size())
        {
            std::string_view ent;

            if (size_t nextDot = path.find('.', pos); nextDot == std::string::npos)
            {
                ent = std::string_view(path.begin() + pos, path.end());
                pos = path.size();
            }
            else
            {
                ent = std::string_view(path.begin() + pos, nextDot - 1);
                pos = nextDot + 1;
            }

            if (at)
            {
                const Id childQuery[] = { pair(Ec::ChildOf, *at), Ec::Name };
                at = std::nullopt;

                query(childQuery, [ent, &at](Id e, const std::vector<ComponentData>& datas)
                {
                    const std::string_view name = ((NameComponentRecord*)datas[1].cr)->data[datas[1].index];

                    if (name == ent)
                    {
                        at = e;
                        return false;
                    }
                    else
                    {
                        return true;
                    }
                });
            }
            else
            {
                const Id rootQuery[] = { Ec::Name };

                query(rootQuery, [this, ent, &at](Id e, const std::vector<ComponentData>& datas)
                {
                    if (find(e, pair(Ec::ChildOf, Ec::Wildcard)))
                        return true;

                    const std::string_view name = ((NameComponentRecord*)datas[0].cr)->data[datas[0].index];

                    if (name == ent)
                    {
                        at = e;
                        return false;
                    }
                    else
                    {
                        return true;
                    }
                });
            }
        }

        return at;
    }
}

bool World::query(const std::span<const Id>& queryPredicates, const std::function<bool(Id, const std::vector<ComponentData>&)>& keepGoing, Id start) const
{
    ZoneScoped;

    std::vector<ComponentRecordBase*> crs;
    crs.reserve(queryPredicates.size());

    for (Id pred : queryPredicates)
    {
        const auto& it = predicates.find(pred);
        if (it == predicates.end())
        {
            assert(isPair(pred));
            return true;
        }

        crs.push_back(it->second);
    }

    std::vector<ComponentData> datas(queryPredicates.size());
    Id e = start == 0 ? 1 : start;

    for (; e <= entityCount; e++)
    {
        bool hasAll = true;

        for (size_t cri = 0; cri < crs.size(); cri++)
        {
            ComponentRecordBase* cr = crs[cri];

            if (std::optional<Id> c = cr->findIndex(e))
            {
                datas[cri] = ComponentData{ .cr = cr, .index = c.value() };
            }
            else
            {
                hasAll = false;
                break;
            }
        }

        if (hasAll && !keepGoing(e, datas))
            break;
    }

    return e > entityCount;
}

World World::clone() const
{
    World then;
    then.initialize(owner);

    for (auto [ c, cr ] : predicates)
    {
        // TODO: Maybe built-in components can live separately?
        if (then.predicates.find(c) == then.predicates.end())
        {
            if (cr->kind == RecordKind::Luau)
            {
                LuauComponentRecord* lcr = new LuauComponentRecord(owner);
                then.predicates[c] = lcr;
                then.entityCount++;
            }
            else
            {
                assert(cr->kind == RecordKind::Tag);

                TagComponentRecord* tcr = new TagComponentRecord;
                then.predicates[c] = tcr;
                then.entityCount++;
            }
        }
    }

    for (Id e = 1; e <= entityCount; e++)
    {
        for (auto [ c, cr ] : predicates)
        {
            if (std::optional<uint64_t> index = cr->findIndex(e))
            {
                World::ComponentData cd = then.add(e, c);
                cd.cr->setData(cd.index, cr->stow(index.value())); // TODO: Indexes ending up different?
            }
        }
    }

    // TODO.
    // assert(then.predicates.size() == predicates.size());
    // assert(then.entityCount == entityCount);
    then.entityCount = entityCount;
    return then;
}
