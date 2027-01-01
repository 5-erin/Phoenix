-- ecstest.luau, 16/10/2026
local schedule = require("@phoenix/schedule")
local history = require("@phoenix/history")
local input = require("@phoenix/input")
local imgui = require("@phoenix/imgui")
local scene = require("@phoenix/scene")
local world = require("@phoenix/world")
local ecs = require("@phoenix/ecs")

type function Partial(ty: type)
    assert(ty:is("table"))

    for name, prop in ty:properties() do
        ty:setproperty(name, types.optional(assert(prop.read)))
    end

    return ty
end

local function makeMesh(base: Partial<ecs.Mesh>): ecs.Mesh
    return {
        asset = base.asset or "phoenix://meshes/Cube",
        material = base.material or "phoenix://materials/Smooth.mtl",
        tint = base.tint or Color.new(1, 1, 1),
        opacity = base.opacity or 1,
        castsShadows = base.castsShadows or true,
        culling = base.culling or Enum.FaceCulling.Back,
    }
end

local Likes = world:component()
local Eats = world:component<<{ amount: number }>>()
local Apples = world:entity()

local alice = world:entity()
local bob = world:entity()

world:set(alice, ecs.pair(Eats, Apples), { amount = 10 })
world:set(bob, ecs.pair(Eats, Apples))

world:set(Eats, ecs.Name, "Eats")
world:set(Apples, ecs.Name, "Apples")
world:set(alice, ecs.Name, "alice")
world:set(bob, ecs.Name, "bob")

local Health = world:component<<{ current: number, read max: number }>>()
local Strength = world:component<<number>>()
local Heretic = world:component<<{ attackTime: number, attackDirection: vector, lastAttacked: number, spotted: number }>>()

world:set(Likes, ecs.Name, "Likes")
world:set(Health, ecs.Name, "Health")
world:set(Strength, ecs.Name, "Strength")

local childA = world:entity()
local childB = world:entity()
local descendant = world:entity()
local camera = world:entity()

world:set(childA, ecs.Name, "A")
world:set(childB, ecs.Name, "B")
world:set(descendant, ecs.Name, "descendant")

local floorMesh = world:set(childA, ecs.Mesh, makeMesh{ material = "phoenix://materials/Checkered.mtl" })

world:add(descendant, ecs.pair(ecs.ChildOf, childA))

world:set(childA, ecs.Transform, Matrix.translated(0, -1, 0) * Matrix.scaled(25, 1, 25))
world:set(childB, Strength, 50)
world:set(descendant, Health, { current = 40, max = 50 })

world:add(childA, ecs.pair(Likes, Health))
world:add(childA, ecs.pair(Likes, Strength))

world:set(camera, ecs.Name, "Camera")
world:set(camera, ecs.Transform, Matrix.identity)
world:set(camera, ecs.Camera, { fieldOfView = 90, flycam = false })
world:set(camera, ecs.PointLight, { color = Color.new(1, 1, 1), brightness = 1 })

world:setCamera(camera)

local hitSound = world:set(world:entity(), ecs.Sound, {
    asset = "sounds/hitsound.mp3",
    position = 0,
    volume = 1,
    pitch = 1,
    playing = false,
    loops = false,
    length = 0,
})

local LAMB_SPEED = 4
local DASH_LENGTH = 0.5
local ATTACK_LENGTH = 0.3
local HERETIC_COUNT = 5

local theLamb = world:entity()
world:set(theLamb, ecs.Transform, Matrix.identity)
local lambHealth = world:set(theLamb, Health, { current = 5, max = 5 })
local lambMesh = world:set(theLamb, ecs.Mesh, makeMesh{})
local actionDirection = vector.create(0, 0, -1)
local attackTime = ATTACK_LENGTH
local dashingTime = DASH_LENGTH

