// EmbeddedStd.hpp, 02/01/2026
#pragma  once

#include <lua.h>
#include <string_view>
#include <unordered_map>

int stdopen_net(lua_State*);

static const inline std::unordered_map<std::string_view, lua_CFunction> EmbeddedStbLibraries = {
    { "net", stdopen_net },
};
