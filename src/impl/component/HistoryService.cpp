// HistoryService.hpp, 17/12/2025 - Interfacing with History backend

#include "component/HistoryService.hpp"
#include "History.hpp"
#include "Utilities.hpp"

#if 0
static Reflection::GenericValue dumpActionData(const History::Action& action)
{
    std::vector<Reflection::GenericValue> eventsVec;
    eventsVec.reserve(action.Events.size());

    for (const History::Event& event : action.Events)
    {
        std::vector<Reflection::GenericValue> eventData;
        eventData.reserve(4);

        if (event.Property.has_value())
        {
            eventsVec.push_back(Reflection::GenericValue::MapPairs({
                { "Target", event.TargetObject->ToGenericValue() },
                { "Type", "PropertyChanged" },
                { "Property", event.Property.value()->Name },
                { "NewValue", event.NewValue },
                { "PreviousValue", event.PreviousValue },
            }));
        }
        else
        {
            if (event.PreviousValue.IsNull())
            {
                assert(event.PreviousValue.IsNull());

                eventsVec.push_back(Reflection::GenericValue::MapPairs({
                    { "Target", event.TargetObject->ToGenericValue() },
                    { "Type", event.IsTag ? "Tag" : "Component" },
                    { "Action", "Add" },
                    { event.IsTag ? "Tag" : "Component", event.IsTag ? event.NewValue.AsString() : s_EntityComponentNames[event.NewValue.AsInteger()] },
                }));
            }
            else
            {
                assert(event.NewValue.IsNull());

                eventsVec.push_back(Reflection::GenericValue::MapPairs({
                    { "Target", event.TargetObject->ToGenericValue() },
                    { "Type", event.IsTag ? "Tag" : "Component" },
                    { "Action", "Remove" },
                    { event.IsTag ? "Tag" : "Component", event.IsTag ? event.PreviousValue.AsString() : s_EntityComponentNames[event.PreviousValue.AsInteger()] },
                }));
            }
        }
    }

    Reflection::GenericValue actionValue = Reflection::GenericValue::MapPairs({
        { "Name", action.Name },
        { "Events", eventsVec },
    });
    return { actionValue };
}
#endif

const Reflection::StaticPropertyMap& HistoryComponentManager::GetProperties()
{
    static const Reflection::StaticPropertyMap props = {
        REFLECTION_PROPERTY(
            "RecordingEnabled",
            Boolean,
            [](void*) -> Reflection::GenericValue
            {
                return false;
            },
            [](void*, const Reflection::GenericValue&)
            {
                // History* history = History::Get();
                // history->IsRecordingEnabled = gv.AsBoolean();
            }
        ),

        REFLECTION_PROPERTY(
            "CurrentWaypoint",
            Integer,
            [](void*) -> Reflection::GenericValue
            {
                History& history = History::Get();
                return (int64_t)history.currentWaypoint;
            },
            nullptr
        ),

        { "CurrentActionName", Reflection::PropertyDescriptor{
            .Name = "CurrentActionName",
            .Get = [](void*) -> Reflection::GenericValue
            {
                // History& history = History::Get();
                // const std::optional<History::Action>& currentAction = history.GetCurrentAction();

                // if (currentAction.has_value())
                //     return currentAction->Name;
                // else
                    return {};
            },
            .Set = nullptr,
            .Type = REFLECTION_OPTIONAL(String),
        } },

        REFLECTION_PROPERTY(
            "ActionHistorySize",
            Integer,
            [](void*) -> Reflection::GenericValue
            {
                History& history = History::Get();
                return (int64_t)history.changes.size();
            },
            nullptr
        ),

        REFLECTION_PROPERTY(
            "IsRecordingAction",
            Boolean,
            [](void*) -> Reflection::GenericValue
            {
                // History& history = History::Get();
                return false; //history.GetCurrentAction().has_value();
            },
            nullptr
        ),

        REFLECTION_PROPERTY(
            "TargetDataModel",
            GameObject,
            [](void*) -> Reflection::GenericValue
            {
                return Reflection::GenericValue::Null();
            },
            [](void*, const Reflection::GenericValue&)
            {
            }
        ),

        REFLECTION_PROPERTY(
            "CanUndo",
            Boolean,
            [](void*) -> Reflection::GenericValue
            {
                History& history = History::Get();
                return history.canUndo();
            },
            nullptr
        ),
        REFLECTION_PROPERTY(
            "CanRedo",
            Boolean,
            [](void*) -> Reflection::GenericValue
            {
                History& history = History::Get();
                return history.canRedo();
            },
            nullptr
        ),
    };

    return props;
}

