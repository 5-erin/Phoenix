-- State.luau, 30/05/2026
local ExternalCodeEditor = require("@ed/ExternalCodeEditor")
local Configuration = require("@ed/Configuration")
local Preferences = require("@ed/Preferences")
local Types = require("@ed/Types")

local version = require("@phoenix/version")
local history = require("@phoenix/history")
local engine = require("@phoenix/engine")
local window = require("@phoenix/window")
local imgui = require("@phoenix/imgui")
local input = require("@phoenix/input")
local json = require("@phoenix/json")
local log = require("@phoenix/log")
local xfs = require("@phoenix/fs")

export type CachedProjectInfo = {
    Name: string,
    EngineVersion: string,
    Created: number,
    Saved: number,
}

type StateType = {
    Project: Types.Project,
    CurrentStage: Types.Stage,
    LastAutosaved: number,
    RecentProjects: { string },
    SavedProjectsCache: { CachedProjectInfo }?,
    PlaytestRestoreState: (GameObject & EcDataModel)?,
    ViewportRenderPosition: vector,
    ViewportRenderSize: vector,

    SaveRecents: (StateType) -> (),
    SaveToRecents: (StateType, string) -> (),
    SaveProject: (StateType) -> (),
    OpenProject: (StateType, ManualPath: string?) -> (),
    CreateNewProject: (StateType, Catch: boolean?) -> (),
    ChangeStageTo: (Types.Stage) -> (),
}

local EditorCam = assert(Workspace.SceneCamera)

EditorCam.UseSimpleController = true
ScriptEngine:SetVMAllowedExecutionTime(_VMNAME, 0)
ScriptEngine:DetachDebuggerFromVM(_VMNAME)

local function saveRecents(State: StateType)
    xfs.write(Configuration.RecentProjectsPath, json.encode(State.RecentProjects))
end

local function saveToRecents(State: StateType, Path: string)
    local oldIndex = nil

    for i, v in State.RecentProjects do
        if v == Path then
            oldIndex = i
            break
        end
    end

    if oldIndex then
        table.remove(State.RecentProjects, oldIndex)
    end
    table.insert(State.RecentProjects, Path)
    saveRecents(State)
end

local function createNewProject_(State: StateType)
    if not xfs.isdirectory(Preferences.ProjectsDirectory) then
        xfs.mkdir(Preferences.ProjectsDirectory)
    end

    local name = "New Project "
    local nameIndex = 1

    while xfs.isdirectory(`{ Preferences.ProjectsDirectory }/{ name .. nameIndex }`) do
        nameIndex += 1

        if nameIndex > 99 then
            error("Tried 99 times to create a project, you need to clean up your Projects folder")
        end
    end

    name = name .. nameIndex
    State.Project.Name = name
    State.Project.IsTempPath = true

    local fullPath = `{ Preferences.ProjectsDirectory }/{ State.Project.Name }`
    xfs.mkdir(fullPath)

    xfs.definealias("project", fullPath)
    xfs.definealias("_projres", "@project/resources")
    xfs.setunqualifiedroot("@project/")

    xfs.write("@project/phoenix.conf", json.encode({
        GameTitle = State.Project.Name,
        ResourcesDirectory = "resources/",
        RootScene = "scenes/root.world",
        Created = {
            Time = os.time(),
            EngineCommit = version.commit,
            EngineVersion = version.readable,
        },
        Saved = {
            EditorBuild = Configuration.EditorBuild,
        },
    }))
    xfs.write("@project/phoenix.editor", "{}")

    xfs.mkdir("@_projres")
    xfs.mkdir("@_projres/materials")
    xfs.mkdir("@_projres/scenes")
    xfs.mkdir("@_projres/sounds")
    xfs.mkdir("@_projres/shaders")
    xfs.mkdir("@_projres/shaders/include")
    xfs.mkdir("@_projres/scripts")
    xfs.mkdir("@_projres/textures")

    xfs.write("@_projres/scripts/Main.luau", "print(\"Hello, World!\")\n")

    for _, v in { "Smooth", "Checkered", "error" } do
        xfs.copy(`@_editres/materials/{v}.mtl`, `@_projres/materials/{v}.mtl`)
    end

    xfs.copy("@_editres/textures/Sky1", "@_projres/textures/Sky1")
    xfs.copy("@_editres/textures/image-placeholder.png", "@_projres/textures/image-placeholder.png")
    xfs.copy(Configuration.GetLogo(), "@project/icon.png")

    local configFile = assert(xfs.read("@_editres/scripts/defaultconfig.luau"))
    local substitutions = 0
    configFile, substitutions = string.gsub(configFile, "__STANDARD__", xfs.resolvepathabsolute(Configuration.StdPath))

    if substitutions == 0 then
        log.warn(`Failed to link @std`)
    end

    configFile, substitutions = string.gsub(configFile, "__PHOENIX__", xfs.resolvepathabsolute(Configuration.PhoenixPath))

    if substitutions == 0 then
        log.warn(`Failed to link @phoenix`)
    end

    xfs.write("@_projres/scripts/.config.luau", configFile)

    local dm = GameObject.fromTemplate("DataModel")
    local projWp = GameObject.fromTemplate("Workspace")
    local camera = GameObject.fromTemplate("Camera")
    local dl = GameObject.fromTemplate("DirectionalLight")

    dm.Name = name
    projWp.Name = "Workspace"
    camera.Name = "Camera"
    dl.Name = "DirectionalLight"
    projWp.SceneCamera = camera
    dl.Parent = projWp

    projWp.Parent = dm
    camera.Parent = projWp
    State.Project.DataModel = dm

    State:SaveProject()
    State:OpenProject(State.Project.Name)

    State.SavedProjectsCache = nil
