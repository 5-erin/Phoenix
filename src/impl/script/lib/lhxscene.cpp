// lhxscene.cpp, 15/11/2026
#include <lualib.h>

#include "script/luhx.hpp"
#include "script/UserdataTags.hpp"
#include "Engine.hpp"

int luhxopen_scene(lua_State* L)
{
    lua_createtable(L, 0, 4);

    lua_pushliteral(L, "Scene");
    lua_setfield(L, -2, "__type");

    lua_pushcfunction(
        L,
        [](lua_State* L)
        {
            size_t len = 0;
            const char* kCstr = luaL_checklstring(L, 2, &len);
            std::string_view field = std::string_view(kCstr, len);

            if (field == "camera")
            {
                luhx_pushid(L, Engine::Get()->camera);
            }
            else
            {
                luaL_error(L, "Invalid field '%s'", kCstr);
            }

            return 1;
        },
        "Scene.__index"
    );
    lua_setfield(L, -2, "__index");

    lua_pushcfunction(
        L,
        [](lua_State* L)
        {
            size_t len = 0;
            const char* kCstr = luaL_checklstring(L, 2, &len);
            std::string_view field = std::string_view(kCstr, len);

            if (field == "camera")
            {
                Engine::Get()->camera = luhx_checkid(L, 3);
            }
            else
            {
                luaL_error(L, "Invalid field '%s'", kCstr);
            }

            return 1;
        },
        "Scene.__newindex"
    );
    lua_setfield(L, -2, "__newindex");

    lua_setuserdatametatable(L, UserdataTag::Scene);
    lua_newuserdatataggedwithmetatable(L, 0, UserdataTag::Scene);
    return 1;
}