const Reflection::StaticMethodMap& HistoryComponentManager::GetMethods()
{
    static const Reflection::StaticMethodMap methods = {
        { "TryBeginAction", Reflection::MethodDescriptor{
            REFLECTION_SPAN({ Reflection::ValueType::String }),
            REFLECTION_SPAN({ REFLECTION_OPTIONAL(Integer) }),
            [](void*, const std::vector<Reflection::GenericValue>& inputs) -> std::vector<Reflection::GenericValue>
            {
                // History& history = History::Get();
                // std::optional<size_t> actionId = history.TryBeginAction(inputs[0].AsString());

                // if (!actionId)
                    return { Reflection::GenericValue::Null() };
                // else
                //     return { (uint32_t)actionId.value() };
            }
        } },

        { "FinishAction", Reflection::MethodDescriptor{
            REFLECTION_SPAN({ Reflection::ValueType::Integer }),
            {},
            [](void*, const std::vector<Reflection::GenericValue>& inputs) -> std::vector<Reflection::GenericValue>
            {
                // History& history = History::Get();
                // history.FinishAction((size_t)inputs[0].AsInteger());

                return {};
            }
        } },

        { "DiscardAction", Reflection::MethodDescriptor{
            REFLECTION_SPAN({ Reflection::ValueType::Integer }),
            {},
            [](void*, const std::vector<Reflection::GenericValue>& inputs) -> std::vector<Reflection::GenericValue>
            {
                // History& history = History::Get();
                // history.DiscardAction((size_t)inputs[0].AsInteger());

                return {};
            }
        } },

        { "ClearHistory", Reflection::MethodDescriptor{
            {},
            {},
            [](void*, const std::vector<Reflection::GenericValue>&) -> std::vector<Reflection::GenericValue>
            {
                History& history = History::Get();
                history.changes.clear();

                return {};
            }
        } },

        { "GetCannotUndoReason", Reflection::MethodDescriptor{
            {},
            REFLECTION_SPAN({ Reflection::ValueType::String }),
            [](void*, const std::vector<Reflection::GenericValue>&) -> std::vector<Reflection::GenericValue>
            {
                // History& history = History::Get();
                return { /* history.GetCannotUndoReason() */ };
            }
        } },

        { "GetCannotRedoReason", Reflection::MethodDescriptor{
            {},
            REFLECTION_SPAN({ Reflection::ValueType::String }),
            [](void*, const std::vector<Reflection::GenericValue>&) -> std::vector<Reflection::GenericValue>
            {
                // History& history = History::Get();
                return { /* history.GetCannotRedoReason() */ };
            }
        } },

        { "Undo", Reflection::MethodDescriptor{
            {},
            {},
            [](void*, const std::vector<Reflection::GenericValue>&) -> std::vector<Reflection::GenericValue>
            {
                History& history = History::Get();
                history.undo();

                return {};
            }
        } },

        { "Redo", Reflection::MethodDescriptor{
            {},
            {},
            [](void*, const std::vector<Reflection::GenericValue>&) -> std::vector<Reflection::GenericValue>
            {
                History& history = History::Get();
                history.redo();

                return {};
            }
        } },

        { "GetCurrentActionData", Reflection::MethodDescriptor{
            {},
            REFLECTION_SPAN({ REFLECTION_OPTIONAL(Map) }),
            [](void*, const std::vector<Reflection::GenericValue>&) -> std::vector<Reflection::GenericValue>
            {
                // History& history = History::Get();
                // const std::optional<History::Action>& action = history.GetCurrentAction();

                // if (!action.has_value())
                    return { Reflection::GenericValue::Null() };

                return { /* dumpActionData(*action) */ };
            }
        } },

        { "GetActionData", Reflection::MethodDescriptor{
            REFLECTION_SPAN({ Reflection::ValueType::Integer }),
            REFLECTION_SPAN({ Reflection::ValueType::Map }),
            [](void*, const std::vector<Reflection::GenericValue>& inputs) -> std::vector<Reflection::GenericValue>
            {
                // History& history = History::Get();
                // const History::Action& action = history.GetActionHistory().at(inputs[0].AsInteger());
                // (void)action;

                return { /* dumpActionData(action) */ };
            }
        } },
    };

    return methods;
}