end

local function isFileEditorBuildAtLeast(config: { read Saved: { read EditorBuild: unknown } }, build)
    local lastSavedData = config.Saved

    if lastSavedData then
        assert(typeof(lastSavedData) == "table")

        if typeof(lastSavedData.EditorBuild) == "number" and lastSavedData.EditorBuild >= build then
            return true
        end
    end

    return false
end

local function migrateMaterialsRecursive(start)
    local migrated = 0

    for path, kind in xfs.listdir(start) do
        if kind == "f" then
            local contents, error = xfs.read(path)

            if not contents then
                log.warn(`Failed to read { path } for material migration: { error }`)
                continue
            end

            local subs = 0
            local didMigrate = false

            contents, subs = string.gsub(contents, `\"shaders/worldUber\"`, `\"phoenix://shaders/worldUber.shp\"`)
            didMigrate = didMigrate or subs > 0

            contents, subs = string.gsub(contents, `\"shaders/worldUberTriProjected\"`, `\"phoenix://shaders/worldUberTriProjected.shp\"`)
            didMigrate = didMigrate or subs > 0

            contents, subs = string.gsub(contents, `\"worldUber\"`, `\"phoenix://shaders/worldUber.shp\"`)
            didMigrate = didMigrate or subs > 0

            contents, subs = string.gsub(contents, `\"worldUberTriProjected\"`, `\"phoenix://shaders/worldUberTriProjected.shp\"`)
            didMigrate = didMigrate or subs > 0

            if didMigrate then
                local writeSuccess, writeError = pcall(xfs.write, path, contents, false)

                if writeSuccess then
                    migrated += 1
                else
                    log.warn(`Failed to migrate { path }: { writeError }`)
                end
            end

        elseif kind == "d" then
            migrated += migrateMaterialsRecursive(path)
        end
    end

    return migrated
end

local function handleMaterialMigration(config: any)
    if isFileEditorBuildAtLeast(config, 6) then
        return
    end

    log.warn("Migrating materials...")
    local migrated = migrateMaterialsRecursive("materials/")
    print(`Successfully migrated { migrated } materials`)
end

