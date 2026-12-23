// History.hpp, 17/12/2025 - Undo-Redo backend

#include "History.hpp"
#include "Utilities.hpp"
#include "Log.hpp"

static History* Instance = nullptr;

History::History(World& world)
    : world(world)
{
    assert(!Instance);

    changes.emplace_back("Start");
    Instance = this;
}

History::~History()
{
    assert(Instance);
    Instance = nullptr;
}

History& History::Get()
{
    assert(Instance);
    return *Instance;
}

void History::start()
{
    if (started)
        previous.shutdown();
    else
        started = true;

    previous = world.snapshot();
}

void History::clear()
{
    start();
    changes.clear();
    changes.emplace_back("Start");
}

void History::noteChanged(const std::string& name, const std::vector<Id>& entities)
{
    if (!started)
        RAISE_RT("Called `history.noteChanged` without first calling `history.start`!");

    if (currentWaypoint != changes.size() - 1)
        changes = std::vector<Change>(changes.begin(), changes.begin() + currentWaypoint + 1);

    std::vector<Note> notes;

    for (Id e : entities)
    {
        for (const auto& [ c, cr ] : world.predicates)
        {
            if (std::optional<uint64_t> index = cr->findIndex(e))
            {
                ComponentRecordBase* pcr = previous.predicates.at(c);

                Reflection::GenericValue previous = pcr->stow(index.value());
                Reflection::GenericValue next = cr->stow(index.value());

                notes.push_back({
                    .entity = e,
                    .component = c,
                    .previous = previous,
                    .next = next,
                });

                pcr->setData(index.value(), next);
            }
        }
    }

    changes.push_back({
        .name = name,
        .notes = notes,
    });
    currentWaypoint++;
}

bool History::canUndo() const
{
    return currentWaypoint > 0;
}

bool History::canRedo() const
{
    return currentWaypoint < changes.size() - 1;
}

void History::undo()
{
    if (!canUndo())
        RAISE_RT_NF("There is nothing to undo");

    if (currentWaypoint > changes.size() - 1)
        currentWaypoint = changes.size() - 1; // TODO not sure why this happens

    const Change& lastChange = changes[currentWaypoint];

    // Index must be unsigned
    for (int64_t i = (int64_t)lastChange.notes.size() - 1; i >= 0; i--)
    {
        const Note& note = lastChange.notes[i];

        try
        {
            const World::ComponentData& cd = world.find(note.entity, note.component).value_or(world.add(note.entity, note.component));
            cd.cr->setData(cd.index, note.previous);
        }
        catch (const std::runtime_error& e)
        {
            Log.ErrorF(
                "Failed to undo #{} of '{}': {}",
                i, lastChange.name, e.what()
            );
        }
    }

    currentWaypoint--;
    start();
}

void History::redo()
{
    if (!canRedo())
        RAISE_RT_NF("There is no future to redo forwards to");

    const Change& nextChange = changes[currentWaypoint + 1];

    for (size_t i = 0; i < nextChange.notes.size(); i++)
    {
        const Note& note = nextChange.notes[i];

        try
        {
            const World::ComponentData& cd = world.find(note.entity, note.component).value_or(world.add(note.entity, note.component));
            cd.cr->setData(cd.index, note.next);
        }
        catch (const std::runtime_error& e)
        {
            Log.ErrorF(
                "Failed to redo #{} of '{}': {}",
                i, nextChange.name, e.what()
            );
        }
    }

    currentWaypoint++;
    start();
}
