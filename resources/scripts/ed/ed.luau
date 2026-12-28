-- ed.luau, 14/09/2025
local process = require("@std/process")
local task = require("@std/task")
local fs = require("@std/fs")

local schedule = require("@phoenix/schedule")
local profiler = require("@phoenix/profiler")
local version = require("@phoenix/version")
local history = require("@phoenix/history")
local engine = require("@phoenix/engine")
local window = require("@phoenix/window")
local input = require("@phoenix/input")
local scene = require("@phoenix/scene")
local world = require("@phoenix/world")
local json = require("@phoenix/json")
local ecs = require("@phoenix/ecs")
local log = require("@phoenix/log")
local xfs = require("@phoenix/fs")

xfs.definealias("_editres", "./resources")
xfs.definealias("_etextures", "@_editres/textures")
xfs.definealias("base", "./resources")

local PluginManager = require("@ed/PluginManager")
local ErrorMessage = require("@ed/ErrorMessage")
local Preferences = require("@ed/Preferences")
local ApplyTheme = require("@ed/ApplyTheme")
local CoreTools = require("@ed/CoreTools")
local CommonUI = require("@ed/CommonUI")
local Stages = require("@ed/Stages")
local State = require("@ed/State")
local Types = require("@ed/Types")
local Git = require("@ed/Git")

type AsIndexerForm<T> = { [keyof<T>]: index<T, keyof<T>> }

Preferences = Preferences :: AsIndexerForm<typeof(Preferences)> & typeof(Preferences)

history.start()
Git.Initialize()

local savedEditorPreferences = if fs.type("./editor/settings.json") == "file" then json.parse(assert(fs.readFileToString("./editor/settings.json"))) else Preferences
assert(typeof(savedEditorPreferences) == "table")
-- TODO luau cast
savedEditorPreferences = savedEditorPreferences :: { [string]: JsonDecodable }

for k, v in Preferences do
    if savedEditorPreferences[k] ~= nil then
        Preferences[k] = savedEditorPreferences[k]
    end
end

if not engine.headless then
    ApplyTheme(Preferences.Theme)
end

xpcall(function()
    if fs.type("./editor") ~= "dir" then
        fs.createDirectory("./editor")
        fs.createDirectory("./editor/themes")
    end

    if fs.type(Preferences.ProjectsDirectory) ~= "dir" then
        fs.createDirectory(Preferences.ProjectsDirectory)
    end
end, function(e)
    window.showMessage("Directory error", `Failed to create or check for important directories: { e }`)
end)

local function handleEngineShutdown()
    CommonUI.SaveSettings()

    if State.CurrentStage == "ProjectPlaying" then
        State.ChangeStageTo("ProjectEditing") -- TODO :)
    end

    State.ChangeStageTo("SelectProject")
end

local function checkIfLatestVersionBuilt()
    local commitHashFetchResult = process.system("git rev-parse HEAD").stdout

    -- commit hashes are 40 characters
    if #commitHashFetchResult < 40 then
        return
    end

    if #commitHashFetchResult == 41 and commitHashFetchResult:sub(41, 41) == "\n" then
        -- ends with newline
        commitHashFetchResult = commitHashFetchResult:sub(1, 40)
    end

    if #commitHashFetchResult == 40 and commitHashFetchResult ~= version.commit then
        window.showMessage(
            "Version mismatch",
            `Your source files are on commit { commitHashFetchResult:sub(1, 8) }, but the Engine is running on commit { string.sub(version.commit, 1, 8) }.\n`
                .. "You may need to re-build the Engine. Behaviour of the Updater may be incorrect."
        )
    end
end

local function onError_(err)
    assert(State)

    local errorMessage = `An error occurred: { debug.traceback(err, 2) }`
    if State.Project.World then
        errorMessage ..= "\n\nThe Editor will perform a save to the file 'resources/scenes/autosave.world', please ensure nothing important is stored at that location before proceeding."
    end

    log.write(errorMessage, Enum.LogType.Error)
    window.showMessage("Editor error", errorMessage, "ok", "error")

    if State.Project.World then
        local entities: { ecs.Entity } = {}

        for e in State.Project.World:query() do
            table.insert(entities, e)
        end

        local ser = scene.serialize(State.Project.World, entities)

        local s, e = pcall(xfs.write, "scenes/autosave.world", ser, true)

        if not s then
            window.showMessage("Autosave failure", `Failed to create autosave: { e }`)
        end
    end
end

local function onError(err)
    xpcall(onError_, function(e)
        window.showMessage(`Error handler panic`, `Error handler panicked: { debug.traceback(tostring(e)) }`, "ok", "error")
    end, err)
end

local WasHoldingCtrlKeyDown = false
local WasHoldingZKeyDown = false
local WasHoldingYKeyDown = false

