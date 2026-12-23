// C++ interop transmission channel

#define GLM_ENABLE_EXPERIMENTAL

#include <glm/gtx/euler_angles.hpp>
#include <lua.h>

#include "Reflection.hpp"
#include "datatype/GameObject.hpp"
#include "Memory.hpp"
#include "Utilities.hpp"

static_assert(REFLECTION_GV_SSO > 12);

static void fromString(Reflection::GenericValue& G, const char* Data)
{
    G.Type = Reflection::ValueType::String;

    if (G.Size + 1 > REFLECTION_GV_SSO)
    {
        G.as.string = (char*)Memory::Alloc(G.Size + 1, Memory::Category::Reflection);

        if (!G.as.string)
            RAISE_RT("Failed to allocate {} bytes for string in fromString", G.Size);

        memcpy(G.as.string, Data, G.Size);
        G.as.string[G.Size] = 0;
    }
    else
    {
        // store it directly
        memcpy(G.as.shortString, Data, G.Size);
        G.as.shortString[G.Size] = 0;
    }
}

Reflection::GenericValue::GenericValue(const std::string_view& str)
    : Type(ValueType::String)
{
    assert(str.size() <= UINT32_MAX);

    this->Size = (uint32_t)str.size();
    fromString(*this, str.data());
}

Reflection::GenericValue::GenericValue(const std::string& str)
    : Type(ValueType::String)
{
    assert(str.size() <= UINT32_MAX);

    this->Size = (uint32_t)str.size();
    fromString(*this, str.data());
}

Reflection::GenericValue::GenericValue(const char* data)
    : Type(ValueType::String)
{
    assert(strlen(data) <= UINT32_MAX);

    this->Size = (uint32_t)strlen(data);
    fromString(*this, data);
}

Reflection::GenericValue::GenericValue(bool b)
    : as({ .boolean = b }), Type(ValueType::Boolean)
{
}

Reflection::GenericValue::GenericValue(double d)
    : as({ .float64 = d }), Type(ValueType::Double)
{
}

Reflection::GenericValue::GenericValue(int64_t i)
    : as({ .integer = i }), Type(ValueType::Integer)
{
}

Reflection::GenericValue::GenericValue(uint32_t i)
    : as({ .integer = i }), Type(ValueType::Integer)
{
}

Reflection::GenericValue::GenericValue(int i)
    : as({ .integer = i }), Type(ValueType::Integer)
{
}

Reflection::GenericValue::GenericValue(const Color& c)
    : as({ .color = c }), Type(ValueType::Color)
{
}

Reflection::GenericValue::GenericValue(glm::vec2 v)
    : as({ .vector2 = v }), Type(Reflection::ValueType::Vector2)
{
}

Reflection::GenericValue::GenericValue(const glm::vec3& v)
    : as({ .vector3 = v }), Type(Reflection::ValueType::Vector3)
{
}

Reflection::GenericValue::GenericValue(const glm::mat4& m)
    : as({ .matrix = m }), Type(ValueType::Matrix)
{
}

static void fromArray(Reflection::GenericValue& G, const std::span<const Reflection::GenericValue>& Array)
{
    size_t allocSize = Array.size() * sizeof(Reflection::GenericValue);
    if (allocSize == 0)
    {
        G.as.array = nullptr;
        return;
    }

    assert(allocSize <= (size_t)UINT32_MAX);
    G.as.array = (Reflection::GenericValue*)Memory::Alloc(allocSize, Memory::Category::Reflection);

    if (!G.as.array)
        RAISE_RT("Failed to allocate {} bytes in fromArray (length {}, GV Size {})", allocSize, Array.size(), sizeof(G));

    for (size_t i = 0; i < Array.size(); i++)
        // placement-new to avoid 1 excess layer of indirection
        new (&G.as.array[i]) Reflection::GenericValue(Array[i]);

    assert(Array.size() <= UINT32_MAX);
    G.Size = (uint32_t)Array.size();
}

Reflection::GenericValue::GenericValue(const std::span<GenericValue>& array)
    : Type(ValueType::Array)
{
    fromArray(*this, array);
}

