# Entities and components

An **entity** is an object that carries **components**: small objects, one per
type, each holding one slice of its behaviour. NPCs and locations are entities;
a schedule, a guard post, a toll or a gatekeeper (it works a door) is a
component of an NPC, a shop, the props
or a maze is a component of a location.

| | file |
|---|---|
| what an entity has | `/lib/core/ecs/entity.c` (inherited by `/lib/npc.c` and `/lib/location.c`) |
| what a component is | `/lib/core/ecs/component.c` |
| NPC components | base `/lib/npc/component.c` (object half), in `/lib/npc/components/` |
| location components | base `/lib/location/component.c` (container half), in `/lib/location/components/` |
| hook priorities | `<ecs/ecs.h>` |

Each kind of entity has its own component base, which inherits
`/lib/core/ecs/component.c` together with the object or container half it needs.
A new kind of entity inherits `entity.c`, defines `query_component_dir()` and
gets everything below.

## The entity

- `add_component(type, attrs)`: attaches a component of `type`, cloned from
  `query_component_dir() + type + ".c"`, seeded with `attrs`; on a live one it
  reseeds it.
- `remove_component(type)`: drops the live component and its saved state.
- `query_component_by_type(type)`, `has_component(type)`, `query_components()`.
- `run_on_components(func, args...)`: calls `func` with those arguments on
  every component that defines it. This is how an entity passes on its events
  (`event_enter`, `event_moved`, ...) and orders (`do_schedule`).
- `components_placed()`: tells every component the entity is now standing in
  the world.
- `components_changed()`: called after every attach, reseed or drop. Empty by
  default; a location saves itself there.

The entity calls `entity::create()` from its create, `sync_component_info()`
before saving, `init_components(component_info)` after restoring and
`destruct_components()` when it goes.

### Persistence

`component_info` (type -> attrs) is a variable of the entity and travels in
its savefile; the live components are static and re-cloned on restore. Before
every save the entity pulls each component's `query_auto_load_attributes()`
into it; on restore each one gets them back through
`init_auto_load_attributes()`. A component never saves itself.

### Hooks

A component can take part in the entity's own functions. It lists them in
`query_hooks()` as `([ function : HOOK_PRIORITY_* ])` and answers each in
`hook_<function>(mixed * args)`. The entity sorts each function's chain by
priority (lower first, ties in load order) and runs it in one of two ways:

- `run_pipeline(func, args)`: each hook returns the args, possibly changed,
  for the next. A location runs its exits through it: a gate can stop the
  move, a maze can change where it leads.
- `run_reduce(func, args, acc, combinator)`: each hook returns a piece, folded
  into `acc` with `_concat_string`, `_sum_int` or `_any_true`. A location builds
  its long, short and light this way. A piece `({ HOOK_EXCLUSIVE, value })`
  replaces everything gathered so far.

An NPC runs three chains in a fight (`/lib/npc.c`): `choose_effect`, a pipeline over
the context of what it casts (see `lib/living/combat.md`), `flee`, a reduce
of votes with the `_flee_verdict` combinator, where a veto always wins, and
`extra_attacks`, a reduce with `_sum_int` of the extra blows per round each
component adds (see "Extra attacks" in `lib/living/combat.md`).

#### The strategy component

