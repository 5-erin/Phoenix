// lhxtools.cpp, 06/12/2026
#include <lualib.h>

#include "script/luhx.hpp"
#include "DeveloperTools.hpp"

static const std::unordered_map<std::string_view, bool*> Tools = {
    { "Explorer", &DeveloperTools::ExplorerShown },
    { "Properties", &DeveloperTools::PropertiesShown },
    { "Materials", &DeveloperTools::MaterialsShown },
    { "Shaders", &DeveloperTools::ShadersShown },
    { "Renderer", &DeveloperTools::RendererShown },
    { "Info", &DeveloperTools::InfoShown },
    { "Scripts", &DeveloperTools::ScriptsShown },
    { "Documentation", &DeveloperTools::DocumentationShown }
};

static int tools_isOpen(lua_State* L)
{
    std::string_view name = luhx_checkstring(L, 1);

    if (const auto& it = Tools.find(name); it != Tools.end())
    {
        lua_pushboolean(L, *it->second);
        return 1;
    }

    luaL_error(L, "Invalid tool '%s'", name.data());
}

static int tools_setOpen(lua_State* L)
{
    std::string_view name = luhx_checkstring(L, 1);
    bool open = luaL_checkboolean(L, 2);

    if (const auto& it = Tools.find(name); it != Tools.end())
    {
        *it->second = open;
        return 0;
    }

    luaL_error(L, "Invalid tool '%s'", name.data());
}

static int tools_editTextFile(lua_State* L)
{
    std::string_view path = luhx_checkstring(L, 1);
    int line = luaL_optinteger(L, 2, 1);
    bool focus = luaL_optboolean(L, 3, false);

    DeveloperTools::OpenTextDocument(std::string(path), line, focus);
    return 0;
}

static int tools_saveOpenTextFiles(lua_State*)
{
    DeveloperTools::SaveTextDocuments();
    return 0;
}

static int tools_closeOpenTextFiles(lua_State*)
{
    DeveloperTools::CloseTextDocuments();
    return 0;
}

static int tools_allOpenTextFiles(lua_State* L)
{
    const std::vector<std::string_view> opened = DeveloperTools::GetOpenTextDocuments();
    lua_createtable(L, opened.size(), 0);

    for (int index = 0; index < opened.size(); index++)
    {
        const std::string_view& path = opened[index];
        lua_pushlstring(L, path.data(), path.size());
        lua_rawseti(L, -2, index + 1);
    }

    return 1;
}

static int tools_visualBreakpointsOf(lua_State* L)
{
    std::string_view file = luhx_checkstring(L, 1);

    const std::vector<DebugBreakpoint> breakpoints = DeveloperTools::GetDocumentBreakpoints(std::string(file));
    lua_createtable(L, breakpoints.size(), 0);

    for (int index = 0; index < breakpoints.size(); index++)
    {
        const DebugBreakpoint& bp = breakpoints[index];
        lua_createtable(L, 0, 4);

        lua_pushinteger(L, bp.Line);
        lua_setfield(L, -2, "line");

        lua_pushboolean(L, bp.Enabled);
        lua_setfield(L, -2, "enabled");

        lua_pushlstring(L, bp.Condition.data(), bp.Condition.size());
        lua_setfield(L, -2, "condition");

        lua_pushboolean(L, bp.ConditionEnabled);
        lua_setfield(L, -2, "conditionEnabled");

        lua_rawseti(L, -2, index + 1);
    }

    return 1;
}