for i = 1, HERETIC_COUNT do
    local her = world:entity()
    world:set(her, ecs.Mesh, makeMesh{ tint = Color.new(1, 0, 0) })
    world:set(her, ecs.Transform, Matrix.translated(math.random(-12.5, 12.5), 0, math.random(-12.5, 12.5)))
    world:set(her, Health, { max = 2, current = 2 })
    world:set(her, Heretic, { attackTime = ATTACK_LENGTH, attackDirection = vector.zero, lastAttacked = os.clock(), spotted = 0 })
end

local winScreen = world:entity()
local winMesh = world:set(winScreen, ecs.Mesh, makeMesh{ material = "heretics-defeated" })
world:set(winScreen, ecs.Transform, Matrix.identity)

local ser = scene.serialize(world, { childA })
local deser = scene.deserialize(world, ser)
world:set(deser[1], ecs.Name, "desered")
print(buffer.tostring(ser))

history.start()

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
local selIdx = 1

local function attack()
    local lambWhere = world:get(theLamb, ecs.Transform).Translation

    for e, _, herTrans, herHealth, herMesh in world:query(Heretic, ecs.Transform, Health, ecs.Mesh) do
        local herWhere = herTrans.Translation
        if vector.magnitude(herWhere - lambWhere) < 2.5 and vector.dot(vector.normalize(herWhere - lambWhere), vector.normalize(actionDirection)) > 0 then
            herHealth.current -= 1
            herMesh.tint = Color.new(herMesh.tint.R / 2, herMesh.tint.G / 2, herMesh.tint.B / 2)
            hitSound.playing = true

            if herHealth.current <= 0 then
                world:set(e, ecs.Transform, Matrix.translated(0, 100, 0))
            end
        end
    end
end

local function tickLamb(dt: number)
    local move = vector.zero

    if input.isKeyPressed(Enum.Key.W) then
        move += vector.create(0, 0, -1)
    end

    if input.isKeyPressed(Enum.Key.S) then
        move += vector.create(0, 0, 1)
    end

    if input.isKeyPressed(Enum.Key.A) then
        move += vector.create(-1, 0, 0)
    end

    if input.isKeyPressed(Enum.Key.D) then
        move += vector.create(1, 0, 0)
    end

    if dashingTime >= DASH_LENGTH and attackTime >= ATTACK_LENGTH then
        if move ~= vector.zero then
            actionDirection = move
        end
    end

    if dashingTime >= DASH_LENGTH then
        if input.isKeyPressed(Enum.Key.Space) then
            lambMesh.asset =  "phoenix://meshes/Sphere"
            dashingTime = 0
        end
    else
        dashingTime += dt

        if dashingTime >= DASH_LENGTH then
            lambMesh.asset = "phoenix://meshes/Cube"
        else
            move = actionDirection * 4
        end
    end

    if attackTime >= ATTACK_LENGTH then
        if input.isKeyPressed(Enum.Key.E) then
            lambMesh.asset = "phoenix://meshes/Pyramid"
            attackTime = 0
            attack()
        end
    else
        attackTime += dt

        if attackTime >= ATTACK_LENGTH then
            lambMesh.asset = "phoenix://meshes/Cube"
        else
            move = actionDirection * 0.75
        end
    end

    local lambNow = world:get(theLamb, ecs.Transform) + move * LAMB_SPEED * dt
    world:set(theLamb, ecs.Transform, lambNow)
    world:set(camera, ecs.Transform, Matrix.lookAt(lambNow.Translation + vector.create(0, 5, 5), lambNow.Translation))
end

local won = false
local winTime = 0

