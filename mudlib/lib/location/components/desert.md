# Desert

The `desert` component (`/lib/location/components/desert.c`) marks sand and
dunes, dry wastes and the oasis camps inside them. Like `plains` or `swamp` it
only names the ground for the world map, and it adds two optional behaviours:
quicksand and mud.

## World map

A location with the component votes `desert` in its sector's tally
(`SECTOR_TYPE_DESERT`, listed in `SECTOR_MAP_COMPONENTS` after swamp). A sector
whose dominant component is desert is drawn as a yellow `~` (`MAP_GLYPH_DESERT`,
`GLYPH_MAP_DESERT`, in `COLOUR_MAP_DESERT`, the colour of a beach coast); legend
row «Desierto» / «Desert». A city, a coast, many ruins, a way (road or path) or
a lake in the sector win over it; a river and the other terrains rank as for
plains. After attaching it, run `sectors glyphs`.

## Quicksand

Off by default. The component keeps `quicksand`, the percent chance (0 to 100,
saved with the component) that a typed exit is lost while the living stands in
it; 0 is no quicksand.

- The chance is the one for the weakest. A living whose strength plus dexterity
  is over 50 is held half as often.
- A ghost (a dead living) is never held. A race whose object answers
  `query_desert_walker()` with 1 is never held (a function of that race file
  alone, not of `/lib/race.c`). An NPC is never held either when its template
  says `"desert_walker": 1` (`set_desert_walker` / `query_desert_walker` of
  `/lib/monster.c`, set by `apply_template`): the way for the fauna of a desert
  whose race is shared with other places (a generic insect, reptile or animal).
- A rider is judged by its mount: it is never held when the mount answers
  `query_desert_walker()` (its template or its race) or its spec says
  `desert_walker` (`RIDE_DESERT_WALKER`, see `lib/living/riding.md`); otherwise
  the mount's strength and dexterity decide.
- The location asks `query_exit_refusal(dir, who)` before every typed exit
  (`lib/location.c`), so a move by `force_exit` is not held. A held living gets
  the message `_LANG_DESERT_STUCK` and stays where it is; the next try rolls
  again, so it gets out sooner or later.

## Mud

A second option, also off by default and also per location, for wet ground such
as the mud flats: `mud`, the percent chance (0 to 100, saved with the component)
that a typed exit is lost, with the message `_LANG_DESERT_MUD`. It is gentler
than quicksand: the chance is the same for everybody (strength and dexterity do
not change it) and it is rolled only when the quicksand did not hold the living.
The same exemptions apply (ghosts, `desert_walker` templates, `query_desert_walker()`
races, mounts by spec, template or race). The next try rolls again.

API: `query_quicksand()`, `set_quicksand(int chance)`, `query_stuck_chance(who)`,
`query_mud()`, `set_mud(int chance)`, `query_walks_sand(who)`.

## Attaching it

Plain desert, to the current location or to targets:

    components add desert
    components add desert <files>

With quicksand, the option goes after the type:

    components add desert quicksand=40
    components add desert quicksand=40 <files>
    components add desert mud=25 <files>

A location that already has the component keeps it; to change the chance,
`components remove desert` and add it again (`quicksand` and `mud` are two options of the same command). From code,
`add_component(LOCATION_COMPONENT_DESERT, ([ "quicksand": 40 ]))` does the same.
