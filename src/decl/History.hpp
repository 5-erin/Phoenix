// History.hpp, 17/12/2025 - Undo-Redo backend

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "ecs/Ecs.hpp"

class History
{
public:
static History& Get();

    History(World&);
    ~History();
    void Shutdown();

    struct Event
    {
        World::ComponentData target = {};

        // If this is nullopt, the entire target component was overwritten.
        std::optional<const Reflection::FieldDescriptor*> field;
        Reflection::GenericValue previousValue;
        Reflection::GenericValue newValue;
    };

    void Activate();

    void RecordEvent(const Event&);
    void ClearHistory();

    std::optional<size_t> TryBeginAction(const std::string&);
    void FinishAction(size_t);
    void DiscardAction(size_t);

    std::string GetCannotUndoReason() const;
    std::string GetCannotRedoReason() const;

    bool CanUndo() const;
    bool CanRedo() const;
    void Undo();
    void Redo();

    World& world;
    bool IsRecordingEnabled = false;

    struct Action
    {
        std::string Name;
        std::vector<Event> Events = {};
        size_t Id = 0;
    };

    const std::optional<Action>& GetCurrentAction() const;
    const std::vector<Action>& GetActionHistory() const;
    size_t GetCurrentWaypoint() const;

    class ScopedAction
    {
    public:
        ScopedAction(const std::string& Name);
        ~ScopedAction();

    private:
        std::optional<size_t> m_Action;
    };

private:
    std::optional<Action> m_CurrentAction;
    std::vector<Action> m_ActionHistory = { { "<Initial Action>", {} } };

    size_t m_CurrentWaypoint = 0;
    bool m_Activated = false;
};
