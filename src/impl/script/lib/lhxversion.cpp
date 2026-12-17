// lhxversion.cpp, 17/12/2026
#include "script/luhx.hpp"
#include "Version.hpp"

int luhxopen_version(lua_State* L)
{
    lua_createtable(L, 0, 4);

    lua_pushstring(L, GetEngineCommitHash());
    lua_setfield(L, -2, "readable");

    lua_pushstring(L, GetEngineCommitHash());
    lua_setfield(L, -2, "commit");

    lua_setreadonly(L, -1, true);
    return 1;
}
