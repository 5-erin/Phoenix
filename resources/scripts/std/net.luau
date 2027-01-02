--!strict
-- @std/net
-- stdlib for `@lute/net`


--- Options for an HTTP request:
--- - `method`: The HTTP method (e.g. `"GET"`, `"POST"`). Defaults to `"GET"`.
--- - `body`: The request body as a string. If omitted, no body is sent.
--- - `headers`: A table of HTTP headers to include in the request.
--- - `timeout`: Maximum time in seconds for the whole request. If exceeded, the request fails. Defaults to 300.
export type Metadata = {
    read method: string?,
    read body: string?,
    read headers: { read [string]: string }?,
    read timeout: number?,
}
--- An HTTP response, containing status, headers, and body.
export type Response = {
    body: string,
    headers: { [string]: string? },
    status: number,
    ok: boolean,
}

-- `@std/net`
type net = {
    --- Makes an HTTP request to `url` with optional request metadata. Returns the response.
    read request: (url: string, metadata: Metadata?) -> Response,
}

local function load(): net
    error(`Unreachable.`)
end

return load()