`strategy` (`/lib/npc/components/strategy.c`) holds one clone of a strategy, the
state machine of a boss (`/lib/npc/strategy.c` is the base; a game's own live
in `/games/<game>/strategies/<id>.c`, the shared ones in `/lib/npc/strategies/`).
Template: `"strategy": { "id": "<id>" }`. It joins the `choose_effect` chain
(last), the `flee` chain and the `extra_attacks` chain (the strategy's `extra_attacks(attackee)`, 0 by default), passes on `placed`, `event_enter`, `event_exit`,
`event_fight_in_progress`, `event_revealed` and `died`, and runs a `call_out`
tick only while the current state asks for one. Only `id` and `home` (the
location file it returns to, set at the first placement) are persisted; a
restored NPC starts again from `placed()`.

A strategy declares the functions it owns in `query_owned()`, and the lower
level is off for them: `"wander"` (`query_staying_put` in `/lib/npc.c`),
`"follow"` (`event_exit` in `/lib/monster.c`), `"flee"`, `"choice"`, `"target"`
and `"hiding"` (the `hidden` component is dropped at placement).
`query_strategy_owns(what)` on the NPC answers it. A strategy never tries what
the NPC cannot do now: it picks from the usable effects and `use_skill` checks
`can_use_effect` first.

#### The transform and apparition components

`transform` (`/lib/npc/components/transform.c`) replaces its NPC with another
one made from a template when it is attacked, defeated (hit points under a
percentage) or killed, with or without the corpse of the original. It hears
`event_fight_in_progress` for the first two and `died` / `second_life` (forwarded
by `/lib/npc.c`) for the third. `apparition` (`/lib/npc/components/apparition.c`)
makes an NPC a timed scene: texts and items at given seconds, then it vanishes;
it can be intangible (`/lib/obj/shadows/intangible.c`). Attributes of both:
`reference/npc-template.md`, component list.

#### The rideable component

`rideable` (`/lib/npc/components/rideable.c`) makes an NPC a mount. Its attributes
are the spec of the mount (the kind, the seats, the speed, what it may cross;
`<living/riding.h>`), `/lib/npc.c` answers `query_rideable()` with them, and the
riding handler (`/lib/handlers/riding.c`) does everything else. The component
gives the NPC the verbs of its kind (`verbs_board`, `verbs_dismount` of the row
in the mounts table), unseats the riders when the NPC dies, is destructed or
loses the component, and tells the handler when the NPC is moved away from
them (`event_moved`). Template: `"rideable": { "kind": "horse" }`. Details:
`/lib/living/riding.md`.

### Verbs

A component stands nowhere, so it cannot carry a verb. One that wants a verb
lists it in `query_component_actions()` as `([ verb : function ])`; the entity
adds the action and calls that function on the component. Reseeding a live
component (`add_component`) asks for its verbs again, and dropping it removes
them.

### The mount shop

`mount-shop` (`/lib/location/components/mount-shop.c`) sells mounts: its attribute `stock` lists
the templates or files on sale with their price, and its verbs (`list`, `examine`, `buy`, from
`query_component_actions`) make the mount in the location, tied to the buyer and saved in a file of theirs by the
riding handler. A mount is named by what it answers to or by its number; when several answer, the one whose short is exactly what was typed wins, otherwise the shop lists them with their numbers and does nothing. Details: `/lib/living/riding.md`.

### Location components that act on movement

A location passes `event_enter`, `event_exit` and `event_heart_beat` (a living
in it has had another heart_beat: acid and fire burn, water drowns and drags) on to its
components (`run_on_components`), and asks `query_exit_refusal(dir, who)` of the ones that
can stop a typed exit (`bridge`, `jail`, `swamp`, `desert`, `quicksand`); a move by `force_exit` skips
that question.

- `acid` (`/lib/location/components/acid.c`): a pool of acid. Whoever enters
  takes `4 + random(10)` damage of type acid, and `4 + random(8)` more while
  they stay; the acid resistance of the living (`query_resistance`) lowers
  both. A living burns at most once every `LOCATION_BURN_PULSE` (5) seconds per
  damage type, wherever it walks: the time of its last burn is the static
  property `LOCATION_BURN_PROP + type` on the living
  (`include/room/location.h`). The stay is counted on `event_heart_beat`, so a
  monster whose heart_beat is off burns no more. A room becomes one by answering
  `query_acid_pool()` with 1 (`room2loc` adds the component), or
  `components add acid <files>`.
- `fire` (`/lib/location/components/fire.c`): a burning location. Same
  structure as `acid`, with damage of type fire (`6 + random(10)` on entering
  and while staying, at most once every 5 seconds; fire resistance lowers it). Permanent, or
  timed (`duration` seconds, kept as an absolute end time) and optionally
  quenchable: `douse(seconds)` takes time off a timed quenchable fire. It keeps
  the decorative fixture `/lib/obj/flames.c` in the location while it burns. A
  room becomes one by answering `query_fire()` with 1 (permanent, not
  quenchable); a spell adds it with `add_component`. Details: `fire.md` beside
  the component.
- `mountain` (`/lib/location/components/mountain.c`): steep rock; it only marks
  the terrain for the world map. Optional kind `MOUNTAIN_KIND_VOLCANO`
  (`set_kind`, saved with the location); a sector whose mountain locations are
  mostly volcano is drawn as a volcano (same triangle, `COLOUR_MAP_VOLCANO`)
  while its sector type stays mountain. A room declares it by answering
  `query_volcano()` with 1 (`room2loc` attaches the component or sets the kind).
- `mine` (`/lib/location/components/mine.c`): a mining working, on the surface
  (quarry, open pit, mine camp or mouth) or below it (galleries and shafts); it
  only marks the terrain. Classifier `kind` (`quarry | pit | camp | mouth |
  gallery | shaft`, `set_kind`, saved with the location). A sector whose
  locations are mostly mine is drawn with the `GLYPH_MAP_MINE` glyph in
  `COLOUR_MAP_MINE`, on the surface and on the levels below ground. A gallery
  carries `underground` as well. There is no room-side declaration: attach it
  with `components add mine <files>`.
- `swamp` (`/lib/location/components/swamp.c`): the mud holds back whoever
  tries to leave, with a chance that falls as strength plus dexterity rises
  (over 50: never, 41-50: 20%, 36-40: 30%, 31-35: 40%, 30 or less: 50%). A race
  whose object answers `query_swamp_walker()` with 1 (a function of that race
  file alone, not of `/lib/race.c`) and a ghost are never held. A rider is judged
  by its mount: it is never held when the mount's race answers the same, or its
  spec says `swamp_walker`; otherwise the mount's strength plus dexterity decide.
- `desert` (`/lib/location/components/desert.c`): terrain for the world map (yellow `~`)
  with optional sand and mud, each off until its chance (`sand`, `mud`) is set. See
  `lib/location/components/desert.md`.
- `quicksand` (`/lib/location/components/quicksand.c`): open exits where every try to leave costs gp and may
  fail (`hold`, falling by `step`), while the sand hurts the players inside every `interval`. See
  `lib/location/components/quicksand.md`.

## The component

In the order things happen to it:

1. `create()`.
2. `set_type(type)`: stamped by the entity, the key it is kept by.
3. `init_auto_load_attributes(attrs)`: its saved state.
4. `initialize(entity)`: bound to its entity, then `query_entity()` returns it.
5. `components_ready()`: every component of the entity exists, for one that
   depends on another.
6. `placed()`: the entity is standing in the world.
7. `dest_me()`: the entity drops it or is going itself.

Every hook in that list is optional. `query_info()` gives a one-line summary for
the `components` command, `stats()` the component's part of the entity's stats.
