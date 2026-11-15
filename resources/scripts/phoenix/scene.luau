-- This file is manually written.

local ecs = require("@phoenix/ecs")

--- The scene.
type scene = {
    --- The current camera. This should have a Camera and Transform component, otherwise it has no effect.
    camera: ecs.ReadId,
}

local function load(): scene
    error(`Unreachable.`)
end

return load()
