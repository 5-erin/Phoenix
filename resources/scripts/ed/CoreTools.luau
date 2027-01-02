local profiler = require("@phoenix/profiler")
local imgui = require("@phoenix/imgui")
local input = require("@phoenix/input")
local scene = require("@phoenix/scene")
local world = require("@phoenix/world")
local tools = require("@phoenix/tools")
local ecs = require("@phoenix/ecs")
local log = require("@phoenix/log")

local fs = require("@std/fs")

local CoreTools = {}
CoreTools.HoveringOverCamera = nil :: ecs.Entity?
CoreTools.VisualizationsContainer = world:entity()
CoreTools.VisualizationTargets = {} :: { [ecs.Entity]: ecs.Entity }

local cam = assert(scene.deserialize(world, fs.readFileToString("./resources/scenes/camera.hxscene")))[1]
CoreTools.CameraModel = assert(cam)

local Types = require("./Types")

local GizmoActive = true
local GizmoMode = 1
local GizmoMoveIncrement = 0.5

local GizmoContainer = world:entity()
local GizmoPrevTarget: ecs.Entity? = nil
local GizmoPrevTargetTransform = Matrix.identity
local GizmoPieceToDirection: { [ecs.Entity]: vector } = {}
local ShadowMeshes = {}

local MoveGizmo = assert(scene.deserialize(world, fs.readFileToString("./resources/scenes/movegizmo.hxscene")))[1]
assert(MoveGizmo)

local ScaleGizmo = assert(scene.deserialize(world, fs.readFileToString("./resources/scenes/scalegizmo.hxscene")))[1]
assert(ScaleGizmo)

local Axes = {
    X = vector.create(1, 0, 0),
    Y = vector.create(0, 1, 0),
    Z = vector.create(0, 0, 1)
}

for _, gizmo in { MoveGizmo, ScaleGizmo } do
    for _, axis in { "X", "Y", "Z" } do
        local group = world:lookup(axis, gizmo)
        assert(group)

        local clickable = world:lookup("Clickable", group)
        assert(clickable and world:get(clickable, ecs.Transform) --[[ and world:get(clickable, ecs.RigidBody) ]])

        GizmoPieceToDirection[clickable] = Axes[axis]
        GizmoPieceToDirection[group] = Axes[axis]
    end

    for _, d in world:childrenOf(gizmo) do
        if local mesh = world:find(d, ecs.Mesh) then
            local shadow = mesh:Duplicate()
            shadow.Name ..= "_Shadow"
            ShadowMeshes[shadow] = mesh

            world:get(shadow, ecs.Mesh).opacity = 0.5
            world:add(shadow, ecs.pair(ecs.ChildOf, gizmo))
        end
    end

    world:add(gizmo, ecs.pair(ecs.ChildOf, GizmoContainer))
end

-- MoveGizmo.Enabled = true
-- ScaleGizmo.Enabled = false
world:set(GizmoContainer, ecs.Name, "GizmoContainer")

local DefaultCameraModelColors: { [string]: Color } = {}

for _, g in world:childrenOf(CoreTools.CameraModel) do
    if local mesh = world:find(g, ecs.Mesh) then
        DefaultCameraModelColors[world:get(g, ecs.Name)] = mesh.tint
    end
end

function CoreTools.SetGizmoMode(Mode: number)
    GizmoMode = Mode
    -- MoveGizmo.Enabled = Mode == 1
    -- ScaleGizmo.Enabled = Mode == 2
end

function CoreTools.RenderControls(TabButtonControl: (string, string, boolean?, boolean?, string?, string?) -> boolean)
    if TabButtonControl("Gizmo", "@_etextures/editor-icons/Transform.png", true, GizmoActive) then
		GizmoActive = not GizmoActive
	end

	imgui.sameline()
    imgui.setnextitemwidth(80)
    local s = imgui.cursorposition()

	local gizmoMode, changed = imgui.combo("Gizmo", { "Move", "Scale" }, GizmoMode)

    if changed then
        CoreTools.SetGizmoMode(gizmoMode)
    end

    imgui.setcursorposition(s.x, s.y + 24)
    imgui.setnextitemwidth(80)
    GizmoMoveIncrement = imgui.inputnumber("Move Increment", GizmoMoveIncrement)
end

local PrevGizmoActive = GizmoActive

function CoreTools.OnEditorStageChanged(NewStage)
    if NewStage == "ProjectPlaying" then
        PrevGizmoActive = GizmoActive
        GizmoActive = false

    elseif NewStage == "ProjectEditing" then
        GizmoActive = PrevGizmoActive
    end
