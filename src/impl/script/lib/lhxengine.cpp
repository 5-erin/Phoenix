// lhxengine.cpp, 15/12/2026
#include <lualib.h>
#include <tinyfiledialogs.h>

#include "script/luhx.hpp"
#include "Version.hpp"
#include "Engine.hpp"
#include "Log.hpp"

static int engine_showMessageBox(lua_State* L)
{
    std::string title = std::string(luhx_checkstring(L, 1));
    std::string message = std::string(luhx_checkstring(L, 2));

    if (title.find('`') != std::string::npos)
    {
        Log.WarningF("Backticks will be replaced with single-quotes in message box title '{}'", title);
        for (char& c : title)
        {
            if (c == '`')
                c = '\'';
        }
    }
    if (message.find('`') != std::string::npos)
    {
        Log.WarningF("Backticks will be replaced with single-quotes in message box message '{}'", message);
        for (char& c : message)
        {
            if (c == '`')
                c = '\'';
        }
    }

    int choice = tinyfd_messageBox(
        title.c_str(),
        message.c_str(),
        luaL_optstring(L, 3, "ok"),   // buttons
        luaL_optstring(L, 4, "info"), // icons
        luaL_optinteger(L, 5, 1)      // default button
    );

    lua_pushinteger(L, choice);
    return 1;
}

static int engine_setWindowTitle(lua_State* L)
{
    const char* title = luaL_checkstring(L, 1);
    Engine* engine = Engine::Get();

    if (!engine->IsHeadlessMode)
        glfwSetWindowTitle(glfwGetCurrentContext(), title);

    return 0;
}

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

static const luaL_Reg engine_funcs[] = {
    { "showMessageBox", engine_showMessageBox },
    { "setWindowTitle", engine_setWindowTitle },
    { "exit", engine_exit },
    { "onExit", engine_onExit },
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
