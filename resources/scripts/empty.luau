local world = require("@phoenix/world")
local ecs = require("@phoenix/ecs")

local Likes = world:entity()
local Girls = world:entity()

local alice = world:entity()

print("2")
world:add(alice, ecs.pair(Likes, Girls))

print("HII")
print(world:targetOf(alice, Likes))
print("bleh")