local function tickHeretics(dt: number)
    if won or lambHealth.current <= 0 then
        return
    end

    local lambWhere = world:get(theLamb, ecs.Transform).Translation
    local anyAlive = false

    for e, her, herTrans, herHealth, herMesh in world:query(Heretic, ecs.Transform, Health, ecs.Mesh) do
        if herHealth.current <= 0 then
            continue
        end
        anyAlive = true

        local toLamb = lambWhere - herTrans.Translation
        local lambDir = vector.normalize(toLamb)

        if her.attackTime >= ATTACK_LENGTH then
            local distance = vector.magnitude(toLamb)
            if distance < 2 and os.clock() - her.lastAttacked > 1 and her.spotted > 1 then
                her.lastAttacked = os.clock()
                her.attackDirection = lambDir
                her.attackTime = 0
                herMesh.asset = "phoenix://meshes/Pyramid"
                lambHealth.current -= 1

                if lambHealth.current <= 0 then
                    lambMesh.opacity = 0.5
                    floorMesh.tint = Color.new(0.8, 0, 0)
                end

            elseif distance < 5 then
                if distance > 1.5 then
                    world:set(e, ecs.Transform, herTrans + lambDir * LAMB_SPEED * dt)
                end

                her.spotted += dt
            else
                her.spotted = 0
            end
        else
            her.attackTime += dt
            world:set(e, ecs.Transform, herTrans + her.attackDirection * LAMB_SPEED * 0.75 * dt)

            if her.attackTime >= ATTACK_LENGTH then
                herMesh.asset = "phoenix://meshes/Cube"
            end
        end
    end

    if not anyAlive then
        floorMesh.tint = Color.new(0, 1, 0)
        won = true
        winTime = os.clock()
    end
end

schedule.frame(function(dt)
    tickLamb(dt)
    tickHeretics(dt)

    local sinceWon = os.clock() - winTime

    if won and sinceWon < 3 then
        world:set(winScreen, ecs.Transform, world:get(camera, ecs.Transform) * Matrix.translated(0, 0, -math.sin(sinceWon)))
        winMesh.opacity = math.sin(sinceWon / 2)
    else
        world:set(winScreen, ecs.Transform, Matrix.translated(0, 100, 0))
    end

    imgui.begin("Entity report")

    if imgui.button("Undo") then
        if history.canUndo() then
            history.undo()
        else
            print("Can't undo")
        end
    end

    if history.canUndo() then
        imgui.setitemtooltip(`Undo '{ history.current() }'?`)
    else
        imgui.setitemtooltip(history.current())
    end

    imgui.sameline()

    if imgui.button("Redo") then
        if history.canRedo() then
            history.redo()
        else
            print(`Can't redo`)
        end
    end

    if history.canRedo() then
        imgui.setitemtooltip(`{ history.next() } again`)
    else
        imgui.setitemtooltip(history.next())
    end

    local ents = {}
    local index2id = {}
    for e in world:query() do
        local ent = nameOf(e)
        table.insert(ents, ent)

        index2id[#ents] = e
    end

    selIdx = imgui.combo("##list", ents, selIdx)

    sel = index2id[selIdx]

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

            if imgui.itemdeactivatedafteredit() then
                history.noteChanged("Rename", { sel })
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

            local noteChange = false

            imgui.setnextitemwidth(50)
            local x, xChanged = imgui.inputnumber("##x", trans.Translation.x)
            noteChange = noteChange or imgui.itemdeactivatedafteredit()
            imgui.sameline()
            imgui.setnextitemwidth(50)
            local y, yChanged = imgui.inputnumber("##y", trans.Translation.y)
            noteChange = noteChange or imgui.itemdeactivatedafteredit()
            imgui.sameline()
            imgui.setnextitemwidth(50)
            local z, zChanged = imgui.inputnumber("##z", trans.Translation.z)
            noteChange = noteChange or imgui.itemdeactivatedafteredit()

            if xChanged or yChanged or zChanged then
                world:set(sel, ecs.Transform, Matrix.translated(x, y, z))
            end

            if noteChange then
                history.noteChanged("Move", { sel })
            end
        end

        local health = world:find(sel, Health)
        if health then
            imgui.text("Health")
            imgui.indent(20)

            imgui.text("Current:")
            imgui.sameline()
            health.current = imgui.inputnumber("##current", health.current)

            if imgui.itemdeactivatedafteredit() then
                history.noteChanged("Change health", { sel })
            end

            imgui.text(`Max: { health.max }`)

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

            if imgui.itemdeactivatedafteredit() then
                history.noteChanged("Change strength", { sel })
            end
        end

        imgui.popid()
    end

    imgui.endw()
end)
