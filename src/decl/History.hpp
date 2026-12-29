// History.hpp, 17/12/2025 - Undo-Redo backend

#pragma once

#include <string>
#include <vector>

#include "ecs/Ecs.hpp"

class History
{
public:
static History& Get();

    History(World&);
    ~History();

    void start();
    void clear();

    struct Note
    {
        Id entity = 0;
        Id component = 0;
        // `nullopt` = removed;
        std::optional<Reflection::GenericValue> previous;
        std::optional<Reflection::GenericValue> next;
    };

    void noteChanged(const std::string& name, const std::vector<Id>& entities);

    bool canUndo() const;
    bool canRedo() const;
    void undo();
    void redo();

    World& world;
    World* previous = nullptr;

    struct Change
    {
        std::string name;
        std::vector<Note> notes = {};
    };

    std::vector<Change> changes;
    size_t currentWaypoint = 0;
    bool started = false;
};