end

local PrevDragMousePos: vector? = nil
local IsSurfaceDragging = false
local IsGizmoDragging = false
local GizmoDragAxis = vector.zero
local GizmoDragHandle: ecs.Entity? = nil
local GizmoDragStartWorldPoint = nil
local GizmoDragStartObjectPosition = nil
local GizmoDragStartTransform = nil
local GizmoDragStartSize = vector.one
local GizmoDragPlaneNormal = nil
local BeganSurfaceDragAction: number? = nil
local BeganGizmoDragAction: number? = nil
local PrevCamPos = if local trans = world:find(world:camera(), ecs.Transform) then trans.Translation else vector.zero

local function roundTo(n: number, x: number): number
    return math.round(n / x) * x
end

local function resetGizmo()
    -- GizmoContainer.Parent = nil
    GizmoPrevTarget = nil
    GizmoPrevTargetTransform = Matrix.identity
    PrevDragMousePos = nil
    GizmoDragStartWorldPoint = nil
    GizmoDragStartObjectPosition = nil
    GizmoDragPlaneNormal = nil
    GizmoDragStartTransform = nil
end

function rayPlaneIntersect(rayOrigin: vector, rayDir: vector, planePoint: vector, planeNormal: vector): vector?
    local denom = vector.dot(rayDir, planeNormal)
    if math.abs(denom) < 1e-6 then
        return nil
    end

    local t = vector.dot(planePoint - rayOrigin, planeNormal) / denom
    if t < 0 then
        return nil
    end

    return rayOrigin + rayDir * t
end

local function findDxDyToKeepOnScreen(Point: vector, ViewportRenderPosition: vector, ViewportRenderSize: vector): (number, number)
    local screenPos = Workspace:WorldToScreenPoint(Point) - ViewportRenderPosition

    local margin = 120
    local width = ViewportRenderSize.x
    local height = ViewportRenderSize.y

    local dx = 0
    local dy = 0

    if screenPos.x < margin then
        dx = -(margin - screenPos.x) / margin
    elseif screenPos.x > width - margin then
        dx = (screenPos.x - (width - margin)) / margin
    end

    if screenPos.y < margin then
        dy = -(margin - screenPos.y) / margin
    elseif screenPos.y > height - margin then
        dy = (screenPos.y - (height - margin)) / margin
    end

    return dx, dy
end

local function keepGizmoInView(target: ecs.Entity, ViewportRenderPosition: vector, ViewportRenderSize: vector, DeltaTime: number)
    assert(GizmoDragHandle)

    local camTrans = world:find(world:camera(), ecs.Transform)

    if not camTrans then
        return
    end

    local orbitSpeed = math.rad(15) -- degrees/sec
    local dx, dy = 0, 0
    local targetTrans = world:get(target, ecs.Transform)

    for _, v in GizmoPieceToDirection do
        local tdx, tdy = findDxDyToKeepOnScreen(v / 2 + targetTrans.Translation, ViewportRenderPosition, ViewportRenderSize)

        if math.abs(tdx) > math.abs(dx) then
            dx = tdx
        end
        if math.abs(tdy) > math.abs(dy) then
            dy = tdy
        end
    end

    camTrans *= Matrix.rotated(-dy * orbitSpeed * DeltaTime, -dx * orbitSpeed * DeltaTime, 0)
    camTrans *= Matrix.rotated(0, 0, -camTrans:ExtractAngles().z)

    if dx ~= 0 or dy ~= 0 then
        GizmoDragStartObjectPosition = targetTrans.Translation
    end

    -- local axisLocal = assert(GizmoPieceToDirection[GizmoDragHandle])
    -- local rotOnly = target.Transform - target.Transform.Position
    -- local axisWorld = vector.normalize(rotOnly * axisLocal)
    -- GizmoDragPlaneNormal = vector.normalize(vector.cross(axisWorld, cam.Transform.Forward))

    world:set(world:camera(), ecs.Transform, camTrans)
end

