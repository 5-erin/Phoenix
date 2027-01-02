-- stages/ProjectEditing.luau, 29/05/2026
local ProjectEditing = {}

local profiler = require("@phoenix/profiler")
local window = require("@phoenix/window")
local scripting = require("@phoenix/scripting")
local tools = require("@phoenix/tools")
local scene = require("@phoenix/scene")
local world = require("@phoenix/world")
local json = require("@phoenix/json")
local log = require("@phoenix/log")
local ecs = require("@phoenix/ecs")
local fs = require("@phoenix/fs")

local EditorCameraTransform = require("@ed/EditorCameraTransform")
local Configuration = require("@ed/Configuration")
local ErrorMessage = require("@ed/ErrorMessage")
local Preferences = require("@ed/Preferences")
local CoreTools = require("@ed/CoreTools")
local CommonUI = require("@ed/CommonUI")
local Reimport = require("@ed/Reimport")
local Output = require("@ed/Output")
local State = require("@ed/State")
local Types = require("@ed/Types")

local ProjectClosedByDataModelConnection = nil
local LastSelectedInEditMode = {}
local EditorCam = world:camera()

local VisualizationsChangedConnections: { [GameObject]: {
    read Moved: EventConnection?,
    read WorkspaceChanged: EventConnection?,
} } = {}
local NewCameraCreatedConnection: EventConnection? = nil

type ScriptBreakpoints = { [number]: tools.Breakpoint? }
local Breakpoints: { [string]: ScriptBreakpoints? } = {}

ProjectEditing.Breakpoints = Breakpoints

type BreakpointsData = { File: string, Breakpoints: { tools.Breakpoint }? }

local function valuesOf<I, V>(t: { read [I]: V? }): { V }
    local values = {}

    for _, v in t do
        table.insert(values, v)
    end

    return values
end

tools.onBreakpointUpdated(function(file, breakpoint)
    local breakpointsForScript: ScriptBreakpoints = Breakpoints[file] or {}

    if not Breakpoints[file] then
        Breakpoints[file] = breakpointsForScript
    end

    breakpointsForScript[breakpoint.line] = breakpoint

    if State.CurrentStage == "ProjectPlaying" then
        local realLine = scripting.setBreakpoint(Configuration.PlaytestVMName, file, breakpoint.line, breakpoint.enabled or breakpoint.conditionEnabled)

        if realLine == -1 then
            log.warn(`Failed to apply breakpoint { file }:{ breakpoint.line }`)

        elseif breakpoint.line ~= realLine then
            breakpointsForScript[breakpoint.line] = nil
            breakpointsForScript[realLine] = breakpoint
            breakpoint.line = realLine;
        end
    end

    tools.setVisualBreakpoints(file, valuesOf(breakpointsForScript))
end)

tools.onBreakpointRemoved(function(file, line)
    local breakpointsForScript: { [number]: tools.Breakpoint? }? = Breakpoints[file]

    if breakpointsForScript then
        if breakpointsForScript[line] then
            breakpointsForScript[line] = nil
        end
    else
        breakpointsForScript = {}
        Breakpoints[file] = {}
    end

    assert(breakpointsForScript)

    if State.CurrentStage == "ProjectPlaying" then
        local realLine = scripting.setBreakpoint(Configuration.PlaytestVMName, file, line, false)

        if realLine == -1 then
            log.warn(`Breakpoint { file }:{ line } not present at removal`)
        else
            if breakpointsForScript[realLine] then
                breakpointsForScript[realLine] = nil
            end
        end
    end

    tools.setVisualBreakpoints(file, valuesOf(breakpointsForScript or {}))
end)