Reflection::GenericValue::GenericValue(const std::vector<GenericValue>& array)
    : Type(ValueType::Array)
{
    fromArray(*this, std::span(array));
}

Reflection::GenericValue::GenericValue(const std::unordered_map<GenericValue, GenericValue>& map)
    : Type(ValueType::Map)
{
    std::vector<GenericValue> arr;
    arr.reserve(map.size() * 2);

    for (auto& it : map)
    {
        arr.push_back(it.first);
        arr.push_back(it.second);
    }

    fromArray(*this, arr);
}

Reflection::GenericValue::GenericValue(const InputEvent& ie)
    : as({ .input = ie }), Type(ValueType::InputEvent)
{
}

Reflection::GenericValue::GenericValue(const ObjectRef& Object)
{
    const GenericValue& gv = Object->ToGenericValue();
    *this = gv;
}

Reflection::GenericValue Reflection::GenericValue::Null()
{
    return {};
}

Reflection::GenericValue Reflection::GenericValue::MapPairs(const std::span<const Pair>& Pairs)
{
    assert(Pairs.size() * 2 <= (size_t)UINT32_MAX);
    uint32_t numElems = (uint32_t)Pairs.size() * 2;

    Reflection::GenericValue gv = {};
    gv.Type = ValueType::Map;
    gv.Size = numElems;

    size_t allocSize = numElems * sizeof(GenericValue);
    if (allocSize == 0)
        return gv;

    assert(allocSize <= UINT32_MAX);
    gv.as.array = (GenericValue*)Memory::Alloc((uint32_t)allocSize, Memory::Category::Reflection);

    if (!gv.as.array)
        RAISE_RT("Failed to allocate {} bytes in MapPairs (length {}, GV Size {})", allocSize, Pairs.size(), sizeof(GenericValue));

    uint32_t i = 0;
    for (const auto& [ first, second ] : Pairs)
    {
        new (&gv.as.array[i]) Reflection::GenericValue(first);
        new (&gv.as.array[i + 1]) Reflection::GenericValue(second);
        i += 2;
    }

    assert(Pairs.size() * 2 <= UINT32_MAX);
    return gv;
}

void Reflection::GenericValue::CopyInto(GenericValue& Target, const GenericValue& Source)
{
    Target.Type = Source.Type;
    Target.Size = Source.Size;

    switch (Source.Type)
    {
    case ValueType::Null:
        return;
    case ValueType::String: case ValueType::Buffer:
    {
        std::string_view str = std::string_view(Source.Size < REFLECTION_GV_SSO ? Source.as.shortString : Source.as.shortString, Source.Size);
        // copies bytes based on .Size!!
        fromString(Target, str.data());

        if (Source.Type == ValueType::Buffer)
            Target.Type = Reflection::ValueType::Buffer;

        break;
    }
    case ValueType::Array:
    {
        fromArray(Target, Source.AsArray());
        break;
    }
    case ValueType::Map:
    {
        fromArray(Target, std::span(Source.as.array, Source.Size));
        break;
    }

    case ValueType::GameObject:
    {
        Target.as.integer = Source.as.integer;
        if (Target.as.integer != PHX_GAMEOBJECT_NULL_ID)
        {
            GameObject* object = GameObjectManager::Get()->FromGenericValue(Target);
            object->IncrementHardRefs();
        }

        break;
    }
    case ValueType::LuauRef:
    {
        lua_getref(Source.as.luauRef.L, Source.as.luauRef.ref);

        int newRef = lua_ref(Source.as.luauRef.L, -1);
        lua_pop(Source.as.luauRef.L, 1);

        Target.as.luauRef = { .L = Source.as.luauRef.L, .ref = newRef };
        break;
    }
    case ValueType::Function:
    {
        Target = "[function]";
        break;
    }
    default:
        Target.as = Source.as;
    }

    assert((Target.Type == Source.Type && Target.Size == Source.Size) || Source.Type == ValueType::Function);
}

