// lhxhistory.cpp
#include <lualib.h>

#include "script/luhx.hpp"
#include "History.hpp"

static int history_activate(lua_State*)
{
    History& history = History::Get();
    history.Activate();

    return 0;
}

static int history_clear(lua_State*)
{
    History& history = History::Get();
    history.ClearHistory();

    return 0;
}

static int history_undo(lua_State*)
{
    History& history = History::Get();
    history.Undo();

    return 0;
}

static int history_redo(lua_State*)
{
    History& history = History::Get();
    history.Redo();

    return 0;
}

static int history_tryBeginAction(lua_State* L)
{
    std::string name = std::string(luhx_checkstring(L, 1));
    History& history = History::Get();

    if (std::optional<size_t> id = history.TryBeginAction(name))
        lua_pushnumber(L, (double)id.value());
    else
        lua_pushnil(L);

    return 1;
}

static int history_finishAction(lua_State* L)
{
    double id = luaL_checknumber(L, 1);
    History& history = History::Get();

    history.FinishAction((size_t)id);
    return 0;
}

static int history_discardAction(lua_State* L)
{
    double id = luaL_checknumber(L, 1);
    History& history = History::Get();

    history.DiscardAction((size_t)id);
    return 0;
}

static const luaL_Reg history_funcs[] = {
    { "activate", history_activate },
    { "clear", history_clear },
    { "undo", history_undo },
    { "redo", history_redo },
    { "tryBeginAction", history_tryBeginAction },
    { "finishAction", history_finishAction },
    { "discardAction", history_discardAction },
    { NULL, NULL }
};

int luhxopen_history(lua_State* L)
{
    luhx_makemodule(L, history_funcs);
    lua_setreadonly(L, -1, true);

    return 1;
}
