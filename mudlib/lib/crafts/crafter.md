# Crafters

A crafter makes things to order: a player brings the materials a recipe asks
for, pays its price, and gets the result. An alchemist, a smith who forges from
ore, a druid who carves a branch.

## Declaring one

The code is `/lib/crafts/crafter.c`. An NPC carries it through its component
`crafter`, declared in its template with the recipes and, if it is picky, the
quests a player must have completed before it deals with them:

    "components": {
      "crafter": {
        "craft_needs_quests": [ "<game>:<quest>" ],
        "craft_needs_guilds": [ "/games/<game>/obj/guilds/<guild>.c" ],
        "craft_recipes": [
          { "materials": { "/games/<game>/areas/<area>/items/<item>": 1 },
            "price": 500,
            "result": "/games/<game>/areas/<area>/items/<result>" }
        ]
      }
    }

Item paths are full paths without the `.c`. A material is counted by its
blueprint, so any clone of it will do. The price is in the base unit of money
(see the money handler) and may be 0.

Anything else (a monster, an item) can inherit the mixin directly and use
`add_recipe(materials, price, result)`, `set_needs_quests(list)` and the
other `set_needs_*` below.

## Upgrade recipes

A recipe may carry `upgrade` instead of `result`: it changes an item the player
already has instead of making a new one (Celebrimbor's enchantment is one).

    { "upgrade": { "kinds": ["weapon", "armour", "shield"],
                   "in_use": 1, "enchant": 1 },
      "materials": {},
      "price": 250000 }

- `kinds`: the sorts of item it takes, checked with `query_weapon()`,
  `query_armour()` and `query_shield()`.
- `in_use`: the item must be wielded or worn.
- `enchant`: the enchantment the item is left with (`set_enchant`). An item
  that already has that much or more is refused as already magic.

`upgrade_refusal(who, recipe, item)` in the mixin says why an item does not fit
(the `UPGRADE_*` reasons in `<crafts.h>`: dead, fighting, not carried, wrong
kind, not held or worn, already magic) and answers nil when it fits.
`craft(who, recipe, item)` checks it, takes materials and money, upgrades the
item and returns it; nothing is taken unless everything fits.

## Who it deals with

A crafter that needs quests is not a crafter at all to anybody who has not
completed every one of them: no mark, no hint, nothing listed. That is how a
first quest introduces somebody who then works to order.

It may also be limited to some guilds, races, jobs or citizenships, each a list
of object paths with the `.c`:

| template key | what the player must have |
|---|---|
| `craft_needs_guilds` | one of these guilds (`query_guild_ob()`) |
| `craft_needs_races` | one of these races (`query_race_ob()`) |
| `craft_needs_jobs` | one of these jobs among those held (`query_jobs()`) |
| `craft_needs_citizenships` | one of these cities (`query_city_ob()`) |

Within a list any one will do; every list named must be met, and so must the
quests. Whoever does not meet them sees no crafter, as with the quests.

## What the player sees

- The room listing marks a crafter with a cyan `[?]` (quest marks are yellow)
  for whoever it deals with.
- Looking at it adds a line saying it works to order and which command to type.
- `crafts` lists what the crafters in the room make, numbered.
  `crafts info <n>` shows the result, its materials and price, and what the
  player still lacks; `crafts commission <n>` takes the materials and the money
  and hands over the result. With only one recipe the number may be left out.
  For an upgrade, `crafts commission <n> <item>` names the item among the
  player's inventory (the one in use is preferred); with only one recipe in the
  room `crafts commission <item>` is enough.
- A crafter with an upgrade recipe also answers `entregar <item>` (`hand` /
  `deliver`): the component forwards it to the command, which performs the one
  upgrade recipe among the crafters in the room that takes that item.

The command finds the crafters through `handler("crafts")->crafter_of(ob)`,
which answers the NPC's component or the object itself.