static int tools_setVisualBreakpoints(lua_State* L)
{
    std::string_view file = luhx_checkstring(L, 1);
    luaL_checktype(L, 2, LUA_TTABLE);

    for (int i = 0; (i = lua_rawiter(L, -2, i)) != -1;)
    {
        if (lua_type(L, -2) != LUA_TSTRING)
            luaL_error(L, "Expected string keys, got %s instead", luaL_typename(L, -2));

        size_t l = 0;
        const char* k = lua_tolstring(L, -2, &l);

        std::string_view field = std::string_view(k, l);
        DebugBreakpoint bp = {};

        if (field == "line")
            bp.Line = luaL_checknumber(L, -1);
        else if (field == "enabled")
            bp.Enabled = luaL_checkboolean(L, -1);
        else if (field == "condition")
            bp.Condition = std::string(luhx_checkstring(L, -1));
        else if (field == "conditionEnabled")
            bp.ConditionEnabled = luaL_checkboolean(L, -1);
        else
            luaL_error(L, "Invalid field '%s'", k);
    }

    const std::vector<DebugBreakpoint> breakpoints = DeveloperTools::GetDocumentBreakpoints(std::string(file));
    lua_createtable(L, breakpoints.size(), 0);

    for (int index = 0; index < breakpoints.size(); index++)
    {
        const DebugBreakpoint& bp = breakpoints[index];
        lua_createtable(L, 0, 4);

        lua_pushinteger(L, bp.Line);
        lua_setfield(L, -2, "line");

        lua_pushboolean(L, bp.Enabled);
        lua_setfield(L, -2, "enabled");

        lua_pushlstring(L, bp.Condition.data(), bp.Condition.size());
        lua_setfield(L, -2, "condition");

        lua_pushboolean(L, bp.ConditionEnabled);
        lua_setfield(L, -2, "conditionEnabled");

        lua_rawseti(L, -2, index + 1);
    }

    return 0;
}

static int tools_explorerSelections(lua_State* L)
{
    const std::vector<Id>& sels = DeveloperTools::GetExplorerSelections();
    lua_createtable(L, sels.size(), 0);

    for (int i = 0; i < (int)sels.size(); i++)
    {
        luhx_pushid(L, sels[i]);
        lua_rawseti(L, -2, i + 1);
    }

    return 1;
}

static int tools_setExplorerSelections(lua_State* L)
{
    luaL_checktype(L, 1, LUA_TTABLE);
    std::vector<Id> sels;
    sels.reserve(lua_objlen(L, 1));

    for (int iter = 0; (iter = lua_rawiter(L, 1, iter)) != -1; iter++)
    {
        int i = luaL_checkinteger(L, -2);

        if (i != sels.size() + 1)
            luaL_error(L, "Expected index %zu, got %d", sels.size() + 1, i);

        sels.push_back(luhx_checkid(L, -1));
    }

    DeveloperTools::SetExplorerSelections(sels);
    return 0;
}

static int tools_onBreakpointUpdated(lua_State* L)
{
    luaL_checktype(L, 1, LUA_TFUNCTION);

    // TODO.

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

static int tools_onBreakpointRemoved(lua_State* L)
{
    luaL_checktype(L, 1, LUA_TFUNCTION);

    // TODO.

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

static int tools_onDebuggerRequestedStop(lua_State* L)
{
    luaL_checktype(L, 1, LUA_TFUNCTION);

    // TODO.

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

static int tools_setExplorerWorld(lua_State* L)
{
    DeveloperTools::SetExplorerRoot(luhx_checkworld(L, 1));

    return 0;
}

static const luaL_Reg tools_funcs[] = {
    { "isOpen", tools_isOpen },
    { "setOpen", tools_setOpen },
    { "editTextFile", tools_editTextFile },
    { "saveOpenTextFiles", tools_saveOpenTextFiles },
    { "closeOpenTextFiles", tools_closeOpenTextFiles },
    { "allOpenTextFiles", tools_allOpenTextFiles },
    { "visualBreakpointsOf", tools_visualBreakpointsOf },
    { "setVisualBreakpoints", tools_setVisualBreakpoints },
    { "explorerSelections", tools_explorerSelections },
    { "setExplorerSelections", tools_setExplorerSelections },
    { "setExplorerWorld", tools_setExplorerWorld },
    { "onBreakpointUpdated", tools_onBreakpointUpdated },
    { "onBreakpointRemoved", tools_onBreakpointRemoved },
    { "onDebuggerRequestedStop", tools_onDebuggerRequestedStop },

    { NULL, NULL }
};

int luhxopen_tools(lua_State* L)
{
    luhx_makemodule(L, tools_funcs);

    lua_createtable(L, Tools.size(), 0);
    int nameIndex = 1;

    for (const auto& [ name, _ ] : Tools)
    {
        lua_pushlstring(L, name.data(), name.size());
        lua_rawseti(L, -2, nameIndex);
        nameIndex++;
    }

    lua_setreadonly(L, -1, true);
    lua_setfield(L, -2, "names");

    lua_setreadonly(L, -1, true);
    return 1;
}
