local world = require("@phoenix/world")
world:delete(world:camera())
world:setCamera(world:entity())
