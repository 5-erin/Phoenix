// lhxwindow.cpp, 25/12/2026
#include <tinyfiledialogs.h>
#include <lualib.h>

#include "script/luhx.hpp"
#include "Engine.hpp"

static int window_size(lua_State* L)
{
    Engine* engine = Engine::Get();

    lua_pushvector(L, (float)engine->WindowSizeX, (float)engine->WindowSizeY, 0.f);
    return 1;
}

static int window_isFullscreen(lua_State* L)
{
    Engine* engine = Engine::Get();

    lua_pushboolean(L, engine->IsFullscreen);
    return 1;
}

static int window_setFullscreen(lua_State* L)
{
    Engine* engine = Engine::Get();
    engine->SetIsFullscreen(luaL_checkboolean(L, 1));

    return 0;
}

static int window_setTitle(lua_State* L)
{
    Engine* engine = Engine::Get();

    if (!engine->IsHeadlessMode)
        glfwSetWindowTitle(engine->Window, luaL_checkstring(L, 1));

    return 0;
}

static int window_showMessage(lua_State* L)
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

static int window_scaleFactor(lua_State* L)
{
    Engine* engine = Engine::Get();

    lua_pushnumber(L, engine->ScaleFactor);
    return 1;
}

static const luaL_Reg window_funcs[] = {
    { "size", window_size },
    { "isFullscreen", window_isFullscreen },
    { "setFullscreen", window_setFullscreen },
    { "setTitle", window_setTitle },
    { "showMessage", window_showMessage },
    { "scaleFactor", window_scaleFactor },
    { NULL, NULL }
};

int luhxopen_window(lua_State* L)
{
    luhx_makemodule(L, window_funcs);

    lua_setreadonly(L, -1, true);
    return 1;
}
