# balance

Dumps the numbers that balance a game to CSV, and serves a page that charts
them from the mud's own web server.

## Command

Admin level, `balance`:

```
balance [<game>]    the game of the room you are in by default
```

It evaluates, with the game's own code on a test monster (every stat at 13,
levels 1 to 20, power 1 to 3), the game's races, classes, guilds, jobs, the
spells and skills that damage or heal (`query_balance` of each effect), the
ones that change something for a while, buffs and debuffs
(`query_balance_modifiers`), the items that declare either, the npc templates
that use them, and the baselines they are measured against (hit points,
regeneration). How an effect or an item answers is in
`lib/obj/skills/skills.md` ("Balance"). A game adds columns to the baselines
with `query_balance_baselines(level)` in its master. The work is split in steps
(call_outs) and the command says when it is done.

## Where the data goes

One folder per game, `/games/<game>/docs/balance/`; a regenerated dump
overwrites it:

- `races.csv`, `classes.csv`, `baselines.csv`, `stat_bonuses.csv`: the
  baselines.
- `guilds.csv`, `jobs.csv`: what each guild and job teaches or relates, with
  the level.
- `effects.csv` (spells), `skills.csv`: what one cast damages or heals, one
  row per level and power.
- `modifiers.csv`: what one cast changes for a while, one row per change,
  level and power, spells and skills together.
- `items.csv`: what the items do, one row per entry and level of the user (a
  scroll at the level it is written with).
- `npcs.csv`: the npc templates that name an effect.

The attack effects of the templates that neither the spells table nor the
skills table lists are evaluated with the spells or with the skills, by their
type.

### modifiers.csv

| column | what |
|---|---|
| `effect`, `name`, `type` | the id of the spell or skill, its name, `spell` or `skill` |
| `kind` | `buff` when the change helps whoever carries it, `debuff` when it harms him (the sign of `average`) |
| `modifier`, `what` | what changes: a stat (`dex`), `to_hit`, `damage_bonus`, `ac`, a resistance (a damage type), a state (a property, a trait, a shadow) or a `cure` (a state it ends) |
| `on` | `target` or `caster`: who carries it |
| `level`, `power` | the level the effect is cast at (the one of the guild that teaches it) and the power, 1 minor to 3 major (empty for a skill) |
| `average`, `minimum`, `maximum` | the size of the change, negative for a malus; a state is 1 or -1 unless it has a size |
| `seconds` | how long it lasts, 0 when only something else ends it |
| `cost` | gp of the cast, as in `effects.csv` |
| `target_type`, `reach`, `intent`, `lockout_time` | as the effect declares them; the lockout is in heart_beats |
| `taught_by` | the guilds and jobs that teach it, `<guild>:<level>`, or relate it, `<guild>:related` |
| `npcs` | how many npc templates name it |
| `categories`, `file`, `note` | the spheres or schools with their levels, the file, what the numbers assume |

### items.csv

`item`, `name`, then `kind` (`damage`, `heal` or `gp` for what one use gives,
`buff` or `debuff` for a change), `modifier`, `what`, `on`, `level` (of the
user, or of the scroll), `power` (of a scroll), `average`, `minimum`,
`maximum`, `seconds`, `value` (the price of the item), `spell` (the one a
scroll holds), the extra numbers some have, `file` and `note`.

### npcs.csv

One row for each effect a template names: `template` (its id), `field` (where
it names it: `spells`, `attack_effects`, `skills` or `effect_chances`),
`effect`, `chance` (percent per heart_beat in a fight, empty for the shared
roll), `guild`, `guild_level`, `level`, `effect_file` and `file`. A template
that knows what its guild teaches (`guild_abilities`) has a row of its own,
with no effect: `guilds.csv` says what that is.

## Viewer

The package adds these routes to the mud's HTTP server (the `binary_port` of
the config), through `query_http_routes()` in its master:

```
/balance                    the games that have balance data
/balance/<game>/            the viewer page (www/balance.html)
/balance/<game>/files.json  names of the game's csv files
/balance/<game>/<name>.csv  one csv file
```

The page reads the CSVs in the browser (each one in its tables tab); any other
tool can read them too.

## Files

- `master.c`: the package object, and its HTTP routes.
- `src/balance.c`: the dump.
- `cmds/admin/balance.c`: the command.
- `net/balance.c`: the HTTP handler.
- `www/balance.html`: the viewer.
