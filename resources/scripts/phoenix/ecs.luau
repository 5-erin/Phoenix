-- ecs.luau, 15/10/2026
--- An identifier for something in the ECS world.
export type Id<T = unknown, U = T> = {
    --- This is phantom, type system-only data, and does not exist at runtime.
    read _T: T,
    write _T: U,
}

--- An identifier for something in the ECS world, used only for reading.
export type ReadId<T = unknown> = Id<T, never>

--- An identifier for something in the ECS world, used only for writing.
export type WriteId<T = never> = Id<unknown, T>

--[[
type function quererTy(fnTy: type)
    assert(fnTy:is("function"))
    local head = assert(fnTy:parameters().head)
    local tys = {}
    tys[1] = head[1]

    local field = types.singleton("_T")

    for i = 2, #head do
        tys[i] = head[i]:readproperty(field)
    end

    return types.newfunction({ head = { head[1] } }, { head = tys })
end
]]--

--type QueryIteratorMeta<T...> = { read __iter: (QueryIterator<T...>) -> (quererTy<(Entity, T...) -> ()>, Entity) }
type QueryIteratorMeta<T...> = { read __iter: (QueryIterator<T...>) -> ((Id) -> (Entity, T...), Id) }
type QueryIterator<T...> = setmetatable<{}, QueryIteratorMeta<T...>>

type phantom<T> = index<T, "_T">

export type Entity = ReadId

--- The ECS world.
export type World = {
    --- Creates a new entity.
    read entity: (self: World) -> Entity,
    --- Creates a new component.
    read component: <T>(self: World) -> Id<T>,

    --- Duplicates an entity.
    read duplicate: (self: World, e: Entity) -> Entity,

    --- Deletes an entity. Has no effect if the entity was already deleted.
    read delete: (self: World, e: Entity) -> (),

    --- Adds a component or pair (relationship) to an entity.
    read add: <T>(self: World, e: Entity, id: T & WriteId<nil>) -> (),
    --- Removes a component or pair (relationship) from an entity. Has no effect if it is not present on the entity.
    read remove: (self: World, e: Entity, id: ReadId) -> (),

    --- Returns whether a Component exists on an Entity.
    read has: (self: World, e: Entity, c: ReadId) -> boolean,

    --- Finds component data on an entity. Returns `nil` if the component is not present.
    --- Use `get` if you do not want this behavior.
    read find: <T>(self: World, e: Entity, c: ReadId<T>) -> T?,

    --- Gets component data on an entity. This will error if the component is not present.
    --- Use `find` if you do not want this behavior.
    read get: <T>(self: World, e: Entity, c: ReadId<T>) -> T,

    --- Sets component data on an entity. This will add the component if it is not present on `e`.
    read set: <T>(self: World, e: Entity, c: WriteId<T>, data: T) -> T,

    --- Finds whether neither the entity itself nor any of its ancestors have a `Disabled` tag.
    read isEnabled: (self: World, e: Entity) -> boolean,

    --- Find all entities targeted by the relationship with this entity.
    read targetsOf: (self: World, e: Entity, relation: ReadId) -> { ReadId? },
    --- Find the Nth entity (the first by default) targeted by the relationship with this entity.
    read targetOf: (self: World, e: Entity, relation: ReadId, index: number?) -> ReadId?,
    --- Find all sources of a relationship (Recall that relationships are [Source] pair([Relation] [Target])).
    read sourcesOf: (self: World, relationship: ReadId) -> { ReadId? },
    --- Find the Nth source (the first by default) of a relationship.
    read sourceOf: (self: World, relationship: ReadId, index: number?) -> ReadId?,

    --- Find the parent of this entity through the `ChildOf` relation. This is an abstraction over `targetOf`.
    read parentOf: (self: World, e: Entity) -> Entity,
    --- Find all children of an entity through the `ChildOf` relation. This is an abstraction over `sourcesOf`.
    read childrenOf: (self: World, e: Entity) -> { Entity? },

    --- Retrieves the entity currently set as the main scene camera for this world.
    read camera: (self: World) -> Entity,
    --- Sets the main scene camera for this world. If the new entity does not have both a `Transform` or `Camera` component, it will not be respected.
    read setCamera: (self: World, e: Entity) -> (),

    --- Finds an entity by path (names separated by `.`), starting from `start` or root by default.
    read lookup: (self: World, path: string, start: Entity?) -> Entity?,

    -- TODO: Replace this with the type function once the bug is fixed.
    --- Queries the world for all entities matching the given predicates.
    --- Predicates are component or pair IDs, where pairs represent relationships.
    read query:
        & ((World) -> QueryIterator<>)
        & (<A>(World, A) -> QueryIterator<phantom<A>>)
        & (<A, B>(World, A, B) -> QueryIterator<phantom<A>, phantom<B>>)
        & (<A, B, C>(World, A, B, C) -> QueryIterator<phantom<A>, phantom<B>, phantom<C>>)
        & (<A, B, C, D>(World, A, B, C, D) -> QueryIterator<phantom<A>, phantom<B>, phantom<C>, phantom<D>>)
        & (<A, B, C, D, E>(World, A, B, C, D, E) -> QueryIterator<phantom<A>, phantom<B>, phantom<C>, phantom<D>, phantom<E>>),

    --- Produces an identical copy of this world.
    read clone: (self: World) -> World,
}

export type Mesh = {
    asset: string,
    material: string,
    tint: Color,
    opacity: number,
    castsShadows: boolean,
    culling: EnumFaceCulling,
}

--- The ECS library.
type ecs = {
    --- Provides a pair identifier between two ECS identifiers.
    read pair: <T>(predicate: ReadId<T>, target: Entity) -> Id<T?>, -- TODO: `ReadId`?
    --- Returns whether the ID is a pair.
    read isPair: (id: ReadId) -> boolean,
    --- Returns the first component of the pair ID.
    --- Throws an error if the ID given is not a pair ID.
    read pairFirst: (id: ReadId) -> Entity,
    --- Returns the second component of the pair ID.
    --- Throws an error if the ID given is not a pair ID.
    read pairSecond: (id: ReadId) -> Entity,

    --- Creates a new world.
    read create: () -> World,

    --- Relationship wildcard.
    read Wildcard: Entity,
    --- Disabled entity. See `world:isEnabled`.
    read Disabled: Entity,
    --- Built-in Name component.
    read Name: Id<string>,
    --- Built-in ChildOf component.
    read ChildOf: Id<Id>,
    --- Built-in Transform component.
    read Transform: Id<Matrix>,
    --- Built-in Camera component.
    read Camera: Id<{ fieldOfView: number, flycam: boolean }>,
    --- Built-in Mesh component.
    read Mesh: Id<Mesh>,
    --- Built-in Point Light component.
    read PointLight: Id<{ color: Color, brightness: number }>,
    --- Built-in Spot Light component.
    read SpotLight: Id<{ color: Color, brightness: number, spread: number }>,
    --- Built-in Directional Light component.
    read DirectionalLight: Id<{ direction: vector, color: Color, brightness: number }>,
    --- Built-in Sound component.
    read Sound: Id<{ asset: string, position: number, volume: number, read length: number, pitch: number, playing: boolean, loops: boolean }>,
}

local function load(): ecs
    error(`Unreachable.`)
end

return load()
