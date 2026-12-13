# Quicksand

`/lib/location/components/quicksand.c` (type `LOCATION_COMPONENT_QUICKSAND`,
`"quicksand"`): ground that swallows whoever falls in it. The exits are open,
but every try to leave may fail, and a player who stays sinks and loses hp. It
is not the desert's soft sand (`desert.md`, the `sand` option), which only costs
a step now and then.

## Settings

Saved with the component (`query_auto_load_attributes`); a caller seeding it
gives the same names, and a missing one keeps its default:

- `hold` (default 90): percent chance, at the start, that a try to leave fails.
- `step` (default 20, at least 1): how much the hold of a living falls with each
  of its failed tries. The hold reaches 0 after enough tries, so the living
  always gets out.
- `gp_cost` (default 2): gp spent on every try, whether it works or not.
- `damage` (default 2): hp each player loses on every tick.
- `interval` (default 7, at least 1): seconds between two ticks.

    components add quicksand hold=90 step=20 gp_cost=2 damage=2 interval=7

## A try to leave

`lib/location.c` asks `query_exit_refusal(dir, who)` of the component before
every typed exit (a move by `force_exit` skips it). Each try:

1. A living with less gp than `gp_cost` is told `_LANG_QUICKSAND_TIRED` and
   stays; nothing is spent and its hold does not change.
2. Otherwise `gp_cost` is spent.
3. The try fails with the living's own hold, as a percentage: the living is told
   `_LANG_QUICKSAND_HELD`, stays, and its hold falls by `step`. When it does not
   fail the move goes on as any other exit.

The hold of a living is not saved: it starts at `hold` when the living enters
(`event_enter`) and is dropped when it leaves (`event_exit`).

## Sinking

When a player that the sand holds enters, a chain of `call_out("sink",
interval)` starts (the function is public, because a static one never runs).
Each tick, every such player inside gets `_LANG_QUICKSAND_SINK` and loses
`damage` hp, which may kill it. The chain goes on only while a held player is
inside.

## Who is held

Only players that are alive. NPCs are never held nor hurt; neither is a ghost, a
race whose object answers `query_desert_walker()` with 1, nor a rider whose
mount walks sand freely (`RIDE_DESERT_WALKER`, see `lib/living/riding.md`). The
check is `query_walks_sand(who)` of `/lib/location/sand-walker.c`, which this
component shares with `desert`.

API: `query_hold()`, `query_step()`, `query_gp_cost()`, `query_damage()`,
`query_interval()` and their `set_` counterparts, `query_exit_refusal(dir,
who)`.