local function makeVisualizerForObject(Object: GameObject, Visualization: GameObject & EcTransform)
    -- TODO luau cast
    local vis = Visualization:Duplicate() :: GameObject & EcTransform
    vis.Parent = CoreTools.VisualizationsContainer

    local conns = {}
    VisualizationsChangedConnections[Object] = conns

    if Object:HasComponent("Transform") then
        local t = Object :: EcTransform
        vis.Transform = t.Transform

        conns.Moved = t.OnScriptMoved:Connect(function(_, New)
            vis.Transform = New
            vis.Enabled = Object:HasComponent("Transform")
        end)
    end

    conns.WorkspaceChanged = Object.OnWorkspaceChanged:Connect(function(_, Current)
        vis.Enabled = Current == State.Project.Workspace
    end)

    CoreTools.VisualizationTargets[vis] = Object
end

function ProjectEditing.Enter(PreviousStage: Types.Stage)
    assert(State.Project.World)

    tools.setExplorerWorld(State.Project.World)
    Engine:BindDataModel(State.Project.World, { Rendered = true, Simulated = false })
    CoreTools.VisualizationsContainer.Enabled = true

    for vis, _ in CoreTools.VisualizationTargets do
        vis:Destroy()
    end

    table.clear(CoreTools.VisualizationTargets)

    for _, conns in VisualizationsChangedConnections do
        if conns.WorkspaceChanged then
            conns.WorkspaceChanged:Disconnect()
        end

        if conns.Moved then
            conns.Moved:Disconnect()
        end
    end

    table.clear(VisualizationsChangedConnections)

    if PreviousStage == "SelectProject" then
        EditorCameraTransform.Load(EditorCam)

        for icon, fstype in fs.listdir("@_etextures/editor-icons") do
            if fstype == "f" and icon:find(".png") then
                AssetManager:QueueLoadTexture(icon, false)
            end
        end

        Reimport.CheckAll()

        ProjectClosedByDataModelConnection = State.Project.DataModel.Closing:Connect(function()
            assert(ProjectClosedByDataModelConnection)

            ProjectClosedByDataModelConnection:Disconnect()
            ProjectClosedByDataModelConnection = nil
            State.ChangeStageTo("SelectProject")
        end)

        for _, name in Preferences.DevToolsOpen do
            if table.find(tools.names, name) then -- TODO.
                tools.setOpen(name :: tools.Tool, true)
            end
        end

        local edFile = json.parse(fs.read("@project/phoenix.editor") :: string) :: { [string]: JsonEncodable }

        if edFile.OpenDocuments then
            for _, doc in edFile.OpenDocuments :: { string } do
                tools.editTextFile(doc, 1, false)
            end
        end

        if edFile.Breakpoints then
            for _, breakpointsInfo in edFile.Breakpoints :: { BreakpointsData } do
                tools.setVisualBreakpoints(breakpointsInfo.File, assert(breakpointsInfo.Breakpoints))

                local dictionary = {}
                for _, bp in breakpointsInfo.Breakpoints do
                    dictionary[bp.line] = bp
                end

                Breakpoints[breakpointsInfo.File] = dictionary
            end
        end

    elseif PreviousStage == "ProjectPlaying" then
        tools.setExplorerSelections(LastSelectedInEditMode)
        table.clear(LastSelectedInEditMode)
    end

    for _, g in Collections:GetObjectsWithComponent("Camera", State.Project.DataModel) do
        -- TODO luau inferring `g` as `*error-type*`
        -- TODO luau cast https://github.com/luau-lang/luau/issues/2456
        --local cam: GameObject & EcTransform = CoreTools.CameraModel:Duplicate() :: any
        makeVisualizerForObject(g, CoreTools.CameraModel)
    end

    NewCameraCreatedConnection = Collections:GetComponentCreatedSignal("Camera", State.Project.DataModel):Connect(function(Camera)
        makeVisualizerForObject(Camera, CoreTools.CameraModel)
    end)

    return nil
end

