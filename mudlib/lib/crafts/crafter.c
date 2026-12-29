// crafter.c -- what somebody who makes things to order knows and does.
//
// A crafter has recipes: some materials, a price and what comes out of them. A
// player brings the materials, pays, and gets the thing made. The crafts
// command is what finds the crafters in a room and asks them; the crafter owns
// no verbs.
//
// Carried by an npc through its component (/lib/npc/components/crafter.c), and
// by anything else that inherits this directly. Declared, for an npc, in its
// template:
//
//   "crafter" : ([ "craft_recipes": ({ ([ "materials": ([ "<item>": 1 ]),
//                                         "price": 500,
//                                         "result": "<item>" ]) }),
//                  "craft_needs_quests": ({ "<game>:<quest>" }),
//                  "craft_needs_guilds": ({ "<guild object>.c" }) ])
//
// A recipe may carry "upgrade" instead of "result": it changes an item the
// player already has rather than making a new one.
//
//   ([ "upgrade": ([ "kinds": ({ "weapon", "armour", "shield" }),
//                    "in_use": 1, "enchant": 1 ]),
//      "materials": ([ ]), "price": 250000 ])
//
// "kinds" are the sorts of item it takes (weapon, armour, shield), "in_use"
// asks for the item to be wielded or worn, and "enchant" is the enchantment the
// item is left with: an item that already has that much or more is refused.
//
// Item paths are full paths without the .c. A crafter that needs quests only
// deals with whoever has completed all of them; one that names guilds, races,
// jobs or citizenships (object paths with the .c) only with whoever has one of
// each list it names. To anybody else it is not a crafter at all, with no mark,
// no hint and nothing to offer.

#include <language.h>
#include <crafts.h>

#define RECIPE_MATERIALS "materials"
#define RECIPE_PRICE     "price"
#define RECIPE_RESULT    "result"
#define RECIPE_UPGRADE   "upgrade"

#define UPGRADE_KINDS    "kinds"
#define UPGRADE_IN_USE   "in_use"
#define UPGRADE_ENCHANT  "enchant"

private mapping * recipes;
private string * needs_quests;
private string * needs_guilds, * needs_races, * needs_jobs, * needs_citizenships;

int query_crafter() { return 1; }

// Who makes the things: the carrier itself, or the npc a component belongs to.
object query_crafter_owner() { return this_object(); }

mapping * query_recipes() { return recipes ? recipes : ({ }); }
void set_recipes(mapping * list) { recipes = list; }

void add_recipe(mapping materials, int price, string result)
{
  if (!recipes)
    recipes = ({ });

  recipes += ({ ([ RECIPE_MATERIALS: materials,
                   RECIPE_PRICE: price,
                   RECIPE_RESULT: result ]) });
}

string * query_needs_quests() { return needs_quests ? needs_quests : ({ }); }
void set_needs_quests(string * list) { needs_quests = list; }

string * query_needs_guilds() { return needs_guilds ? needs_guilds : ({ }); }
void set_needs_guilds(string * list) { needs_guilds = list; }

string * query_needs_races() { return needs_races ? needs_races : ({ }); }
void set_needs_races(string * list) { needs_races = list; }

string * query_needs_jobs() { return needs_jobs ? needs_jobs : ({ }); }
void set_needs_jobs(string * list) { needs_jobs = list; }

string * query_needs_citizenships()
{
  return needs_citizenships ? needs_citizenships : ({ });
}
void set_needs_citizenships(string * list) { needs_citizenships = list; }

/**
 * Whether somebody holds one of the paths a list asks for; an empty list asks
 * for nothing.
 *
 * @param held the object paths somebody holds
 * @param list the paths the crafter accepts
 */
private int holds_one_of(mixed * held, string * list)
{
  if (!sizeof(list))
    return 1;

  return sizeof(held & list) > 0;
}

// Whether this crafter deals with somebody: every quest it needs completed,
// and one of each list of guilds, races, jobs and citizenships it names.
int deals_with(object who)
{
  string * quests;
  int i;

  if (!who)
    return 0;

  quests = query_needs_quests();
  for (i = 0; i < sizeof(quests); i++)
    if (!who->has_completed_quest(game_name(who), quests[i]))
      return 0;

  // the values may be nil (no guild, no citizenship): left uncast on purpose
  if (!holds_one_of(({ who->query_guild_ob() }), query_needs_guilds()) ||
      !holds_one_of(({ who->query_race_ob() }), query_needs_races()) ||
      !holds_one_of(map_values(who->query_jobs()), query_needs_jobs()) ||
      !holds_one_of(({ who->query_city_ob() }), query_needs_citizenships()))
    return 0;

  return 1;
}

// The recipes somebody may ask for: all of them, or none.
mapping * recipes_for(object who)
{
  return deals_with(who) ? query_recipes() : ({ });
}

// How many of a material somebody carries.
private int carried(object who, string path)
{
  object * inv;
  int i, n;

  inv = all_inventory(who);
  for (i = 0; i < sizeof(inv); i++)
    if (base_name(inv[i]) == path)
      n++;

  return n;
}

// What is missing for somebody to commission a recipe: the materials they lack,
// as path -> how many more, and whether they can pay.
mapping missing_for(object who, mapping recipe)
{
  mapping out, materials;
  string * paths;
  int i, have;

  out = ([ ]);
  materials = recipe[RECIPE_MATERIALS];
  paths = map_indices(materials);

  for (i = 0; i < sizeof(paths); i++)
  {
    have = carried(who, paths[i]);
    if (have < materials[paths[i]])
      out[paths[i]] = materials[paths[i]] - have;
  }

  return out;
}

