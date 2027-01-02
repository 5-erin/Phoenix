-- SaveEditorCameraTransform.luau, 07/06/2026
local EditorCameraTransform = {}

local world = require("@phoenix/world")
local json = require("@phoenix/json")
local ecs = require("@phoenix/ecs")

local fs = require("@std/fs")

type SavedEditorCamera = {
    FieldOfView: number,
    Position: {
        X: number,
        Y: number,
        Z: number
    },
    Rotation: {
        X: number,
        Y: number,
        Z: number
    }
}

function EditorCameraTransform.Save(EditorCam: ecs.Entity)
    local camTrans = world:get(EditorCam, ecs.Transform)
    local position = camTrans.Translation
    local rotation = camTrans:ExtractAngles()

    local savedCamTrans: SavedEditorCamera = {
        FieldOfView = world:get(EditorCam, ecs.Camera).fieldOfView,
        Position = {
            X = position.x,
            Y = position.y,
            Z = position.z
        },
        Rotation = {
            X = rotation.x,
            Y = rotation.y,
            Z = rotation.z
        }
    }

    local editordata = {}
    if fs.type("@project/phoenix.editor") == "file" then
        editordata = json.parse(assert(fs.readFileToString("@project/phoenix.editor"))) :: any
    end

    editordata.SavedEditorCamera = savedCamTrans
    fs.writeStringToFile("@project/phoenix.editor", json.encode(editordata))
end

function EditorCameraTransform.Load(EditorCam: ecs.Entity)
    local savedCamTrans: SavedEditorCamera = {
        FieldOfView = 90,
        Position = {
            X = 0,
            Y = 0,
            Z = 0
        },
        Rotation = {
            X = 0,
            Y = 0,
            Z = 0
        }
    }

    if fs.type("@project/phoenix.editor") == "file" then
        local editordata = json.parse(assert(fs.readFileToString("@project/phoenix.editor"))) :: any
        savedCamTrans = (editordata.SavedEditorCamera :: SavedEditorCamera) or savedCamTrans

        savedCamTrans.FieldOfView = savedCamTrans.FieldOfView or 90

        savedCamTrans.Position = savedCamTrans.Position or { X = 0, Y = 0, Z = 0 }
        savedCamTrans.Position.X = savedCamTrans.Position.X or 0
        savedCamTrans.Position.Y = savedCamTrans.Position.Y or 0
        savedCamTrans.Position.Z = savedCamTrans.Position.Z or 0

        savedCamTrans.Rotation = savedCamTrans.Rotation or { X = 0, Y = 0, Z = 0 }
        savedCamTrans.Rotation.X = savedCamTrans.Rotation.X or 0
        savedCamTrans.Rotation.Y = savedCamTrans.Rotation.Y or 0
        savedCamTrans.Rotation.Z = savedCamTrans.Rotation.Z or 0
    end

    world:get(EditorCam, ecs.Camera).fieldOfView = savedCamTrans.FieldOfView
    world:set(
        EditorCam,
        ecs.Transform,
        Matrix.translated(savedCamTrans.Position.X, savedCamTrans.Position.Y, savedCamTrans.Position.Z)
            * Matrix.rotated(savedCamTrans.Rotation.X, savedCamTrans.Rotation.Y, savedCamTrans.Rotation.Z)
    )
end

return EditorCameraTransform
