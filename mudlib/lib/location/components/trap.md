# Trap component

`/lib/location/components/trap.c` (type `LOCATION_COMPONENT_TRAP`, `"trap"`): a
hidden trap that may spring on a player who enters the location. The component
holds what every trap shares; what a trap does is its kind, an object under
`/lib/location/traps/` named after it (`TRAP_KINDS_DIR` in `<room/trap.h>`).
The kinds are `pit` and `sting`.

## Settings

Saved with the component (`query_auto_load_attributes`, keys prefixed `trap_`):

- `kind`: the kind, `pit` by default.
- `direction`: the exit the trap concerns, down by default (`DIR_DOWN`).
- `difficulty`: 0 to 10, how hard it is to detect and disarm.
- `chance`: percent chance it springs when a living enters.
- `delay`: seconds between entering and springing.
- `message`: optional, what the victim reads when it springs, in place of the
  kind's own. It tells of the trap only, never of the place the victim ends in.

A seed (`add_component`, or `components add trap difficulty=3 chance=50
delay=2`) names them without the prefix. Not saved, so lost when the location
unloads: who detected the trap and whether it was disarmed.

The difficulty gives the value a roll has to reach, from
`TRAP_DIFFICULTY_VALUES` in `<room/trap.h>` (0 -> 10, 5 -> 60, 10 -> 100).

## When it springs

On every `event_enter`, a player who knows `detect-traps` first rolls for it at
no cost (the roll of the skill below): a success tells them the trap is there
and records them as having detected it, so it will not spring on them. Then
`chance` is rolled. If it hits, after `delay` seconds
(`delayed_fire`) the kind's `trigger` runs, provided the living is still in the
location. It never springs on an NPC, a ghost, a player that detected it since
the location loaded, or once it is disarmed.

## The pit

It takes the living through the exit `direction`, which the room declares
sealed (`"sealed": 1`), with `force_exit`: exit refusals do not stop a fall. The
living, the place left and the place reached read their own message. Once
disarmed, `attach_rope` puts a rope component on that exit that is not saved
with the location: `tie rope` opens the exit, `untie rope` seals it again, and
all of it is gone when the location unloads.

## Kinds

A kind is an object in `/lib/location/traps/<kind>.c`; the component is never
changed to add one. It answers:

- `string query_description(object trap)`: what a living that detected the trap
  reads.
- `void trigger(object who, object trap)`: the trap springs on `who`.
- `void disarmed(object trap)`: optional, the trap was disarmed.

`trap` is the component: `query_entity()` is the location, and `query_direction`,
`query_difficulty`, `attach_rope(dir)` and the rest of its API are there. The
strings of a kind go in the `.lang.<lang>.h` files of that directory.

## The sting

A bite, a sting or a dart from the walls (`sting`). The victim rolls
`random(20)` against their dexterity: under it, they dodge and read a neutral
line. Otherwise they read the trap's `message` (or a neutral line), the others
in the place see a wince, and they take piercing damage (through their
resistances) of 1 to `3 * difficulty + 2`: difficulty 9 stings up to 29. It
needs no exit and moves nobody, so it suits a stair, a corridor or a nest; a
`message` for it tells of the sting alone.

## Skills

Both are common percentage skills in `lib/obj/skills/`; a guild or job teaches
them. The roll is `ability + level / 2 + random(dex)`, and it beats the trap
when it reaches `query_difficulty_value()` (`query_skill_roll` in the
component).

- `detect-traps` (2 gp, not in combat, not hidden): a success tells the kind and
  place and records the living as having detected it. Missing by a wide margin
  (roll under half the value) sets it off, one time in three, at once. Any other
  failure says nothing was found.
- `disarm-traps` (2 gp): only on a trap the living detected. A success disarms
  it until the location unloads; a failure sets it off on them.
