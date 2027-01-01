// Ecs.hpp, 15/10/2026
#pragma once

#include <unordered_map>
#include <functional>
#include <optional>
#include <cstdint>
#include <cassert>
#include <vector>
#include <span>

#include "Reflection.hpp"
#include "StringHash.hpp"

#define ECS_FIELD_READ(CR, field) Reflection::FieldReader([](const ComponentRecordBase* cr, uint64_t index) -> Reflection::GenericValue \
{ \
    CR* record = (CR*)cr; \
    return record->data[index].field; \
})

#define ECS_FIELD_WRITE(CR, field, type) Reflection::FieldWriter([](ComponentRecordBase* cr, uint64_t index, const Reflection::GenericValue& value) \
{ \
    CR* record = (CR*)cr; \
    record->data[index].field = value.As##type(); \
})

#define ECS_FIELD(CR, field, type) Reflection::FieldDescriptor{ .Read = ECS_FIELD_READ(CR, field), .Write = ECS_FIELD_WRITE(CR, field, type), .Type = Reflection::ValueType::type }

// See JECS.

using Id = uint64_t;

constexpr uint64_t EcsEntityMask = 1ull << 24;
constexpr uint64_t EcsPairOffset = 1ull << 48;

Id pair(Id predicate, Id object);
Id pairFirst(Id pair);
Id pairSecond(Id pair);
bool isPair(Id c);

enum class RecordKind : uint8_t
{
    Normal,
    Luau,
    Tag,
};

struct ComponentRecordBase
{
    virtual ~ComponentRecordBase() = default;

    std::optional<uint64_t> findIndex(Id e) const;

    virtual void insertData() = 0;

    Id insert(Id e);
    void remove(Id e);

    virtual Reflection::GenericValue getData(uint64_t index);
    // Makes a copy of the data that is valid for at least the current session.
    Reflection::GenericValue stow(uint64_t index);
    // Makes a copy of the data that can be serialized and deserialized across sessions.
    Reflection::GenericValue serialize(uint64_t index);
    virtual void setData(uint64_t index, const Reflection::GenericValue& value);

    virtual const Reflection::FieldMap& getFields() const;

    std::unordered_map<Id, Id> sparse;
    std::vector<Id> dense;
    RecordKind kind = RecordKind::Normal;
};

template <typename T>
struct ComponentRecord : public ComponentRecordBase
{
    void insertData() override
    {
        data.emplace_back();
    }

    std::vector<T> data;
};

struct TagComponentRecord : ComponentRecordBase
{
    TagComponentRecord();

    void insertData() override;

    Reflection::GenericValue getData(uint64_t index) override;
    void setData(uint64_t index, const Reflection::GenericValue& value) override;
};

struct LuauComponentRecord : ComponentRecordBase
{
    LuauComponentRecord(lua_State* owner);

    void insertData() override
    {
        data.push_back(0); // `LUA_REFNIL`.
    }

    Reflection::GenericValue getData(uint64_t index) override;
    void setData(uint64_t index, const Reflection::GenericValue& value) override;

    lua_State* owner = nullptr;
    std::vector<int> data;
};

struct World
{
    void initialize(lua_State* owner);
    void shutdown();

    Id entity();
    Id component(ComponentRecordBase* cr);

    void deleteEntity(Id e);

    struct ComponentData
    {
        ComponentRecordBase* cr = nullptr;
        uint64_t index = UINT64_MAX;
    };

    ComponentData add(Id e, Id c);
    void remove(Id e, Id c);

    std::optional<ComponentData> find(Id e, Id c) const;
    std::optional<Id> targetOf(Id e, Id relation, uint64_t index = 0) const;
    std::optional<Id> sourceOf(Id relationship, uint64_t index = 0) const;
    std::optional<Id> parentOf(Id e) const;
    std::optional<Id> childOf(Id e, uint64_t index = 0) const;
    bool isEnabled(Id e) const;

    // Non-const because it may modify `cachedLookups`.
    std::optional<Id> lookup(const std::string_view& path, std::optional<Id> in);
    bool query(
        const std::span<const Id>& predicates,
        const std::function<bool(Id, const std::vector<ComponentData>&)>& keepGoing,
        Id start = 0
    ) const;

    World clone() const;

    std::unordered_map<Id, ComponentRecordBase*> predicates;
    std::unordered_map<std::string, Id, StringHash, std::equal_to<>> cachedLookups;
    uint64_t entityCount = 0;
    lua_State* owner = nullptr;

    Id camera = 0;
    int32_t refCount = 0;
};
