-- ed/Types.luau, 23/10/2025
local ecs = require("@phoenix/ecs")

export type Stage = "None" | "SelectProject" | "ProjectEditing" | "ProjectPlaying" | "Update"

export type ToolbarButton = {
    Text: string,
    Icon: string?,
    Enabled: boolean,
    Lit: boolean?,
    IsSeparator: boolean?,
    OnClick: (ToolbarButton) -> ()
}

export type Plugin = {
    Name: string,
    Description: string?,
    Icon: string?,
    Path: string,
    ParentPath: string?,
    ActiveStages: { Stage },
    ToolbarButtons: { ToolbarButton },

    OnLoad: ((Plugin) -> ())?,
    OnShutdown: ((Plugin) -> ())?,
    OnEditorStageChanged: ((Plugin, Stage, Stage) -> ())?,
    OnUpdate: ((Plugin, number) -> ())?
}

export type Project = {
    World: ecs.World?,
    Name: string,
    IsTempPath: boolean,
    HasGitRepository: boolean,
}

return true
