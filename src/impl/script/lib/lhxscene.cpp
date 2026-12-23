// lhxscene.cpp, 15/11/2026
#include <lualib.h>

#include "script/luhx.hpp"
#include "asset/SceneFormat.hpp"
#include "Engine.hpp"

static int scene_camera(lua_State* L)
{
    Engine* engine = Engine::Get();

    luhx_pushid(L, engine->camera);
    return 1;
}

static int scene_setCamera(lua_State* L)
{
    Engine* engine = Engine::Get();

    engine->camera = luhx_checkid(L, 1);
    return 0;
}

static int scene_serialize(lua_State* L)
{
    // TODO.
    return 1;
}

static int scene_deserialize(lua_State* L)
{
    // TODO.
    return 1;
}

static const luaL_Reg scene_funcs[] = {
    { "camera", scene_camera },
    { "setCamera", scene_setCamera },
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
