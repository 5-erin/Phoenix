// lhxengine.cpp, 15/12/2026
#include <lualib.h>
#include <tinyfiledialogs.h>

#include "script/luhx.hpp"
#include "Version.hpp"
#include "Engine.hpp"

static int engine_exit(lua_State* L)
{
    int exitCode = luaL_optinteger(L, 1, 0);
    Engine* engine = Engine::Get();

    if (engine->ExitCode == 0)
        engine->ExitCode = exitCode;

    engine->Close();
    return 0;
}

static int engine_onExit(lua_State* L)
{
    luaL_checktype(L, 1, LUA_TFUNCTION);

    // TODO.

    return 0;
}

static int engine_framerate(lua_State* L)
{
    Engine* engine = Engine::Get();

    lua_pushinteger(L, engine->FramesPerSecond);
    return 1;
}

static const luaL_Reg engine_funcs[] = {
    { "exit", engine_exit },
    { "onExit", engine_onExit },
    { "framerate", engine_framerate },

    { NULL, NULL }
};

int luhxopen_engine(lua_State* L)
{
    luhx_makemodule(L, engine_funcs);

    Engine* engine = Engine::Get();

    lua_pushboolean(L, engine->IsHeadlessMode);
    lua_setfield(L, -2, "headless");

    lua_createtable(L, engine->argc, 0);

    for (int i = 0; i < engine->argc; i++)
    {
        lua_pushstring(L, engine->argv[i]);
        lua_rawseti(L, -2, i + 1);
    }

    lua_setreadonly(L, -1, true);
    lua_setfield(L, -2, "launchArguments");

    lua_setreadonly(L, -1, true);
    return 1;
}