Reflection::GenericValue::GenericValue(GenericValue&& Other)
{
    if (this == &Other)
        return;

    Reset();
    this->Type = Other.Type;
    this->as = Other.as;
    this->Size = Other.Size;

    Other.Type = ValueType::Null;
    Other.as = {};
    Other.Size = 0;
}

Reflection::GenericValue::GenericValue(const GenericValue& Other)
{
    CopyInto(*this, Other);
}

std::string Reflection::GenericValue::ToString() const
{
    switch (this->Type)
    {
    case ValueType::Null:
        return "Null";

    case ValueType::Boolean:
        return as.boolean ? "true" : "false";

    case ValueType::Integer:
        return std::to_string(AsInteger());

    case ValueType::Double:
        return std::to_string(AsDouble());

    case ValueType::Buffer:
        return std::format("<{} bytes>", Size);

    case ValueType::String:
        return AsString();

    case ValueType::Color:
        return std::format("{}, {}, {}", as.color.R, as.color.G, as.color.B);

    case ValueType::Vector2:
    {
        const glm::vec2& v = AsVector2();
        return std::format("{}, {}", v.x, v.y);
    }

    case ValueType::Vector3:
    {
        const glm::vec3& v = AsVector3();
        return std::format("{}, {}, {}", v.x, v.y, v.z);
    }

    case ValueType::GameObject:
    {
        GameObject* object = GameObjectManager::Get()->FromGenericValue(*this);
        return object ? object->GetFullName() : "NULL GameObject";
    }

    case ValueType::Array:
        return "Array";

    case ValueType::Map:
        return "Map";

    case ValueType::Matrix:
    {
        glm::mat4 mat = this->AsMatrix();

        float pos[3] = {
            mat[3][0],
            mat[3][1],
            mat[3][2]
        };

        glm::vec3 rotrads{};

        glm::extractEulerAngleXYZ(mat, rotrads.x, rotrads.y, rotrads.z);

        float rotdegs[3] = {
            glm::degrees(rotrads.x),
            glm::degrees(rotrads.y),
            glm::degrees(rotrads.z)
        };

        return std::format(
            "Pos: ( {}, {}, {} ), Ang: ( {}, {}, {} )",
            pos[0], pos[1], pos[2], rotdegs[0], rotdegs[1], rotdegs[2]
        );
    }

    default:
        return TypeAsString(Type);
    }
}

bool Reflection::GenericValue::IsNull() const
{
    return Type == Reflection::ValueType::Null;
}

// `::AsInteger` and `::AsDouble` have special errors
#define WRONG_TYPE() RAISE_RT("Called `{}` but GenericValue was '{}' ({})", __FUNCTION__, ToString(), TypeAsString(Type))

std::string Reflection::GenericValue::AsString() const
{
    if (Type != ValueType::String)
        WRONG_TYPE();
    else
    {
        if (Size + 1 > REFLECTION_GV_SSO)
            return std::string(as.string, Size);
        else
            return std::string(as.shortString, Size);
    }
}

std::string_view Reflection::GenericValue::AsStringView() const
{
    if (Type != ValueType::String)
        WRONG_TYPE();
    else
    {
        if (Size + 1 > REFLECTION_GV_SSO)
            return std::string_view(as.string, Size);
        else
            return std::string_view(as.shortString, Size);
    }
}

bool Reflection::GenericValue::AsBoolean() const
{
    return Type == ValueType::Boolean
        ? as.boolean
        : WRONG_TYPE();
}

double Reflection::GenericValue::AsDouble() const
{
    if (Type == ValueType::Double)
        return as.float64;

    else if (Type == ValueType::Integer)
        return (double)as.integer;

    // special error message
    RAISE_RT("GenericValue was not a number (Integer/ Double ), but instead a {}", TypeAsString(Type));
}

int64_t Reflection::GenericValue::AsInteger() const
{
    if (Type == ValueType::Integer)
        return as.integer;

    else if (Type == ValueType::Double)
        return (int64_t)as.float64;

    RAISE_RT("GenericValue was not a number ( Integer /Double), but instead a {}", TypeAsString(Type));
}

Color Reflection::GenericValue::AsColor() const
{
    return Type == ValueType::Color
        ? as.color
        : WRONG_TYPE();
}

