# Shops: what they buy

A shop room (`/lib/ventures/shop.c`) and the shop component of a location
(`/lib/location/components/shop.c`) share `/lib/ventures/shop-inventory.c`, which
decides what the shop buys with `check_sell(ob)`.

- `set_shop_buys(filters)`: the item must pass any of these filters. Empty: the
  shop buys everything but remains (items answering `query_remains()`: corpses,
  body parts and the like), which only a buy filter asking for them lets in.
- `set_shop_refuses(filters)`: the item must pass none of these, even when it
  passes a buy filter.

A filter is a mapping of the keys in `<room/ventures.h>`. The item passes it when
every key holds; a key holding a list holds when any of its values does. A bare
string stands for a `SHOP_FILTER_FUNCTION` filter.

| key | holds when |
|---|---|
| `SHOP_FILTER_FUNCTION` | the item answers nonzero to that function (`"query_herb"`) |
| `SHOP_FILTER_MATERIAL` | it is made of that material or a subtype of it (`MAT_WOOD` takes `"wood:eog"`), through the `is_material` of the game's materials table |
| `SHOP_FILTER_MIN_VALUE`, `SHOP_FILTER_MAX_VALUE` | its value is at least / at most that |
| `SHOP_FILTER_WEAPON` | it is a weapon whose base weapon or family is that |
| `SHOP_FILTER_ARMOUR` | it is an armour whose base armour or armour type is that |
| `SHOP_FILTER_SHIELD` | it is a shield of that base shield |
| `SHOP_FILTER_NAME` | it answers `id()` to that |
| `SHOP_FILTER_PATH` | its file is under that directory |
| `SHOP_FILTER_ENCHANTED` | `1`: it is enchanted; `-1`: it is not |

```c
// cloth and leather armours only
set_shop_buys(({ ([ SHOP_FILTER_FUNCTION : "query_armour",
                    SHOP_FILTER_MATERIAL : ({ MAT_CLOTH, MAT_LEATHER }) ]) }));
// everything but corpses
set_shop_refuses(({ "query_corpse" }));
```

Both lists are saved with the component and copied from the room when it is
converted to a location. A room can still override `check_sell` with a rule of
its own.
