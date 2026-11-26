# Mines

The `mine` component (`/lib/location/components/mine.c`) marks a location as part
of a mining working. It votes `mine` in the sector tallies of the world map (the
pick and hammer glyph) and lets ores lie in the places where the rock is worked.
A gallery below ground carries it next to `underground` (kind `cave`, `tunnel` or
`dungeon`); the surface parts (quarry, pit, camp, mouth) usually carry `outside`.

## Kind

The component's `kind` names the part of the working (`set_kind`, saved as `kind`;
default `gallery`):

| kind | what it is | ores lie there |
|---|---|---|
| `quarry` | a quarry | yes |
| `pit` | an open pit | yes |
| `gallery` | a gallery or tunnel being dug | yes |
| `shaft` | a shaft, a hoist, a hole going down | yes |
| `mouth` | the way into a mine | no |
| `camp` | a mine camp, a foreman's hut | no |

It is attached by hand (`components add mine <files>`), never by the conversion.
The default kind is `gallery`; any other kind is set on the component
(`query_component_by_type("mine")->set_kind("shaft")` then `components_changed()`).

## Ores

A player walking in may find a lump of ore lying there (`event_enter`): not while
one lies in the location already, and not twice within `MINE_ORE_WAIT` seconds
(300); each time `MINE_ORE_CHANCE` in a hundred (35). The lump is transient: it is
not saved, and goes with the location. Only the kinds that dig ore (`quarry`,
`pit`, `gallery`, `shaft`; `query_digs_ore()`) roll one.

## The game's mining table

`table("mining", location)` must answer:

- `query_ores(kind, place)` -> object paths of the ores that lie in that kind of
  working, each repeated as many times as its weight; `place` is the location, so
  the table may look at its area or other components

A game without the table, or a kind with no ores, grows none. `query_ores()` of the
component answers the paths that apply to the location.

RL Aeternum (`games/rl-aeternum/tables/mining.c`): quarries hold only `stone`; the
other kinds hold every mineral of `obj/minerals/`, each weighted by its own
`query_frequency()` (rock salt the most, diamond the least).
