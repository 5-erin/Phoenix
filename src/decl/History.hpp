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

    struct Note
    {
        Id entity = 0;
        Id component = 0;
        Reflection::GenericValue previous;
        Reflection::GenericValue next;
    };

    void noteChanged(const std::string& name, const std::vector<Id>& entities);
    void clear();

    bool canUndo() const;
    bool canRedo() const;
    void undo();
    void redo();

    World& world;
    World snapshot;

    struct Change
    {
        std::string name;
        std::vector<Note> notes = {};
    };

    std::vector<Change> changes;
    size_t currentWaypoint = 0;
};