int can_afford(object who, mapping recipe)
{
  return (int)who->query_value() >= recipe[RECIPE_PRICE];
}

/**
 * Whether a recipe changes an item the player brings, instead of making one.
 */
int is_upgrade(mapping recipe)
{
  return mappingp(recipe[RECIPE_UPGRADE]);
}

// Whether an item is one of the kinds an upgrade takes.
private int fits_kinds(mapping upgrade, object item)
{
  string * kinds;
  int i;

  kinds = upgrade[UPGRADE_KINDS];
  if (!pointerp(kinds))
    return 0;

  for (i = 0; i < sizeof(kinds); i++)
    if ((kinds[i] == "weapon" && item->query_weapon()) ||
        (kinds[i] == "armour" && item->query_armour()) ||
        (kinds[i] == "shield" && item->query_shield()))
      return 1;

  return 0;
}

/**
 * Whether an item is of a kind an upgrade recipe takes, whatever its state.
 *
 * @param recipe an upgrade recipe
 * @param item the item to check
 */
int upgrade_takes(mapping recipe, object item)
{
  return item && is_upgrade(recipe) && fits_kinds(recipe[RECIPE_UPGRADE], item);
}

/**
 * Among the items somebody carries, the one the words name; if several match,
 * the one in use is preferred.
 *
 * @param who the player
 * @param words what the player typed to name the item
 * @return the item, or nil when nothing carried matches
 */
object find_item(object who, string words)
{
  object * inv;
  object item;
  int i;

  if (!who || !words || !strlen(words))
    return nil;

  inv = all_inventory(who);
  item = nil;
  for (i = 0; i < sizeof(inv); i++)
    if (inv[i]->id(words) &&
        (!item || (!item->query_in_use() && inv[i]->query_in_use())))
      item = inv[i];

  return item;
}

/**
 * Why an item does not fit an upgrade recipe for somebody.
 *
 * @param who the player asking
 * @param recipe an upgrade recipe
 * @param item the item they bring
 * @return one of the UPGRADE_* reasons in <crafts.h>, or nil when it fits
 */
string upgrade_refusal(object who, mapping recipe, object item)
{
  mapping upgrade;
  object owner;

  upgrade = recipe[RECIPE_UPGRADE];
  owner = query_crafter_owner();

  if (who->query_dead())
    return UPGRADE_DEAD;

  if (who->query_is_fighting() || (owner && owner->query_is_fighting()))
    return UPGRADE_FIGHTING;

  if (!item || environment(item) != who)
    return UPGRADE_NOT_CARRIED;

  // only equipment has an enchantment to raise
  if (!fits_kinds(upgrade, item))
    return UPGRADE_WRONG_KIND;

  // it must be in use, so what is handed over is really the player's gear
  if (upgrade[UPGRADE_IN_USE] && !item->query_in_use())
    return item->query_weapon() ? UPGRADE_NOT_HELD : UPGRADE_NOT_WORN;

  if ((int)item->query_enchant() >= upgrade[UPGRADE_ENCHANT])
    return UPGRADE_ALREADY;

  return nil;
}

// Takes the materials (never the item itself) and the money of a recipe.
private void take_price(object who, mapping recipe, object item)
{
  mapping materials;
  string * paths;
  object * inv;
  int i, j, left;

  materials = recipe[RECIPE_MATERIALS];
  paths = map_indices(materials);
  inv = all_inventory(who);

  for (i = 0; i < sizeof(paths); i++)
  {
    left = materials[paths[i]];
    for (j = 0; j < sizeof(inv) && left > 0; j++)
      if (inv[j] && inv[j] != item && base_name(inv[j]) == paths[i])
      {
        inv[j]->dest_me();
        left--;
      }
  }

  if (recipe[RECIPE_PRICE] > 0)
    who->pay_money(handler("money")->create_money_array(recipe[RECIPE_PRICE]));
}

/**
 * Make a recipe for somebody: take the materials and the money and hand over
 * the result. For an upgrade recipe the item is the one brought, and it is
 * returned changed. Nothing is taken unless everything fits.
 *
 * @param who the player
 * @param recipe the recipe
 * @param item the item to upgrade, for an upgrade recipe
 * @return the new (or upgraded) object, or nil when anything is missing
 */
object craft(object who, mapping recipe, varargs object item)
{
  object made;

  if (!who || !deals_with(who) || map_sizeof(missing_for(who, recipe)) ||
      !can_afford(who, recipe))
    return nil;

  if (is_upgrade(recipe))
  {
    if (upgrade_refusal(who, recipe, item))
      return nil;

    take_price(who, recipe, item);
    item->set_enchant(recipe[RECIPE_UPGRADE][UPGRADE_ENCHANT]);
    return item;
  }

  made = clone_object(recipe[RECIPE_RESULT]);
  if (!made)
    return nil;

  take_price(who, recipe, nil);

  if (made->move(who))
    made->move(environment(who));

  return made;
}

// What looking at the crafter adds, for whoever it deals with.
string query_craft_hint(object who)
{
  if (!who || !sizeof(recipes_for(who)))
    return "";

  return _LANG_CRAFTER_HINT;
}

string extra_look() { return query_craft_hint(this_player()); }
