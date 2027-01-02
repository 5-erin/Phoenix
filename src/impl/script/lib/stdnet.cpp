// stdnet.cpp, 02/01/2026
#include <curl/curl.h>
#include <curl/easy.h>
#include <lualib.h>
#include <format>

#include "script/EmbeddedStd.hpp"
#include "script/luhx.hpp"

struct Response
{
    std::string_view body = "";
    std::unordered_map<std::string_view, std::string> headers;
    int status = -1;
    bool ok = false;
};

static void pushResponse(lua_State* L, const Response& response)
{
    lua_createtable(L, 0, 4);

    lua_pushlstring(L, response.body.data(), response.body.size());
    lua_setfield(L, -2, "body");

    lua_createtable(L, response.headers.size(), 0);

    for (const auto& [ k, v ] : response.headers)
    {
        lua_pushlstring(L, v.data(), v.size());
        lua_setfield(L, -2, k.data());
    }

    lua_setfield(L, -2, "headers");

    lua_pushinteger(L, response.status);
    lua_setfield(L, -2, "status");

    lua_pushboolean(L, response.ok);
    lua_setfield(L, -2, "ok");
}

// https://github.com/luau-lang/lute/blob/ed6e075979b85c4fd91f7648ac9a11a041a89e4c/lute/net/src/net.cpp#L51
static size_t writeFunction(char* ptr, size_t size, size_t nmemb, void* userdata)
{
    std::vector<char>* target = static_cast<std::vector<char>*>(userdata);
    assert(target);

    size_t fullsize = size * nmemb;
    target->insert(target->end(), ptr, ptr + fullsize);
    return fullsize;
}

static int net_request(lua_State* L)
{
    std::string_view url = luhx_checkstring(L, 1);

    CURL* curl = curl_easy_init();

    if (!curl)
    {
        pushResponse(L, { .body = "Failed to initialize Curl" });
        return 1;
    }

    std::vector<char> responseBody;

    curl_easy_setopt(curl, CURLOPT_URL, url.data());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1l);

    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeFunction);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseBody);

    if (!lua_isnoneornil(L, 2))
    {
        luaL_checktype(L, 2, LUA_TTABLE);

        if (lua_getfield(L, 2, "method") != LUA_TNIL)
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, luaL_checkstring(L, -1));
        lua_pop(L, 1);

        if (lua_getfield(L, 2, "headers") != LUA_TNIL)
        {
            curl_slist* headerList = nullptr;

            for (int iter = 0; (iter = lua_rawiter(L, -1, iter)) != -1;)
                headerList = curl_slist_append(headerList, std::format("{}: {}", luaL_checkstring(L, -2), luaL_checkstring(L, -1)).c_str());

            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headerList);
        }
        lua_pop(L, 1);

        if (lua_getfield(L, 2, "body") != LUA_TNIL)
        {
            std::string_view body = luhx_checkstring(L, -1);

            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.data());
            curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, body.size());
        }
        lua_pop(L, 1);

        if (lua_getfield(L, 2, "timeout") != LUA_TNIL)
            curl_easy_setopt(curl, CURLOPT_TIMEOUT, luaL_checknumber(L, -1));
        lua_pop(L, 1);
    }

    CURLcode result = curl_easy_perform(curl);

    if (result != CURLE_OK)
    {
        pushResponse(L, { .body = curl_easy_strerror(result) });
        curl_easy_cleanup(curl);

        return 1;
    }

    int64_t status = -1;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);

    std::unordered_map<std::string_view, std::string> headers;

    curl_header* prev = nullptr;
    curl_header* h = nullptr;

    while ((h = curl_easy_nextheader(curl, CURLH_HEADER, 0, prev)))
    {
        std::string_view name = h->name;
        std::string_view value = h->value;

        if (const auto& it = headers.find(name); it != headers.end())
        {
            it->second.append(", ");
            it->second.append(value);
        }
        else
        {
            headers.insert(std::pair<std::string_view, std::string>(name, value));
        }

        prev = h;
    }

    pushResponse(L, Response{
        .body = std::string_view(responseBody.begin(), responseBody.end()),
        .headers = headers,
        .status = (int)status,
        .ok = status >= 200 && status < 300,
    });

    curl_easy_cleanup(curl);
    return 1;
}

static const luaL_Reg net_funcs[] = {
    { "request", net_request },
    { NULL, NULL }
};

int stdopen_net(lua_State* L)
{
    luhx_makemodule(L, net_funcs);
    lua_setreadonly(L, -1, true);

    return 1;
}