function ProjectEditing.Render(DeltaTime: number)
    profiler.zoneBegin()

    CommonUI.RenderMainMenuBar(DeltaTime)
    CommonUI.RenderViewport(DeltaTime)
    CoreTools.Update(State.Project, Preferences, State.ViewportRenderPosition, State.ViewportRenderSize, DeltaTime)

    if (os.clock() - State.LastAutosaved) / 60 > Preferences.AutosaveInterval then
        State:SaveProject()
        print("Autosaved")
        State.LastAutosaved = os.clock()
    end

    for vis, _ in CoreTools.VisualizationTargets do
        if vis == CoreTools.HoveringOverCamera or not vis:HasComponent("Transform") then
            continue
        end

        local camTrans = world:find(EditorCam, ecs.Transform)

        if not camTrans then
            break
        end

        local transparency = math.clamp(0.5 / vector.magnitude(vis.Transform.Translation - camTrans.Translation)^4, 0, 1)

        for _, g in vis:GetChildren() do
            if g:HasComponent("Mesh") then
                local m = g :: EcMesh
                m.Transparency = transparency
            end
        end
    end

    profiler.zoneEnd()
end

function ProjectEditing.Leave(NextStage: Types.Stage)
    EditorCameraTransform.Save(EditorCam)
    CoreTools.VisualizationsContainer.Enabled = false

    if NextStage == "ProjectPlaying" then
        LastSelectedInEditMode = tools.explorerSelections()
        tools.saveOpenTextFiles()

        if Preferences.ClearOutputOnPlaytest then
            table.clear(Output.Log)
        end

        return
    end

    local openDocuments = tools.allOpenTextFiles()

    local edFile = json.parse(fs.read("@project/phoenix.editor") :: string) :: { [string]: JsonEncodable }
    edFile.OpenDocuments = openDocuments

    local breakpointInfos = edFile.Breakpoints :: { BreakpointsData }?
    if not breakpointInfos then
        breakpointInfos = {} :: { BreakpointsData }
        -- TODO luau cast
        edFile.Breakpoints = breakpointInfos :: { [string]: JsonEncodable }
    end
    assert(breakpointInfos)

    for _, doc in openDocuments do
        local info: BreakpointsData = {
            File = doc,
            Breakpoints = tools.visualBreakpointsOf(doc),
        }

        local hasExisting = false

        for index, existing in breakpointInfos :: { BreakpointsData } do
            if existing.File == doc then
                breakpointInfos[index] = info
                hasExisting = true

                break
            end
        end

        if not hasExisting then
            table.insert(breakpointInfos, info)
        end
    end

    fs.write("@project/phoenix.editor", json.encode(edFile))
    fs.remove("@project/phoenix.lock")

    tools.closeOpenTextFiles()

    for _, watcher in Reimport.Watchers do
        assert(watcher)
        watcher.Disconnect()
    end

    table.clear(Reimport.Watchers)

    for o, cs in VisualizationsChangedConnections do
        -- TODO .Connected checks?
        if cs.Moved and cs.Moved.Connected then
            cs.Moved:Disconnect()
        end
        if cs.WorkspaceChanged and cs.WorkspaceChanged.Connected then
            cs.WorkspaceChanged:Disconnect()
        end
    end

    table.clear(VisualizationsChangedConnections)

    for _, g in CoreTools.VisualizationsContainer:GetChildren() do
        g:Destroy()
    end

    table.clear(CoreTools.VisualizationTargets)

    if NewCameraCreatedConnection then
        NewCameraCreatedConnection:Disconnect()
        NewCameraCreatedConnection = nil
    end

    tools.setExplorerWorld(world)
    CommonUI.SaveSettings()

    assert(State.Project.World)
    if not Preferences.ClosingProjectSaveRequiresConfirmation
        or window.showMessage("Save?", "Save world before closing the current project?", "yesno", "question", 1) == 1
    then
        State:SaveProject()
    end

    Engine:UnbindDataModel(State.Project.World)
    scripting.closeVM(Configuration.GameEditingVMName)

    State.Project.Name = "Should not be visible"
    State.Project.IsTempPath = true
    State.Project.World = nil
end

return ProjectEditing
