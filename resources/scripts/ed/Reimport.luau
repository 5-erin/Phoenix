-- Reimport.luau, 30/05/2026
type Watcher = {
    Models: { ecs.Id },
    Disconnect: () -> (),
}

local Reimport = {
    Watchers = {} :: { [string]: Watcher? },
    ModelModifiedTimes = {} :: { [string]: number },
}

local history = require("@phoenix/history")
local world = require("@phoenix/world")
local json = require("@phoenix/json")
local ecs = require("@phoenix/ecs")
local log = require("@phoenix/log")
local xfs = require("@phoenix/fs")

local Configuration = require("@ed/Configuration")
local ErrorMessage = require("@ed/ErrorMessage")
local Preferences = require("@ed/Preferences")

-- local json = require("@std/json")
local fs = require("@std/fs")

if fs.type("./editor/models.json") == "file" then
    Reimport.ModelModifiedTimes = json.parse(assert(fs.readFileToString("./editor/models.json"))) :: { [string]: number }
end

local function onReimportableTagAdded(Object: ecs.Id)
    if not Object:HasComponent("Model") or not Object:HasComponent("Transform") then
        return
    end

    Reimport.WatchModel(Object :: ecs.Id)
end

local function onReimportableTagRemoved(Object: GameObject)
    if not Object:HasComponent("Model") or not Object:HasComponent("Transform") then
        return
    end

    local model = Object :: GameObject & EcModel
    local watcher = Reimport.Watchers[model.ImportPath]

    if not watcher then
        return
    end

    local index = table.find(watcher.Models, model)

    if not index then
        return
    end

    table.remove(watcher.Models, index)

    if #watcher.Models == 0 then
        watcher.Disconnect()
        Reimport.Watchers[model.ImportPath] = nil
    end
end

local function doReimport(path, watcher, actionName)
    local success, importedOrError = pcall(function()
        return AssetManager:ImportModel(path)
    end)

    if not success then
        log.error(`Re-import failed: { importedOrError }`)
        return
    end

    print(`Re-importing { path }`)

    for _, model in watcher.Models do
        -- preserve tags, name, parent, object ID

        for _, child in model:GetChildren() do
            child.Parent = nil -- Allow undo
        end

        for _, newChild in importedOrError:GetChildren() do
            newChild:Duplicate().Parent = model
        end
    end

    history.noteChanged(actionName, watcher.Models)
    Reimport.ModelModifiedTimes[path] = fs.metadata(path).modified:toSeconds()
end

local function wrapReimportWatcher(reimportable, watcher: Watcher)
    local function reimportWatcher(_, EventType)
        if EventType ~= Enum.FileSystemEvent.Modified then
            return
        end

        if not Preferences.AutoReimportModels then
            return
        end

        doReimport(reimportable.ImportPath, watcher, "Auto re-import during session")
    end

    return reimportWatcher
end

local function dummyDisconnect(): ()
end

function Reimport.WatchModel(reimportable: ecs.Id)
    local watcher = Reimport.Watchers[reimportable.ImportPath]

    if watcher then
        if not table.find(watcher.Models, reimportable) then
            table.insert(watcher.Models, reimportable)
        end

        return
    end

    if fs.type(reimportable.ImportPath) == "file" then
        ErrorMessage.Push(`Cannot watch { reimportable:GetFullName() } for auto re-import, file '{ reimportable.ImportPath }' not found`)
        log.warn(debug.traceback())
        return
    end

    watcher = {
        Models = { reimportable },
        Disconnect = dummyDisconnect
    }
    watcher.Disconnect = xfs.watch(reimportable.ImportPath, wrapReimportWatcher(reimportable, watcher))

    Reimport.Watchers[reimportable.ImportPath] = watcher
end

function Reimport.CheckAll()
    for path, watcher in Reimport.Watchers do
        assert(watcher)

        if Reimport.ModelModifiedTimes[path] and Reimport.ModelModifiedTimes[path] < fs.metadata(path).modified:toSeconds() then
            doReimport(path, watcher, "Auto re-import on Project open")
        end
    end
end

-- Collections:GetTagAddedSignal(Configuration.ReimportableModelTag):Connect(onReimportableTagAdded)
-- Collections:GetTagRemovedSignal(Configuration.ReimportableModelTag):Connect(onReimportableTagRemoved)

return Reimport