local function handleStdAliasMigration(config: any)
    if not isFileEditorBuildAtLeast(config, 6) or isFileEditorBuildAtLeast(config, 7) or not xfs.isfile("scripts/.config.luau") then
        return
    end

    local oldStdPath = xfs.resolvepathabsolute("@_editres/scripts/ed/LuteStd/Std")
    local newStdPath = xfs.resolvepathabsolute(Configuration.StdPath)

    local configContents = assert(xfs.read("scripts/.config.luau"))
    local substitutions = 0
    configContents, substitutions = string.gsub(configContents, oldStdPath, newStdPath)

    if substitutions > 0 then
        print("Successfully migrated @std alias path")

    elseif string.find(configContents, "std = \"") == nil then
        print("No migration made for @std alias path because it was not present")
    else
        log.warn(`Failed to migrate @std alias path: No substitutions made for "{ oldStdPath }" -> "{ newStdPath }"`)
    end

    xfs.write("scripts/.config.luau", configContents)
end

local function handleCheckeredAndSmoothMigration(config: any)
    if isFileEditorBuildAtLeast(config, 8) then
        return
    end

    local checkered = "materials/Checkered.mtl"
    local smooth = "materials/Smooth.mtl"

    if xfs.isfile(checkered) then
        xfs.remove(checkered)
        xfs.copy("phoenix://" .. checkered, checkered)
        print("Migrated the 'Checkered' material.")
    end

    if xfs.isfile(smooth) then
        xfs.remove(smooth)
        xfs.copy("phoenix://" .. smooth, smooth)
        print("Migrated the 'Smooth' material.")
    end
end

local function handleEmbeddedFilesMigration(config: any)
    if isFileEditorBuildAtLeast(config, 9) then
        return
    end

    local embeddedFiles = {
        "shaders/error.shp",
        "shaders/error.frag",
        "shaders/ui.shp",
        "shaders/ui.vert",
        "shaders/ui.frag",
        "shaders/worldUber.shp",
        "shaders/worldUber.vert",
        "shaders/worldUber.frag",
        "shaders/worldUber.geom",
        "shaders/worldUberSkinned.shp",
        "shaders/worldUberSkinned.vert",
        "shaders/worldUberTriProjected.shp",
        "shaders/skybox.shp",
        "shaders/skybox.vert",
        "shaders/skybox.frag",
        "shaders/particle.shp",
        "shaders/particle.vert",
        "shaders/particle.frag",
        "shaders/postprocessing.shp",
        "shaders/postprocessing.vert",
        "shaders/postprocessing.frag",
        "shaders/boxframe.shp",
        "shaders/boxframe.frag",
        "shaders/bloomextract.frag",
        "shaders/bloomextract.shp",
        "shaders/bloomseparated.frag",
        "shaders/bloomseparated.shp",
        "shaders/include/worldCommon.frag",
        "materials/Checkered.mtl",
        "materials/Smooth.mtl",
    }

    for _, file in embeddedFiles do
        local content = xfs.read(file)

        if content and #content == 0 then
            xfs.remove(file)
            print(`Removed stub '{ file }'`)
        end
    end
end