local function handleUndoRedoKeybinds()
    local ctrlKeyDown = input.isKeyPressed(Enum.Key.LeftControl)
    local zKeyDown = input.isKeyPressed(Enum.Key.Z)
    local yKeyDown = input.isKeyPressed(Enum.Key.Y)

    if ctrlKeyDown and zKeyDown then
        if not WasHoldingCtrlKeyDown or not WasHoldingZKeyDown then
            local success, error = pcall(function()
                history.undo()
            end)

            if not success then
                assert(error)

                local realError = if typeof(error) == "string" then string.sub(error, string.find(error, ":") or 1, #error) else tostring(error)
                realError = string.sub(realError, (string.find(realError, " ") or 0) + 1, #realError)

                ErrorMessage.Push(`Undo failed: { realError }`)
            end
        end
    end

    if ctrlKeyDown and yKeyDown then
        if not WasHoldingCtrlKeyDown or not WasHoldingYKeyDown then
            local success, error = pcall(function()
                history.redo()
            end)

            if not success then
                assert(error)

                local realError = if typeof(error) == "string" then string.sub(error, string.find(error, ":") or 1, #error) else tostring(error)
                realError = string.sub(realError, (string.find(realError, " ") or 0) + 1, #realError)

                ErrorMessage.Push(`Redo failed: { realError }`)
            end
        end
    end

    WasHoldingCtrlKeyDown = ctrlKeyDown
    WasHoldingZKeyDown = zKeyDown
    WasHoldingYKeyDown = yKeyDown
end

local function editorFrame(State, DeltaTime)
    profiler.zoneBegin()

    if State.CurrentStage == "ProjectEditing" then
        handleUndoRedoKeybinds()
    end

    -- TODO luau
    -- Stages[State.CurrentStage].Render(DeltaTime)

    if State.CurrentStage == "SelectProject" then
        Stages.SelectProject.Render(DeltaTime)
    elseif State.CurrentStage == "ProjectEditing" then
        Stages.ProjectEditing.Render(DeltaTime)
    elseif State.CurrentStage == "ProjectPlaying" then
        Stages.ProjectPlaying.Render(DeltaTime)
    else
        error(`Unexpected editor stage '{ State.CurrentStage }'`)
    end

    profiler.zoneEnd()
end

local function stageUpdate(State, DeltaTime)
    profiler.zoneBegin()

    local s, e = (xpcall::any)(function(State, dt)
        editorFrame(State, dt)
    end, onError, State, DeltaTime)

    if not s then
        log.warn(`editorFrame error: { e }`)
    end

    profiler.zoneEnd()
end

local disconnectEditorFrame = schedule.frame(function(dt)
    if engine.headless then
        return
    end

    stageUpdate(State, dt)
end)

local IsSessionJustPlaytest = false

function State.ChangeStageTo(NewStage: Types.Stage)
    assert(NewStage ~= "None" and NewStage ~= "Update")
    assert(State.CurrentStage ~= "Update")
    assert(Stages[NewStage], NewStage)

    if State.CurrentStage == NewStage then
        return
    end

    if IsSessionJustPlaytest and NewStage ~= "ProjectPlaying" then
        engine.exit()
        return
    end

    local leave = Stages[State.CurrentStage].Leave

    if leave then
        leave(NewStage)
    end

    local enter = Stages[NewStage].Enter

    if enter then
        enter(State.CurrentStage)
    end

    PluginManager.OnEditorStageChanged(State.CurrentStage, NewStage)
    -- CoreTools.OnEditorStageChanged(NewStage)
    State.CurrentStage = NewStage

    if NewStage == "ProjectEditing" then
        window.setTitle(`Phoenix - Editing { State.Project.Name }`)
    elseif NewStage == "ProjectPlaying" then
        window.setTitle(`Phoenix - Playtesting { State.Project.Name }`)
    else
        window.setTitle("Phoenix")
    end
end

engine.onExit(handleEngineShutdown)
task.defer(checkIfLatestVersionBuilt)

if table.find(engine.launchArguments, "-ed_ci") then
    task.defer(State.ChangeStageTo, "SelectProject")
    disconnectEditorFrame()

    coroutine.wrap(function()
        print("Running Editor CI checks")

        task.delay(15, function()
            log.warn("Potential CI stall - Exiting")
            engine.exit(1)
        end)

        local success = xpcall(State.CreateNewProject, function(err)
            log.warn(debug.traceback(err, 1))
        end, State, false)

        if not success then
            log.warn("Failed to create new project!")
            engine.exit(1)
            return
        end

        if State.CurrentStage ~= "ProjectEditing" then
            log.warn(`Stage is {State.CurrentStage} and not ProjectEditing`)
            engine.exit(1)
            return
        end

        print("Editor CI checks done")
        State.CurrentStage = "SelectProject"
        engine.exit()
    end)()
else
    State.ChangeStageTo("SelectProject")
end

local loadProjectIndex = table.find(engine.launchArguments, "--project")
if loadProjectIndex then
    local name = engine.launchArguments[loadProjectIndex + 1]
    if not name then
        log.error("`--project` specified without the project name!")
    else
        local checkPath = xfs.resolvepathabsolute(`{ Preferences.ProjectsDirectory }/{ name }`)

        if fs.type(checkPath) == "dir" then
            State:OpenProject(name)
        else
            if engine.headless then
                engine.exit(1)
            else
                window.showMessage(
                    "Project not found",
                    `'{ name }' passed through the '--project' launch argument was not found in your Projects directory.`
                    .. `\nTried path: '{ checkPath }'`,
                    "ok",
                    "error"
                )
            end

            return
        end
    end

    if table.find(engine.launchArguments, "--playtest") then
        State.ChangeStageTo("ProjectPlaying")
        IsSessionJustPlaytest = true
    end
end
