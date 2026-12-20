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

static const luaL_Reg engine_funcs[] = {
    { "showMessageBox", engine_showMessageBox },
    { NULL, NULL }
};

int luhxopen_engine(lua_State* L)
{
    luhx_makemodule(L, engine_funcs);

    Engine* engine = Engine::Get();

    lua_pushboolean(L, engine->IsHeadlessMode);
    lua_setfield(L, -2, "headless");

    lua_setreadonly(L, -1, true);
    return 1;
}
