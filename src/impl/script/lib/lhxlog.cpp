// lhxlog.cpp, 19/12/2026
#include <lualib.h>

#include "script/luhx.hpp"
#include "Log.hpp"

static int log_onMessaged(lua_State* L)
{
    // TODO.
    luaL_checktype(L, 1, LUA_TFUNCTION);

    lua_pushcfunction(
        L,
        [](lua_State*)
        {
            return 0;
        },
        "disconnect"
    );

    return 1;
}

static int log_write(lua_State* L)
{
    std::string_view message = luhx_checkstring(L, 1);
    int type = luaL_optinteger(L, 2, Logging::MessageType::Info);
    std::string_view tags = luhx_optstring(L, 3, "");

    if (type < 0 || type >= Logging::MessageType::count)
        luaL_error(L, "Invalid log type '%d'", type);

    Log.Write(message, Logging::MessageType(type), tags);
    return 0;
}

static int log_warn(lua_State* L)
{
    std::string_view message = luhx_checkstring(L, 1);
    Log.Warning(message);

    return 0;
}

static int log_error(lua_State* L)
{
    std::string_view message = luhx_checkstring(L, 1);
    Log.Error(message);

    return 0;
}

static const luaL_Reg log_funcs[] = {
    { "onMessaged", log_onMessaged },
    { "write", log_write },
    { "warn", log_warn },
    { "error", log_error },
    { NULL, NULL }
};

int luhxopen_log(lua_State* L)
{
    luhx_makemodule(L, log_funcs);

    lua_setreadonly(L, -1, true);
    return 1;
}
