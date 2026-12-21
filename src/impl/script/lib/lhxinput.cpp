// lhxinput.cpp, 20/12/2026
#include <imgui_internal.h>
#include <lualib.h>

#include "script/luhx.hpp"
#include "DeveloperTools.hpp"
#include "UserInput.hpp"
#include "Engine.hpp"

static GLFWcursor* DevCursor = nullptr;
static int DevCursorId = GLFW_ARROW_CURSOR;

static bool keyboardSunk()
{
    return UserInput::ShouldIgnoreUIInputSinking() ? false : (GImGui && ImGui::GetIO().WantCaptureKeyboard) || DeveloperTools::FocusedOnTextDocument;
}

static bool mouseSunk()
{
    return UserInput::ShouldIgnoreUIInputSinking() ? false : (GImGui && ImGui::GetIO().WantCaptureMouse);
}

static int input_isKeyPressed(lua_State* L)
{
    lua_pushboolean(L, !keyboardSunk() && UserInput::IsKeyDown(luaL_checkinteger(L, 1)));
    return 1;
}

static int input_isMouseButtonPressed(lua_State* L)
{
    lua_pushboolean(L, !mouseSunk() && UserInput::IsMouseButtonDown(luaL_checkinteger(L, 1)));
    return 1;
}


static int input_isKeyboardSunk(lua_State* L)
{
    lua_pushboolean(L, keyboardSunk());
    return 1;
}

static int input_isMouseSunk(lua_State* L)
{
    lua_pushboolean(L, mouseSunk());
    return 1;
}

static int input_onKeyEvent(lua_State* L)
{
    // TODO.

    lua_pushcfunction(
        L,
        [](lua_State* L)
        {
            return 0;
        },
        "disconnect"
    );

    return 1;
}

static int input_onMouseEvent(lua_State* L)
{
    // TODO.

    lua_pushcfunction(
        L,
        [](lua_State* L)
        {
            return 0;
        },
        "disconnect"
    );

    return 1;
}

static int input_onScroll(lua_State* L)
{
    // TODO.

    lua_pushcfunction(
        L,
        [](lua_State* L)
        {
            return 0;
        },
        "disconnect"
    );

    return 1;
}

static int input_cursorPosition(lua_State* L)
{
    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(glfwGetCurrentContext(), &x, &y);

    lua_pushvector(L, (float)x, (float)y, 0.f);
    return 1;
}

static int input_viewportInputRect(lua_State* L)
{
    Engine* engine = Engine::Get();

    if (engine->OverrideDefaultViewportInputRect)
    {
        lua_pushvector(L, engine->ViewportInputPosition.x, engine->ViewportInputPosition.y, 0.f);
        lua_pushvector(L, engine->OverrideViewportInputSize.x, engine->OverrideViewportInputSize.y, 0.f);
    }
    else
    {
        lua_pushvector(L, 0.f, 0.f, 0.f);
        lua_pushvector(L, (float)engine->WindowSizeX, (float)engine->WindowSizeY, 0.f);
    }

    return 2;
}

static int input_setViewportInputRect(lua_State* L)
{
    const float* viewportPosition = luaL_checkvector(L, 1);
    const float* viewportSize = luaL_checkvector(L, 2);
    Engine* engine = Engine::Get();

    engine->ViewportInputPosition = { viewportPosition[0], viewportPosition[1] };
    engine->OverrideViewportInputSize = { viewportSize[0], viewportSize[1] };
    engine->OverrideDefaultViewportInputRect = true;

    return 0;
}

static int input_resetViewportInputRect(lua_State* L)
{
    Engine* engine = Engine::Get();
    engine->OverrideDefaultViewportInputRect = false;
    engine->ViewportInputPosition = {};

    return 0;
}

static int input_cursorMode(lua_State* L)
{
    lua_pushinteger(L, glfwGetInputMode(glfwGetCurrentContext(), GLFW_CURSOR));
    return 1;
}

static int input_setCursorMode(lua_State* L)
{
    int newMode = luaL_checkinteger(L, 3);

    if (GImGui)
    {
        if (newMode == GLFW_CURSOR_DISABLED)
            ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouse;
        else
            ImGui::GetIO().ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
    }

    glfwSetInputMode(glfwGetCurrentContext(), GLFW_CURSOR, newMode);
    return 0;
}

static int input_cursorIcon(lua_State* L)
{
    lua_pushinteger(L, DevCursorId);
    return 1;
}

static int input_setCursorIcon(lua_State* L)
{
    int cursor = luaL_checkinteger(L, 3);
    if (cursor < GLFW_ARROW_CURSOR || cursor > GLFW_NOT_ALLOWED_CURSOR)
        luaL_error(L, "Invalid cursor '%d'", cursor);

    GLFWwindow* context = glfwGetCurrentContext();
    if (!context)
        return 0;

    if (DevCursor)
        glfwDestroyCursor(DevCursor);

    DevCursor = glfwCreateStandardCursor(cursor);
    glfwSetCursor(context, DevCursor);
    DevCursorId = cursor;
    glfwPollEvents(); // update cursor for the OS if we decide to do some heavy work right after this that doesn't poll events

    return 0;
}

static const luaL_Reg input_funcs[] = {
    { "isKeyPressed", input_isKeyPressed },
    { "isMouseButtonPressed", input_isMouseButtonPressed },
    { "isKeyboardSunk", input_isKeyboardSunk },
    { "isMouseSunk", input_isMouseSunk },
    { "onKeyEvent", input_onKeyEvent },
    { "onMouseEvent", input_onMouseEvent },
    { "onScroll", input_onScroll },
    { "cursorPosition", input_cursorPosition },
    { "cursorMode", input_cursorMode },
    { "setCursorMode", input_setCursorMode },
    { "cursorIcon", input_cursorIcon },
    { "setCursorIcon", input_setCursorIcon },
    { "viewportInputRect", input_viewportInputRect },
    { "setViewportInputRect", input_setViewportInputRect },
    { "resetViewportInputRect", input_resetViewportInputRect },

    { NULL, NULL }
};

int luhxopen_input(lua_State* L)
{
    luhx_makemodule(L, input_funcs);
    lua_setreadonly(L, -1, true);

    return 1;
}