local function openProject_(State: StateType, ManualPath: string?)
    local path = ManualPath
    local selecting = not path
    local atLeastOneProject = false

    if selecting then
        imgui.openpopup("Select Project")
    end

    while selecting do
        local open = imgui.beginpopupmodal("Select Project", true)

        if not open then
            print("Closed selector")
            return
        end

        imgui.text("Projects")

        for proj, type in xfs.listdir(Preferences.ProjectsDirectory) do
            if type ~= "d" then
                continue
            end

            local conf = xfs.read(proj .. "/phoenix.conf")
            local name: string? = nil

            if conf then
                local confdata = json.parse(conf)
                -- TODO: fix cast
                assert(typeof(confdata) == "table")
                local title = confdata["GameTitle" :: string]
                assert(typeof(title) == "string")
                name = title
            end

            if name then
                if imgui.button(name) then
                    selecting = false
                    path = name
                    break
                end

                if not atLeastOneProject then
                    atLeastOneProject = true
                end
            end
        end

        imgui.dummy()

        imgui.endpopup()

        if not atLeastOneProject then
            window.showMessage("No projects", "You do not have any projects")
            return
        end

        game.OnFrameBegin:Wait()
    end

    local projectPath = `{ Preferences.ProjectsDirectory }/{ assert(path) }`

    if xfs.isfile(`{ projectPath }/phoenix.lock`) then
        local choice = window.showMessage(
            "Conflict",
            "The project appears to already be open in another instance of the Editor.\n "
                .. "Would you like to open the project anyway?",
            "yesno",
            "warning"
        )

        if choice == 0 then
            return
        end
    end

    xfs.write(`{ projectPath }/phoenix.lock`, "This file is just here to mark that the project is open in another instance of the Editor")

    xfs.definealias("project", projectPath)
    xfs.definealias("_projres", "@project/resources")
    xfs.setunqualifiedroot("@project/")
    assert(path)

    if not xfs.isdirectory("@project") then
        error(`Directory for project '{ path }' not found: '{ xfs.resolvepathabsolute("@project") }'`)
    end

    if not xfs.isfile("@project/phoenix.editor") then
        xfs.write("@project/phoenix.editor", "{}")
    end

    local config = json.parse(assert((xfs.read("@project/phoenix.conf"))))
    assert(typeof(config) == "table", "Configuration file is corrupt")

    handleMaterialMigration(config)
    handleStdAliasMigration(config)
    handleCheckeredAndSmoothMigration(config)
    handleEmbeddedFilesMigration(config)

    local objects, error = AssetManager:LoadScene("@_projres/scenes/root.world")

    if not objects then
        error = error or "Unknown error"
        window.showMessage("Project Error", `Couldn't open project '{ path }': { error }`, "ok", "error")

        return
    end

    State.Project.Name = path
    saveToRecents(State, State.Project.Name)

    for _, v in objects do
        if v:HasComponent("DataModel") then
            State.Project.DataModel = v :: any
            break
        end
    end

    if not State.Project.DataModel then
        State.Project.DataModel = GameObject.fromTemplate("DataModel")
        print("Re-created DataModel")
    end

    assert(State.Project.DataModel)
    State.Project.Workspace = State.Project.DataModel:FindChildWithComponent("Workspace")

    if not State.Project.Workspace then
        local newWorkspace = GameObject.fromTemplate("Workspace")

        newWorkspace.SceneCamera = GameObject.fromTemplate("Camera")
        newWorkspace.SceneCamera.Parent = newWorkspace

        newWorkspace.Name = "Workspace"
        newWorkspace.SceneCamera.Name = "Camera"
        newWorkspace.Parent = State.Project.DataModel

        State.Project.Workspace = newWorkspace
        log.warn("Re-created Workspace")
    end

    assert(State.Project.Workspace)
    if not State.Project.Workspace.SceneCamera then
        local cam = GameObject.fromTemplate("Camera")
        cam.Name = "Camera"
        cam.Parent = State.Project.Workspace
        State.Project.Workspace.SceneCamera = cam

        log.warn("Re-created camera")
    end

    State.Project.DataModel:GetService("Environment")

    history.clear()
    History.TargetDataModel = State.Project.DataModel

    State.ChangeStageTo("ProjectEditing")

    local module = State.Project.DataModel.LiveScripts
    State.Project.DataModel.LiveScripts = ""

    Engine:BindDataModel(State.Project.DataModel, { Rendered = true, Simulated = false })
    Engine:SetForegroundDataModel(State.Project.DataModel)

    ScriptEngine:CreateVM(Configuration.GameEditingVMName)
    ScriptEngine:DetachDebuggerFromVM(Configuration.GameEditingVMName)

    Engine:SetForegroundDataModel(game)

    ScriptEngine:SetVMAllowedExecutionTime(Configuration.GameEditingVMName, Preferences.ScriptAllowedExecutionTime)

    State.Project.DataModel.LiveScripts = module
    State.Project.HasGitRepository = xfs.isdirectory("@project/.git")

    if Preferences.AutoLaunchCodeEditorOnProjectOpen then
        ExternalCodeEditor.Open(State.Project.Name)
    end
end

