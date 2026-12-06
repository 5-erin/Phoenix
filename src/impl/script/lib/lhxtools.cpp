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

static std::string_view checkString(lua_State* L, int numArg)
{
    if (lua_type(L, numArg) != LUA_TSTRING)
        luaL_error(L, "Expected argument %i to be a string, got %s instead", numArg, luaL_typename(L, numArg));

    size_t l = 0;
    const char* k = luaL_checklstring(L, numArg, &l);

    return std::string_view(k, l);
}

int tools_isOpen(lua_State* L)
{
    std::string_view name = checkString(L, 1);

    if (const auto& it = Tools.find(name); it != Tools.end())
    {
        lua_pushboolean(L, *it->second);
        return 1;
    }

    luaL_error(L, "Invalid tool '%s'", name.data());
}

int tools_setOpen(lua_State* L)
{
    std::string_view name = checkString(L, 1);
    bool open = luaL_checkboolean(L, 2);

    if (const auto& it = Tools.find(name); it != Tools.end())
    {
        *it->second = open;
        return 0;
    }

    luaL_error(L, "Invalid tool '%s'", name.data());
}

int tools_editTextFile(lua_State* L)
{
    std::string_view path = checkString(L, 1);
    int line = luaL_optinteger(L, 2, 1);
    bool focus = luaL_optboolean(L, 3, false);

    DeveloperTools::OpenTextDocument(std::string(path), line, focus);
    return 0;
}

int tools_saveOpenTextFiles(lua_State*)
{
    DeveloperTools::SaveTextDocuments();
    return 0;
}

int tools_closeOpenTextFiles(lua_State*)
{
    DeveloperTools::CloseTextDocuments();
    return 0;
}

int tools_allOpenTextFiles(lua_State* L)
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

int tools_getVisualBreakpoints(lua_State* L)
{
    std::string_view file = checkString(L, 1);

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

int tools_setVisualBreakpoints(lua_State* L)
{
    std::string_view file = checkString(L, 1);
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
            bp.Condition = std::string(checkString(L, -1));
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

static const luaL_Reg tools_funcs[] = {
    { "isOpen", tools_isOpen },
    { "setOpen", tools_setOpen },
    { "editTextFile", tools_editTextFile },
    { "saveOpenTextFiles", tools_saveOpenTextFiles },
    { "closeOpenTextFiles", tools_closeOpenTextFiles },
    { "allOpenTextFiles", tools_allOpenTextFiles },
    { "getVisualBreakpoints", tools_getVisualBreakpoints },
    { "setVisualBreakpoints", tools_setVisualBreakpoints },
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

    lua_setfield(L, -2, "names");

    return 1;
}
