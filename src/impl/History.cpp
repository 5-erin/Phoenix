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
        previous->shutdown();
    else
        started = true;

    previous = world.clone();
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
        start();

    if (currentWaypoint != changes.size() - 1)
        changes = std::vector<Change>(changes.begin(), changes.begin() + currentWaypoint + 1);

    std::vector<Note> notes;

    for (Id e : entities)
    {
        for (const auto& [ c, cr ] : world.predicates)
        {
            if (const auto& it = previous->predicates.find(c); it == previous->predicates.end())
            {
                if (cr->kind == RecordKind::Luau)
                {
                    LuauComponentRecord* lcr = new LuauComponentRecord(((LuauComponentRecord*)cr)->owner);
                    previous->predicates[c] = lcr;
                    previous->entityCount++;
                }
                else
                {
                    assert(cr->kind == RecordKind::Tag);

                    TagComponentRecord* tcr = new TagComponentRecord;
                    previous->predicates[c] = tcr;
                    previous->entityCount++;
                }
            }

            ComponentRecordBase* pcr = previous->predicates.at(c);

            // These indexes *can* end up being different... if the developer forgets to call `noteChanged` upon component removal
            // and the component is re-added with `noteChanged` called then. We don't want to crash, though.
            std::optional<uint64_t> prevIndex = pcr->findIndex(e);
            std::optional<uint64_t> nowIndex = cr->findIndex(e);

            if (!prevIndex && !nowIndex)
                continue;

            bool had = prevIndex.has_value();
            bool has = nowIndex.has_value();

            std::optional<Reflection::GenericValue> prev;
            std::optional<Reflection::GenericValue> next;

            if (had)
                prev = pcr->stow(prevIndex.value());

            if (has)
                next = cr->stow(nowIndex.value());

            notes.push_back({
                .entity = e,
                .component = c,
                .previous = prev,
                .next = next,
            });

            if (!had && has) // added
            {
                // See note about `prevIndex` and `newIndex`.
                uint64_t hereIndex = previous->add(e, c).index;
                pcr->setData(hereIndex, *next);
            }
            else if (had && has) // modified
            {
                pcr->setData(prevIndex.value(), *next);
            }
            else if (had && !has) // removed
            {
                previous->remove(e, c);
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
            if (note.previous)
            {
                const World::ComponentData& cd = world.find(note.entity, note.component).value_or(world.add(note.entity, note.component));
                cd.cr->setData(cd.index, *note.previous);
            }
            else
            {
                world.remove(note.entity, note.component);
            }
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
            if (note.next)
            {
                const World::ComponentData& cd = world.find(note.entity, note.component).value_or(world.add(note.entity, note.component));
                cd.cr->setData(cd.index, *note.next);
            }
            else
            {
                world.remove(note.entity, note.component);
            }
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