glm::vec2 Reflection::GenericValue::AsVector2() const
{
    if (Type == ValueType::Vector2)
        return as.vector2;
    else if (Type == ValueType::Vector3 && as.vector3.z == 0.f)
        return glm::vec2(as.vector3);
    else
        WRONG_TYPE();
}

glm::vec3 Reflection::GenericValue::AsVector3() const
{
    return Type == ValueType::Vector3
        ? as.vector3
        : WRONG_TYPE();
}

glm::mat4 Reflection::GenericValue::AsMatrix() const
{
    return Type == ValueType::Matrix
        ? as.matrix
        : WRONG_TYPE();
}

const Reflection::GenericFunction& Reflection::GenericValue::AsFunction() const
{
    return Type == ValueType::Function
        ? as.function
        : WRONG_TYPE();
}

std::span<Reflection::GenericValue> Reflection::GenericValue::AsArray() const
{
    if (this->Type != Reflection::ValueType::Array)
        RAISE_RT("GenericValue was not an Array, but instead a {}", TypeAsString(Type));

    return std::span(as.array, Size);
}

void Reflection::GenericValue::ForEachMapPair(const std::function<void(const Reflection::GenericValue&, const Reflection::GenericValue&)> Visit) const
{
    if (Type != ValueType::Map)
        WRONG_TYPE();

    for (uint32_t i = 0; i < Size; i += 2)
        Visit(as.array[i], as.array[i + 1]);
}

#undef WRONG_TYPE

static void deallocGv(Reflection::GenericValue* gv)
{
    using Reflection::ValueType;

    // values actually being transmitted shouldnt ever have the optional flag,
    // that's only for type definitions
    assert((uint8_t)gv->Type <= (uint8_t)ValueType::Null);

    switch (gv->Type)
    {
    case ValueType::Array: case ValueType::Map:
    {
        for (uint32_t i = 0; i < gv->Size; i++)
            // de-alloc potential heap buffers of elements first
            gv->as.array[i].~GenericValue();

        Memory::Free(gv->as.array);
        break;
    }
    case ValueType::String: case ValueType::Buffer:
    {
        if (gv->Size + 1 > REFLECTION_GV_SSO)
            Memory::Free(gv->as.string);
        break;
    }
    case ValueType::GameObject:
    {
        if (gv->as.integer != PHX_GAMEOBJECT_NULL_ID && gv->as.integer > 0)
        {
            GameObject* object = GameObjectManager::Get()->FromGenericValue(*gv);
            object->DecrementHardRefs();
        }
        break;
    }

    default: {}
    }
}

void Reflection::GenericValue::Reset()
{
    deallocGv(this);

    Type = Reflection::ValueType::Null;
    as = {};
    Size = 0;
}

Reflection::GenericValue::~GenericValue()
{
    deallocGv(this);
}

bool Reflection::GenericValue::operator==(const Reflection::GenericValue& Other) const
{
    if (this->Type != Other.Type)
        return false;
    if (this->Size != Other.Size)
        return false;

    switch (Type)
    {
    case ValueType::Null:
        return true;

    case ValueType::String: case ValueType::Buffer:
    {
        if (this->Size + 1 > REFLECTION_GV_SSO)
        {
            for (size_t i = 0; i < this->Size; i++)
                if (this->as.string[i] != Other.as.string[i])
                    return false;

            return true;
        }
        else
            return memcmp(this->as.shortString, Other.as.shortString, REFLECTION_GV_SSO) == 0;
    }

    case ValueType::Matrix:
    {
        return this->AsMatrix() == Other.AsMatrix();
    }

    case ValueType::Array:
    {
        std::span<GenericValue> myArr = this->AsArray();
        std::span<GenericValue> themArr = Other.AsArray();

        for (uint32_t i = 0; i < myArr.size(); i++)
            if (myArr[i] != themArr[i])
                return false;

        return true;
    }

    case ValueType::Boolean:
    {
        return as.boolean == Other.as.boolean;
    }
    case ValueType::Integer: case ValueType::GameObject:
    {
        return as.integer == Other.as.integer;
    }
    case ValueType::Double:
    {
        return as.float64 == Other.as.float64;
    }
    case ValueType::Vector2:
    {
        return as.vector2 == Other.as.vector2;
    }
    case ValueType::Color: case ValueType::Vector3:
    {
        return as.vector3 == Other.as.vector3;
    }

    default:
        return memcmp(&as, &Other.as, sizeof(ValueData)) == 0;
    }
}