local function update(Project: Types.Project, EditorPreferences, ViewportRenderPosition: vector, ViewportRenderSize: vector, DeltaTime: number)
    local camTrans = world:find(world:camera(), ecs.Transform)

    if not camTrans then
        return
    end

    local selections = tools.explorerSelections()
    local target = selections[1]

    if IsSurfaceDragging or IsGizmoDragging then
        if GizmoPrevTarget and (not target or target ~= GizmoPrevTarget) then
            tools.setExplorerSelections({ GizmoPrevTarget })
            target = GizmoPrevTarget
        end
    end

    local targetTrans = world:get(target, ecs.Transform)

    local tryingToInteract = input.isMouseButtonPressed(Enum.MouseButton.Left)

    local camPos = camTrans.Translation
    local cpos = input.cursorPosition()

    local mouseVector = Workspace:ScreenPointToVector(cpos, 1000)

    local cameraHit = if not IsSurfaceDragging and not IsGizmoDragging
                        then Workspace:Raycast(camPos, mouseVector, { CoreTools.VisualizationsContainer }, false)
                        else nil
    local camObj = if cameraHit then assert(cameraHit.Object.Parent) else nil
    local camHitDistance = if cameraHit then vector.magnitude(cameraHit.Position - camPos) else math.huge

    if cameraHit and CoreTools.HoveringOverCamera ~= camObj and camObj then
        local hidden = vector.magnitude(camPos - camObj.Transform.Translation) < 0.5

        for _, g in camObj:GetChildren() do
            if local m = world:find(g, ecs.Mesh) then
                m.material = "@_editres/materials/unlit.mtl"
                m.tint = Color.new(1, 1, 1)

                if hidden then
                    m.opacity = 0
                elseif g.Name:find("I") then
                    m.opacity = 0.5
                end
            end
        end

        if CoreTools.HoveringOverCamera then
            for _, g in world:childrenOf(CoreTools.HoveringOverCamera) do
                if local m = world:find(g, ecs.Mesh) then
                    m.material = "./resources/materials/Smooth.mtl"
                    m.tint = DefaultCameraModelColors[world:get(g, ecs.Name)]
                end
            end
        end
    elseif not cameraHit and CoreTools.HoveringOverCamera then
        for _, g in world:childrenOf(CoreTools.HoveringOverCamera) do
            if local m = world:find(g, ecs.Mesh) then
                m.material = "./resources/materials/Smooth.mtl"
                m.tint = DefaultCameraModelColors[world:get(g, ecs.Name)]
            end
        end
    end

    if camObj and tryingToInteract then
        tools.setExplorerSelections({ assert(CoreTools.VisualizationTargets[camObj]) })
    end

    CoreTools.HoveringOverCamera = camObj

    if not target or target == world:camera() then
        resetGizmo()
        return
    end

    if input.isKeyPressed(Enum.Key.F) then
        local size = targetTrans.Scale
        local pos = targetTrans.Translation - (camTrans.Forward * math.max(size.x, size.y, size.z) * 1.5)
        camTrans = world:set(world:camera(), ecs.Transform, Matrix.lookAt(pos, targetTrans.Translation))
    end

    local gizmoHit = if tryingToInteract
                        then Workspace:Raycast(camPos, mouseVector, { if GizmoMode == 1 then MoveGizmo else ScaleGizmo }, false)
                        else nil

    if tryingToInteract and not IsGizmoDragging and not gizmoHit then
        local worldHit = Project.Workspace:Raycast(camPos, mouseVector, if IsSurfaceDragging then { target } else {})

        if worldHit and (not camObj or vector.magnitude(worldHit.Position - camTrans.Translation) < camHitDistance) and (IsSurfaceDragging or worldHit.Object == target) then
            assert(worldHit)

            if not IsSurfaceDragging then
                PrevDragMousePos = cpos
            end

            if PrevDragMousePos ~= cpos then
                if not BeganSurfaceDragAction then
                    BeganSurfaceDragAction = History:TryBeginAction("SurfaceDrag")
                end

                world:set(target, ecs.Transform, Matrix.translated(worldHit.Position + worldHit.Normal * targetTrans.Scale / 2))
            end

            IsSurfaceDragging = true
        end
    else
        IsSurfaceDragging = false

        if BeganSurfaceDragAction then
            History:FinishAction(BeganSurfaceDragAction)
            BeganSurfaceDragAction = nil
        end
    end

    if IsSurfaceDragging then
        -- GizmoContainer.Parent = nil
    else
        -- GizmoContainer.Parent = Workspace
    end

    if not GizmoActive then
        resetGizmo()
        return
    end

    if target ~= GizmoPrevTarget or targetTrans ~= GizmoPrevTargetTransform or camTrans.Translation ~= PrevCamPos then
        local scale = vector.one * vector.magnitude(camTrans.Translation - targetTrans.Translation) * math.rad(world:get(cam, ecs.Camera).fieldOfView) / 20
        local gtrans = Matrix.translated(targetTrans.Translation) * Matrix.rotated(targetTrans:ExtractAngles()) * Matrix.scaled(vector.clamp(scale, vector.zero, vector.one * 1000))

        world:set(GizmoContainer, ecs.Transform, gtrans)
        PrevCamPos = camTrans.Translation
    end

    GizmoPrevTarget = target
    GizmoPrevTargetTransform = targetTrans

    if tryingToInteract then
        if not IsGizmoDragging and gizmoHit and vector.magnitude(gizmoHit.Position - camTrans.Translation) < camHitDistance then
            local hit = gizmoHit.Object
            PrevDragMousePos = cpos

            local axisLocal = assert(GizmoPieceToDirection[hit])
            local rotOnly = targetTrans - targetTrans.Translation
            local axisWorld = vector.normalize(rotOnly * axisLocal)

            GizmoDragAxis = assert(GizmoPieceToDirection[hit])
            GizmoDragHandle = assert(hit.Parent):AsComponent("Model")
            assert(GizmoDragHandle)

            GizmoDragStartTransform = targetTrans
            GizmoDragStartObjectPosition = targetTrans.Translation
            GizmoDragStartSize = targetTrans.Scale

            local camForward = camTrans.Forward
            GizmoDragPlaneNormal = vector.normalize(vector.cross(axisWorld, camForward))

            GizmoDragStartWorldPoint = rayPlaneIntersect(camPos, mouseVector, targetTrans.Translation, GizmoDragPlaneNormal)

            for _, d in world:childrenOf(if GizmoMode == 1 then MoveGizmo else ScaleGizmo) do
                if local mesh = world:find(d, ecs.Mesh) then
                    mesh.opacity = 0.2
                end
            end

            GizmoDragHandle.Cylinder.Transparency = 0
            GizmoDragHandle.Cone.Transparency = 0
            IsGizmoDragging = true
        end

    else
        if IsGizmoDragging then
            for _, d in world:childrenOf(if GizmoMode == 1 then MoveGizmo else ScaleGizmo) do
                if local mesh = world:find(d, ecs.Mesh) then
                    mesh.opacity = if ShadowMeshes[mesh] then 0.5 else 1
                end
            end

            IsGizmoDragging = false
        end

        if BeganGizmoDragAction then
            History:FinishAction(BeganGizmoDragAction)
            BeganGizmoDragAction = nil
        end
    end

    local hit = IsGizmoDragging
                and GizmoDragStartObjectPosition
                and GizmoDragPlaneNormal
                and GizmoDragStartWorldPoint
                and rayPlaneIntersect(camPos, mouseVector, GizmoDragStartObjectPosition, GizmoDragPlaneNormal)

    if hit then
        assert(GizmoDragHandle)
        assert(GizmoDragStartWorldPoint)
        assert(GizmoDragStartObjectPosition)
        assert(GizmoDragStartTransform)

        local delta = hit - GizmoDragStartWorldPoint
        local projected = vector.dot(delta, GizmoDragAxis)
        local amount = roundTo(projected, GizmoMoveIncrement)
        local move = GizmoDragAxis * amount

        if vector.magnitude(move) > 0 and not BeganGizmoDragAction then
            BeganGizmoDragAction = History:TryBeginAction("GizmoDrag")
        end

        if GizmoMode == 1 then
            world:set(target, ecs.Transform, GizmoDragStartTransform * Matrix.translated(move))
        else
            assert(GizmoPieceToDirection[GizmoDragHandle], GizmoDragHandle:GetFullName())
            local adjust = not input.isKeyPressed(Enum.Key.LeftShift)

            local newSize = GizmoDragStartSize + GizmoPieceToDirection[GizmoDragHandle] * (if adjust then amount else amount * 2) * math.sign(delta.x + delta.y + delta.z)

            if newSize.x > 0 and newSize.y > 0 and newSize.z > 0 then
                if adjust then
                    world:set(target, ecs.Transform, GizmoDragStartTransform * Matrix.translated(move * 0.5))
                end

                world:set(target, ecs.Transform, world:get(target, ecs.Transform):WithScale(newSize))
            end
        end

        PrevDragMousePos = cpos

        if EditorPreferences.KeepGizmoInView then
            keepGizmoInView(target, ViewportRenderPosition, ViewportRenderSize, DeltaTime)
        end
    end
end

function CoreTools.Update(Project: Types.Project, EditorPreferences: { read KeepGizmoInView: boolean }, ViewportRenderPosition: vector, ViewportRenderSize: vector, DeltaTime: number)
    profiler.zoneBegin("CoreTools.Update")

    local success, err = pcall(update, Project, EditorPreferences, ViewportRenderPosition, ViewportRenderSize, DeltaTime)

    profiler.zoneEnd()

    if not success then
        log.warn(tostring(err))
    end
end

return CoreTools
