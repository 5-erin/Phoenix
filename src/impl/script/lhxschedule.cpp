// lhxschedule.cpp, 22/10/2026
#include <lualib.h>

#include "script/luhx.hpp"
#include "script/ScriptEngine.hpp"

static int schedule_frame(lua_State* L)
{
    luaL_checktype(L, 1, LUA_TFUNCTION);

    ScriptEngine::StateUserdata* vmud = (ScriptEngine::StateUserdata*)lua_getthreaddata(lua_mainthread(L));
    int ref = lua_ref(L, 1);
    vmud->VM->PerFrame.push_back(ref);
    lua_pushinteger(L, ref);

    lua_pushcclosure(
        L,
        [](lua_State* L)
        {
            int ref = lua_tointeger(L, lua_upvalueindex(1));
            ScriptEngine::StateUserdata* vmud = (ScriptEngine::StateUserdata*)lua_getthreaddata(lua_mainthread(L));

            if (const auto& it = std::find(vmud->VM->PerFrame.begin(), vmud->VM->PerFrame.end(), ref); it != vmud->VM->PerFrame.end())
                vmud->VM->PerFrame.erase(it);

            return 0;
        },
        "disconnect",
        1
    );

    return 1;
}

static const luaL_Reg schedule_funcs[] = {
    { "frame", schedule_frame },
    { nullptr, nullptr }
};

int luhxopen_schedule(lua_State* L)
{
    return luhx_makemodule(L, schedule_funcs);
}
