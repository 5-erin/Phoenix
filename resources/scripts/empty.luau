local world = require("@phoenix/world")
local ecs = require("@phoenix/ecs")

local Hungry = world:component<<boolean>>()

local yngya = world:entity()
local lambert = world:entity()

world:set(lambert, Hungry, true)
world:add(lambert, ecs.pair(ecs.ChildOf, yngya))

-- world:delete(yngya)

for e, h in world:query(Hungry) do
    print(`{ e }: { h }`)
end
