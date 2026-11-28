-- ecstest.luau, 16/10/2026
local schedule = require("@phoenix/schedule")
local imgui = require("@phoenix/imgui")
local scene = require("@phoenix/scene")
local world = require("@phoenix/world")
local ecs = require("@phoenix/ecs")

local Likes = world:component()

local Health = world:component<<{ Current: number, read Max: number }>>()
local Strength = world:component<<number>>()

world:set(Likes, ecs.Name, "Likes")
world:set(Health, ecs.Name, "Health")
world:set(Strength, ecs.Name, "Strength")

local childA = world:entity()
local childB = world:entity()
local descendant = world:entity()
local camera = world:entity()
local sun = world:entity()

world:set(childA, ecs.Name, "A")
world:set(childB, ecs.Name, "B")
world:set(descendant, ecs.Name, "descendant")

world:set(childA, ecs.Mesh, { asset = "phoenix://meshes/Cube", material = "phoenix://materials/Checkered.mtl", tint = Color.new(1, 0, 0), opacity = 1 })

world:add(descendant, ecs.pair(ecs.ChildOf, childA))

world:set(childA, ecs.Transform, Matrix.translated(0, 1, 0))
world:set(childB, Strength, 50)
world:set(descendant, Health, { Current = 40, Max = 50 })

world:add(childA, ecs.pair(Likes, Health))
world:add(childA, ecs.pair(Likes, Strength))

world:set(camera, ecs.Name, "Camera")
world:set(camera, ecs.Transform, Matrix.identity)
world:set(camera, ecs.Camera, { fieldOfView = 85, flycam = true })
world:set(camera, ecs.PointLight, { color = Color.new(1, 1, 1), brightness = 1 })

world:set(sun, ecs.Name, "Sun")
world:set(sun, ecs.DirectionalLight, { direction = vector.create(0.5, 0.5, 0.5), color = Color.new(251/255, 255/255, 111/255), brightness = 1 })

scene.camera = camera

print("")
print("Names:")

for e, name in world:query(ecs.Name) do
    print(`* {e}: {name}`)
end

local function nameOf(e: ecs.ReadId)
    local name = world:find(e, ecs.Name)
    return name or `({ e })`
end

print("")
print("Non-root:")

for e, _ in world:query(ecs.pair(ecs.ChildOf, ecs.Wildcard)) do
    print(`* {e} = {nameOf(e)}`)
end

print("")
print("All relationships targeting 'A':")

for e, _ in world:query(ecs.pair(ecs.Wildcard, childA)) do
    print(`* {nameOf(e)}`)
end

print("")
print("All things liked by 'A':")

for _, e in world:targetsOf(childA, Likes) do
    print(`* { nameOf(e) }`)
end

local function renderEnt(e: ecs.Id)
    return imgui.button(nameOf(e) .. `##{ e }`)
end

local sel = nil

schedule.frame(function(dt)
    imgui.begin("Entity report")

    for e in world:query() do
        if renderEnt(e) then
            sel = e
        end
    end

    if sel then
        imgui.pushid("dets")
        imgui.separatortext("Details")

        local name = world:find(sel, ecs.Name)
        if name then
            imgui.text("Name")
            imgui.sameline()

            local new, changed = imgui.inputstring("##Name", name)
            if changed then
                world:set(sel, ecs.Name, new)
            end
        end

        local parent = world:find(sel, ecs.ChildOf)
        if parent then
            imgui.text("Parent")
            imgui.sameline()

            if renderEnt(parent) then
                sel = parent
            end
        end

        -- TODO luau
        assert(sel)

        local trans = world:find(sel, ecs.Transform)
        if trans then
            imgui.text("Transform")
            imgui.sameline()

            imgui.setnextitemwidth(50)
            local x, xChanged = imgui.inputnumber("##x", trans.Translation.x)
            imgui.sameline()
            imgui.setnextitemwidth(50)
            local y, yChanged = imgui.inputnumber("##y", trans.Translation.y)
            imgui.sameline()
            imgui.setnextitemwidth(50)
            local z, zChanged = imgui.inputnumber("##z", trans.Translation.z)

            if xChanged or yChanged or zChanged then
                world:set(sel, ecs.Transform, Matrix.translated(x, y, z))
            end
        end

        local health = world:find(sel, Health)
        if health then
            imgui.text("Health")
            imgui.indent(20)

            imgui.text("Current:")
            imgui.sameline()
            health.Current = imgui.inputnumber("##current", health.Current)

            imgui.text(`Max: { health.Max }`)

            imgui.indent(-20)
        end

        local strength = world:find(sel, Strength)
        if strength then
            imgui.text("Strength:")
            imgui.sameline()

            local new, changed = imgui.inputnumber("##strength", strength)
            if changed then
                world:set(sel, Strength, new)
            end
        end

        imgui.popid()
    end

    imgui.endw()
end)
