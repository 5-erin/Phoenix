// lhxscripting.cpp, 02/01/2026
#include <lualib.h>

#include "script/luhx.hpp"
#include "script/ScriptEngine.hpp"
#include "Utilities.hpp"
#include "Log.hpp"

static int scripting_compile(lua_State* L)
{
    std::string_view code = luhx_checkstring(L, 1);
    int optLevel = luaL_optinteger(L, 2, 1);
    int debugLevel = luaL_optinteger(L, 3, 1);

    std::string bytecode = ScriptEngine::CompileBytecode(code, optLevel, debugLevel);

    void* buffer = lua_newbuffer(L, bytecode.size());
    memcpy(buffer, bytecode.data(), bytecode.size());

    return 1;
}

static int scripting_createVM(lua_State* L)
{
    std::string_view name = luhx_checkstring(L, 1);

    ScriptEngine* scriptEngine = ScriptEngine::Get();
    scriptEngine->RegisterNewVM(std::string(name));

    return 0;
}

static int scripting_closeVM(lua_State* L)
{
    std::string_view name = luhx_checkstring(L, 1);

    ScriptEngine* scriptEngine = ScriptEngine::Get();

    const auto& it = scriptEngine->VMs.find(name);
    if (it == scriptEngine->VMs.end())
        luaL_error(L, "Invalid VM '%s'", name.data());

    it->second->Close();
    return 0;
}

static int scripting_run(lua_State* L)
{
    std::string_view vm = luhx_checkstring(L, 1);
    std::string_view code = luhx_checkstring(L, 2);
    std::string_view chunkName = luhx_optstring(L, 3, code);

    ScriptEngine* scriptEngine = ScriptEngine::Get();

    const auto& it = scriptEngine->VMs.find(vm);
    if (it == scriptEngine->VMs.end())
        luaL_error(L, "Invalid VM '%s'", vm.data());

    const ScriptEngine::LuauVM& lvm = *it->second;

    Logging::ScopedContext sc = Logging::Context{ .ContextExtraTags = std::format("SourceChunkName:{}", chunkName) };

    ScriptEngine::StateUserdata* vmud = (ScriptEngine::StateUserdata*)lua_getthreaddata(lvm.MainThread);
    vmud->LastResumed = GetRunningTime(); // should do this before `luaL_sandboxthread` because that can trigger GC

    lua_State* ML = lua_newthread(lvm.MainThread);
    luaL_sandboxthread(ML);

    if (ScriptEngine::CompileAndLoad(ML, code, std::string(chunkName)) == 0)
    {
        int result = ScriptEngine::Resume(ML, ML, 0);
        const char* err = nullptr;

        if (result == LUA_ERRERR || result == LUA_ERRRUN || result == LUA_ERRMEM)
        {
            err = lua_tostring(ML, -1); // metatable check in `luaL_tolstring` can trigger an assertion `lua_getmetatable` `api_incr_top`
            if (!err)
                err = "unknown error";
            Log.Error(err);
        }

        const char* const ResultToMessage[] = {
            "ok",
            "yield",
            nullptr,
            nullptr,
            nullptr,
            nullptr,
            "break"
        };

        std::string message;
        if (const char* mes = ResultToMessage[result])
            message = mes;
        else
            message = err;

        lua_pop(lvm.MainThread, 1); // pop off ML

        lua_pushboolean(L, result == LUA_OK);
        lua_pushlstring(L, message.data(), message.size());
    }
    else
    {
        std::string message = lua_tostring(ML, -1);
        lua_pop(lvm.MainThread, 1); // pop off ML

        Log.Error(message);
        lua_pushboolean(L, false);
        lua_pushlstring(L, message.data(), message.size());
    }

    return 2;
}

static int scripting_setAllowedExecutionTime(lua_State* L)
{
    std::string_view vm = luhx_checkstring(L, 1);
    double time = luaL_checknumber(L, 2);

    ScriptEngine* scriptEngine = ScriptEngine::Get();

    const auto& vmit = scriptEngine->VMs.find(vm);
    ScriptEngine::LuauVM* lvm = nullptr;

    if (vmit == scriptEngine->VMs.end())
        luaL_error(L, "Invalid VM '%s'", vm.data());
    else
        lvm = vmit->second;

    ScriptEngine::StateUserdata* vmud = (ScriptEngine::StateUserdata*)lua_getthreaddata(lvm->MainThread);
    vmud->AllowedExecutionTime = time;

    return 0;
}

static int scripting_detachDebugger(lua_State* L)
{
    std::string_view vm = luhx_checkstring(L, 1);

    ScriptEngine* scriptEngine = ScriptEngine::Get();

    if (const auto& it = scriptEngine->VMs.find(vm); it != scriptEngine->VMs.end())
    {
        ScriptEngine::StateUserdata* vmud = (ScriptEngine::StateUserdata*)lua_getthreaddata(it->second->MainThread);
        vmud->DebuggerAttached = false;

        lua_Callbacks* cb = lua_callbacks(it->second->MainThread);
        cb->debugprotectederror = nullptr;
        cb->debuginterrupt = nullptr;
        cb->debugbreak = nullptr;
        cb->debugstep = nullptr;
    }
    else
    {
        luaL_error(L, "Invalid VM '%s'", vm.data());
    }

    return 0;
}

static int scripting_setBreakpoint(lua_State* L)
{
    std::string_view vm = luhx_checkstring(L, 1);
    std::string_view file = luhx_checkstring(L, 2);
    int line = luaL_checkinteger(L, 3);
    bool enabled = luaL_checkboolean(L, 4);

    ScriptEngine* scriptEngine = ScriptEngine::Get();
    int actualLine = scriptEngine->SetScriptBreakpoint(
        vm,
        std::string(file),
        line,
        enabled
    );

    lua_pushinteger(L, actualLine);
    return 1;
}

static int scripting_onBreakpointMoved(lua_State* L)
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

static const luaL_Reg scripting_funcs[] = {
    { "compile", scripting_compile },
    { "createVM", scripting_createVM },
    { "closeVM", scripting_closeVM },
    { "run", scripting_run },
    { "setAllowedExecutionTime", scripting_setAllowedExecutionTime },
    { "detachDebugger", scripting_detachDebugger },

    { "setBreakpoint", scripting_setBreakpoint },
    { "onBreakpointMoved", scripting_onBreakpointMoved },
    { NULL, NULL }
};

int luhxopen_scripting(lua_State* L)
{
    luhx_makemodule(L, scripting_funcs);
    lua_setreadonly(L, -1, true);

    return 1;
}
