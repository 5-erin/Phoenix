// lhxhistory.cpp
#include <lualib.h>

#include "script/luhx.hpp"
#include "History.hpp"

static int history_start(lua_State*)
{
    History& history = History::Get();
    history.start();

    return 0;
}

static int history_clear(lua_State*)
{
    History& history = History::Get();
    history.changes.clear();

    return 0;
}

static int history_noteChanged(lua_State* L)
{
    std::string name = std::string(luhx_checkstring(L, 1));
    luaL_checktype(L, 2, LUA_TTABLE);
    History& history = History::Get();

    std::vector<Id> entities;
    entities.reserve(lua_objlen(L, 2));

    for (int iter = 0; (iter = lua_rawiter(L, 2, iter)) != -1;)
    {
        uint32_t i = luaL_checkunsigned(L, -2);

        if (i != entities.size() + 1)
            luaL_error(L, "Unexpected index '%u'", i);

        entities.push_back(luhx_checkid(L, -1));
        lua_pop(L, 2);
    }

    history.noteChanged(name, entities);
    return 0;
}

static int history_canUndo(lua_State* L)
{
    History& history = History::Get();

    lua_pushboolean(L, history.canUndo());
    return 1;
}

static int history_canRedo(lua_State* L)
{
    History& history = History::Get();

    lua_pushboolean(L, history.canRedo());
    return 1;
}

static int history_undo(lua_State*)
{
    History& history = History::Get();
    history.undo();

    return 0;
}

static int history_redo(lua_State*)
{
    History& history = History::Get();
    history.redo();

    return 0;
}

static const luaL_Reg history_funcs[] = {
    { "start", history_start },
    { "clear", history_clear },
    { "noteChanged", history_noteChanged },
    { "canUndo", history_canUndo },
    { "canRedo", history_canRedo },
    { "undo", history_undo },
    { "redo", history_redo },
    { NULL, NULL }
};

int luhxopen_history(lua_State* L)
{
    luhx_makemodule(L, history_funcs);
    lua_setreadonly(L, -1, true);

    return 1;
}
