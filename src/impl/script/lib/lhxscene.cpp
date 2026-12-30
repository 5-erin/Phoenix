// lhxscene.cpp, 15/11/2026
#include <lualib.h>

#include "script/luhx.hpp"
#include "asset/SceneFormat.hpp"
#include "Engine.hpp"

static int scene_setBackground(lua_State* L)
{
    World& background = luhx_checkworld(L, 1);
    bool ticks = luaL_checkboolean(L, 2);
    Engine* engine = Engine::Get();

    background.refCount++;

    if (engine->background)
    {
        engine->background->refCount--;

        if (engine->background->refCount <= 0)
            delete engine->background;
    }

    engine->background = &background;
    engine->backgroundTicks = ticks;

    return 0;
}

static int scene_removeBackground(lua_State* L)
{
    Engine* engine = Engine::Get();

    if (engine->background)
    {
        engine->background->refCount--;

        if (engine->background->refCount <= 0)
            delete engine->background;
    }

    engine->background = nullptr;

    return 0;
}

static int scene_serialize(lua_State* L)
{
    const World& world = luhx_checkworld(L, 1);
    luaL_checktype(L, 2, LUA_TTABLE);
    std::string_view name = luhx_optstring(L, 3, "scene.serialize");

    std::vector<Id> roots;
    roots.reserve(lua_objlen(L, 2));

    for (int iter = 0; (iter = lua_rawiter(L, 2, iter) != -1);)
        roots.push_back(luhx_checkid(L, -1));

    std::string ser = SceneFormat::serialize(world, roots, name);

    memcpy(lua_newbuffer(L, ser.size()), ser.data(), ser.size());
    return 1;
}

static int scene_deserialize(lua_State* L)
{
    World& world = luhx_checkworld(L, 1);
    luaL_argcheck(L, lua_type(L, 2) == LUA_TBUFFER || lua_type(L, 2) == LUA_TSTRING, 2, "expected buffer or string");

    std::string_view data;

    if (lua_type(L, 2) == LUA_TBUFFER)
    {
        size_t len = 0;
        char* bytes = (char*)lua_tobuffer(L, 2, &len);

        data = { bytes, len };
    }
    else
    {
        assert(lua_type(L, 2) == LUA_TSTRING);
        data = luhx_checkstring(L, 2);
    }

    if (std::expected<std::vector<Id>, std::string> result = SceneFormat::deserialize(world, data))
    {
        lua_createtable(L, result->size(), 0);

        for (int i = 0; i < (int)result->size(); i++)
        {
            luhx_pushid(L, result->at(i));
            lua_rawseti(L, -2, i + 1);
        }

        return 1;
    }
    else
    {
        luaL_error(L, "%s", result.error().c_str());
    }
}

static const luaL_Reg scene_funcs[] = {
    { "setBackground", scene_setBackground },
    { "removeBackground", scene_removeBackground },
    { "serialize", scene_serialize },
    { "deserialize", scene_deserialize },
    { NULL, NULL }
};

int luhxopen_scene(lua_State* L)
{
    luhx_makemodule(L, scene_funcs);

    lua_setreadonly(L, -1, true);
    return 1;
}