local function tryToSave(datamodel: GameObject?, firstAttempt: string?)
    if not datamodel then
        window.showMessage("Save failed", "Failed to save: No datamodel", "ok", "error")
        return
    end

    local succeeded, errorMessage

    if not firstAttempt then
        firstAttempt = xfs.promptsave()

        if not firstAttempt then
            succeeded = false
            errorMessage = "You did not select a path to start"
        end
    end

    if firstAttempt then
        local modifiedDate, modifiedDateError = pcall(function()
            local conf = json.parse(assert((xfs.read("@project/phoenix.conf"))))
            assert(typeof(conf) == "table", `config was a { typeof(conf) } and not a table`);

            conf.Saved = {
                EngineCommit = version.commit,
                EngineVersion = version.readable,
                EditorBuild = Configuration.EditorBuild,
            }
            xfs.write("@project/phoenix.conf", json.encode(conf :: JsonEncodable));

            local edconf = json.parse(assert((xfs.read("@project/phoenix.editor"))))
            assert(typeof(edconf) == "table", `editor config was a { typeof(conf) } and not a table`);

            edconf.Saved = {
                EngineCommit = version.commit,
                EngineVersion = version.readable,
                Time = os.time(),
            }
            xfs.write("@project/phoenix.editor", json.encode(edconf :: JsonEncodable))
        end)

        if not modifiedDate then
            log.warn(`Failed to set the Saved date for Project { xfs.resolvepath("@project/phoenix.conf") }: { modifiedDateError }`)
        end

        succeeded, errorMessage = AssetManager:SaveScene({ datamodel }, firstAttempt)

        if succeeded then
            return
        end
    end

    local path = firstAttempt

    while true do
        if window.showMessage(
            "Retry?",
            `Failed to save to {if path then xfs.resolvepathabsolute(path) else "path"} because of error: { errorMessage }\n\n Select another path and retry?`,
            "yesno",
            "error",
            1
        ) == 0 then
            log.warn("Gave up trying to save")
            return
        end

        path = xfs.promptsave()
        if not path then
            errorMessage = "You did not select a save path"
            continue
        end

        succeeded, errorMessage = AssetManager:SaveScene({ datamodel} , path)
        if succeeded then
            print("Saved")
            break
        end
    end
end

local State: StateType = {
    Project = {
        DataModel = nil,
        Workspace = nil,
        Name = "Should not be visible",
        IsTempPath = false,
        HasGitRepository = false,
    },
    RecentProjects = {},
    CurrentStage = "None",
    LastAutosaved = 0,
    ViewportRenderPosition = vector.zero,
    ViewportRenderSize = vector.zero,

    SaveRecents = saveRecents,
    SaveToRecents = saveToRecents,

    SaveProject = function(State: StateType)
        local editingDatamodel = State.Project.DataModel

        if State.CurrentStage == "ProjectPlaying" then
            editingDatamodel = State.PlaytestRestoreState
        end

        tryToSave(editingDatamodel, "@_projres/scenes/root.world")

        if State.CurrentStage == "ProjectPlaying" then
            if window.showMessage("Also save Playtest state?", "Would you also like to save the state of the Playtest world as a separate file?", "yesno", "question", 1) == 1 then
                tryToSave(State.Project.DataModel)
            end
        end
    end,

    OpenProject = function(State: StateType, ManualPath: string?)
        input.setCursorIcon(Enum.Cursor.NotAllowed)

        xpcall(openProject_, function(err)
            local errorMessage = "Failed to open project: " .. tostring(err)
            log.warn("Failed to open project: " .. tostring(err))

            window.showMessage("Failed to open project", errorMessage, "ok", "error")
            State.CurrentStage = "SelectProject"
        end, State, ManualPath)

        input.setCursorIcon(Enum.Cursor.Arrow)
        State.LastAutosaved = os.clock()
    end,

    CreateNewProject = function(State: StateType, Catch: boolean?)
        if Catch == nil or Catch == true then
            input.setCursorIcon(Enum.Cursor.NotAllowed)

            xpcall(createNewProject_, function(err)
                window.showMessage("Failed to create project", "Failed to create new project: " .. tostring(err), "ok", "error")
            end, State)

            input.setCursorIcon(Enum.Cursor.Arrow)
        else
            createNewProject_(State)
        end
    end,

    ChangeStageTo = function(NewStage: Types.Stage)
        error("Editor state change callback not registered!")
    end,
}

return State
