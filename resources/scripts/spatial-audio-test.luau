local schedule = require("@phoenix/schedule")
local world = require("@phoenix/world")
local ecs = require("@phoenix/ecs")

local mesh = world:entity()
local sound = world:entity()

world:set(mesh, ecs.Mesh, {
    asset = "phoenix://meshes/Cube",
    material = "phoenix://materials/Smooth.mtl",
    opacity = 1,
    tint = Color.new(1, 1, 1)
})

world:set(sound, ecs.Sound, {
    asset = "sounds/deltarune_rudebuster.mp3",
    playing = true,
    loops = true,
    position = 0,
    volume = 1,
    pitch = 1,
    length = 0
})

schedule.frame(function()
    local transform = Matrix.translated(math.sin(os.clock()) * 5, 0, math.cos(os.clock()) * 5)
    world:set(mesh, ecs.Transform, transform)
    world:set(sound, ecs.Transform, transform)
end)