Reflection::GenericValue& Reflection::GenericValue::operator=(Reflection::GenericValue&& Other)
{
    if (this == &Other)
        return *this;

    Reset();
    this->Type = Other.Type;
    this->as = Other.as;
    this->Size = Other.Size;

    Other.Type = ValueType::Null;
    Other.as = {};
    Other.Size = 0;

    return *this;
}

Reflection::GenericValue& Reflection::GenericValue::operator=(const Reflection::GenericValue& Other)
{
    deallocGv(this);
    CopyInto(*this, Other);

    return *this;
}

static std::string_view BaseNames[] = {
    "<Erroneous>",

    "Boolean",
    "Integer",
    "Double",
    "String",
    "Buffer",

    "Color",
    "Vector2",
    "Vector3",
    "Matrix",

    "GameObject",
    "Function",

    "Array",
    "Map",

    "Component",
    "LuauRef",
    "EventSignal",
    "InputEvent",
    "NumberGradient",
    "VectorGradient",
    "ColorGradient",
};

static_assert(
    std::size(BaseNames) == (size_t)Reflection::ValueType::lastBase,
    "'ValueTypeNames' does not have the same number of elements as 'ValueType'"
);

std::string Reflection::TypeAsString(ValueType vt)
{
    if (vt == ValueType::Null)
        return "Null";

    if (vt == ValueType::Any)
        return "Any";

    if (vt < ValueType::Null)
        return std::string(BaseNames[vt]);

    // everything greater than Null means optional
    // Null + Boolean = Boolean? (optional boolean)
    return std::string(BaseNames[vt - ValueType::Null]) + "?";
}

bool Reflection::TypeFits(ValueType Target, ValueType Value)
{
    assert(Target != ValueType::Null);
    uint8_t base = Target & ~ValueType::Null;

    return (Value == base) || ((Target & ValueType::Null) && Value == ValueType::Null) || Target == ValueType::Any;
}

uint32_t Reflection::EventConnect(std::vector<EventConnection>& Callbacks, const EventConnection& NewCallback)
{
    Callbacks.push_back(NewCallback);
    return (uint32_t)Callbacks.size() - 1;
}

void Reflection::EventDisconnect(std::vector<EventConnection>& Callbacks, uint32_t Id)
{
    Callbacks[Id].Cleanup();
    Callbacks[Id].Callback = nullptr;
}

void Reflection::EventCleanup(std::vector<EventConnection>& Callbacks)
{
    for (EventConnection& callback : Callbacks)
    {
        if (callback.Callback)
        {
            callback.Cleanup();
            callback.Callback = nullptr;
        }
    }
}

void Reflection::SignalEvent(const std::vector<EventConnection>& Connections, const std::vector<GenericValue>& Arguments, const std::string_view Name)
{
    ZoneScoped;
    ZoneText(Name.data(), Name.size());

    const std::vector<Reflection::EventConnection> dispatching = Connections;

    for (uint32_t id = 0; id < (uint32_t)dispatching.size(); id++)
    {
        if (const Reflection::EventCallbackFunction& callback = dispatching[id].Callback)
            callback(Arguments, id, UINT32_MAX);
    }
}

void Reflection::SignalRestrictedEvent(uint32_t From, const std::vector<EventConnection>& Connections, const std::vector<GenericValue>& Arguments, const std::string_view Name)
{
    ZoneScoped;
    ZoneText(Name.data(), Name.size());

    const std::vector<Reflection::EventConnection> dispatching = Connections;

    for (uint32_t id = 0; id < (uint32_t)dispatching.size(); id++)
    {
        if (const Reflection::EventCallbackFunction& callback = dispatching[id].Callback)
            callback(Arguments, id, From);
    }
}
