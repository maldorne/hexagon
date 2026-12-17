// crafts -- what the crafters standing here make to order, and commissioning it.
//
// 10/2026 - Created for Hexagon, neverbot. The crafters in the room are found
//           by this command, as the quests command finds the quest givers, and
//           every decision is asked of the crafter itself.

#include <mud/cmd.h>
#include <language.h>
#include <crafts.h>

inherit CMD_BASE;

void setup()
{
  set_aliases(_LANG_CMD_CRAFTS_ALIAS);
  set_usage(_LANG_CMD_CRAFTS_SYNTAX);
  set_help(_LANG_CMD_CRAFTS_HELP);
}

// Every recipe on offer here to `me`, numbered by its place in this list:
// ({ ({ crafter carrier, crafter code, recipe }), ... })
private mixed * entries(object me)
{
  object * here;
  object crafts;
  mixed * out;
  int i, j;

  out = ({ });
  if (!environment(me))
    return out;

  crafts = handler("crafts");
  here = all_inventory(environment(me));

  for (i = 0; i < sizeof(here); i++)
  {
    object code;
    mapping * recipes;

    code = crafts->crafter_of(here[i]);
    if (!code)
      continue;

    recipes = code->recipes_for(me);
    for (j = 0; j < sizeof(recipes); j++)
      out += ({ ({ here[i], code, recipes[j] }) });
  }

  return out;
}

// The short of an item blueprint, as a player reads it.
private string item_name(string path)
{
  object ob;

  ob = nil;
  catch(ob = load_object(path));
  return ob ? (string)ob->query_short() : path;
}

private string price_text(int price)
{
  if (price <= 0)
    return _LANG_CMD_CRAFTS_FREE;
  return handler("money")->money_value_string(price);
}

private string materials_text(mapping materials)
{
  string * paths, * parts;
  int i;

  parts = ({ });
  paths = map_indices(materials);
  for (i = 0; i < sizeof(paths); i++)
    parts += ({ (materials[paths[i]] > 1 ? materials[paths[i]] + " x " : "") +
                item_name(paths[i]) });

  return implode(parts, ", ");
}

// Kinds of item an upgrade takes, as a player reads them: "a, b or c".
private string kinds_text(string * kinds)
{
  string * names;
  int i;

  names = ({ });
  for (i = 0; i < sizeof(kinds); i++)
    names += ({ _LANG_CMD_CRAFTS_KIND_NAMES[kinds[i]] ? _LANG_CMD_CRAFTS_KIND_NAMES[kinds[i]] : kinds[i] });

  if (sizeof(names) < 2)
    return implode(names, "");

  return implode(names[.. sizeof(names) - 2], ", ") + _LANG_CMD_CRAFTS_OR +
         names[sizeof(names) - 1];
}

// The line that names a recipe: what it makes, or what it does to an item.
private string recipe_name(mapping recipe)
{
  string what;
  int level;

  if (!recipe["upgrade"])
    return item_name(recipe["result"]);

  what = kinds_text(recipe["upgrade"]["kinds"]);
  level = recipe["upgrade"]["enchant"];
  return _LANG_CMD_CRAFTS_UPGRADE_NAME;
}

private int list_all(object me, mixed * list)
{
  string out, name;
  object last;
  mapping seen;
  int i;

  if (!sizeof(list))
  {
    write(_LANG_CMD_CRAFTS_NONE);
    return 1;
  }

  // how many recipes of each crafter make the same thing
  seen = ([ ]);
  for (i = 0; i < sizeof(list); i++)
  {
    name = object_name(list[i][0]) + ":" + recipe_name(list[i][2]);
    seen[name] = (seen[name] ? seen[name] : 0) + 1;
  }

  out = "";
  last = nil;
  for (i = 0; i < sizeof(list); i++)
  {
    if (list[i][0] != last)
    {
      last = list[i][0];
      out += _LANG_CMD_CRAFTS_FROM;
    }
    out += "  [%^BOLD%^" + (i + 1) + "%^RESET%^] " + recipe_name(list[i][2]);

    // the same thing made from different materials: say which ones
    if (seen[object_name(list[i][0]) + ":" + recipe_name(list[i][2])] > 1 &&
        map_sizeof(list[i][2]["materials"]))
      out += _LANG_CMD_CRAFTS_FROM_MATERIALS;

    out += "\n";
  }

  write(out + _LANG_CMD_CRAFTS_LIST_FOOTER);
  return 1;
}

private int show_one(object me, mixed * entry)
{
  mapping recipe, missing;
  object made;
  string out, what;
  int level;

  recipe = entry[2];

  if (recipe["upgrade"])
  {
    what = kinds_text(recipe["upgrade"]["kinds"]);
    level = recipe["upgrade"]["enchant"];
    out = "%^BOLD%^" + recipe_name(recipe) + "%^RESET%^\n";
    out += wrap(_LANG_CMD_CRAFTS_UPGRADE_INFO, me->user()->query_cols());
    if (recipe["upgrade"]["in_use"])
      out += _LANG_CMD_CRAFTS_UPGRADE_IN_USE;
    if (map_sizeof(recipe["materials"]))
      out += _LANG_CMD_CRAFTS_NEEDS + materials_text(recipe["materials"]) + "\n";
  }
  else
  {
    made = nil;
    catch(made = load_object(recipe["result"]));

    out = "%^BOLD%^" + item_name(recipe["result"]) + "%^RESET%^\n";
    if (made)
      out += wrap(made->query_long(), me->user()->query_cols());
    out += _LANG_CMD_CRAFTS_NEEDS + materials_text(recipe["materials"]) + "\n";
  }
  out += _LANG_CMD_CRAFTS_COSTS + price_text(recipe["price"]) + "\n";

  missing = entry[1]->missing_for(me, recipe);
  if (map_sizeof(missing))
    out += _LANG_CMD_CRAFTS_YOU_LACK + materials_text(missing) + "\n";
  else if (!entry[1]->can_afford(me, recipe))
    out += _LANG_CMD_CRAFTS_CANNOT_PAY;

  write(out);
  return 1;
}

// Commissions a recipe; `words` name the item an upgrade recipe works on.
private int commission(object me, mixed * entry, string words)
{
  mapping recipe, missing;
  object made, who, item;
  string refusal;

  recipe = entry[2];
  who = entry[0];
  item = nil;

  if (entry[1]->is_upgrade(recipe))
  {
    if (!words || !strlen(words))
    {
      write(_LANG_CMD_CRAFTS_WHAT);
      return 1;
    }

    item = entry[1]->find_item(me, words);
    refusal = entry[1]->upgrade_refusal(me, recipe, item);
    if (refusal)
    {
      write(_LANG_CMD_CRAFTS_REFUSALS[refusal]);
      return 1;
    }
  }

  missing = entry[1]->missing_for(me, recipe);
  if (map_sizeof(missing))
  {
    write(_LANG_CMD_CRAFTS_YOU_LACK + materials_text(missing) + "\n");
    return 1;
  }

  if (!entry[1]->can_afford(me, recipe))
  {
    write(_LANG_CMD_CRAFTS_CANNOT_PAY);
    return 1;
  }

  made = entry[1]->craft(me, recipe, item);
  if (!made)
  {
    write(_LANG_CMD_CRAFTS_FAILED);
    return 1;
  }

  if (item)
  {
    write(_LANG_CMD_CRAFTS_UPGRADE_DONE_ME);
    tell_room(environment(me), _LANG_CMD_CRAFTS_UPGRADE_DONE_ROOM, ({ me }));
    return 1;
  }

  write(_LANG_CMD_CRAFTS_DONE_ME);
  tell_room(environment(me), _LANG_CMD_CRAFTS_DONE_ROOM, ({ me }));
  return 1;
}

/**
 * The shortcut for handing an item over (called by the crafter component's
 * deliver verb): performs the one upgrade recipe, among the crafters here,
 * that takes that item.
 *
 * @param me the player
 * @param str the words naming the item
 * @return 1 when the command was handled
 */
int deliver(object me, string str)
{
  mixed * list, * fitting;
  object item;
  int i;

  if (!me)
    return 0;

  list = entries(me);
  fitting = ({ });
  for (i = 0; i < sizeof(list); i++)
    if (list[i][1]->is_upgrade(list[i][2]))
      fitting += ({ list[i] });

  if (!sizeof(fitting))
    return 0;

  if (!str || !strlen(str))
  {
    write(_LANG_CMD_CRAFTS_DELIVER_WHAT);
    return 1;
  }

  // the recipes that take the item, whatever its state; none or several are
  // answered by the first crafter, whose refusal says why
  item = fitting[0][1]->find_item(me, str);
  list = ({ });
  for (i = 0; i < sizeof(fitting); i++)
    if (fitting[i][1]->upgrade_takes(fitting[i][2], item))
      list += ({ fitting[i] });

  if (sizeof(list) > 1)
  {
    write(_LANG_CMD_CRAFTS_AMBIGUOUS);
    return 1;
  }

  return commission(me, sizeof(list) ? list[0] : fitting[0], str);
}

static int cmd(string str, object me, string verb)
{
  mixed * list;
  string * words;
  int n, rest;

  list = entries(me);
  words = explode(str ? str : "", " ") - ({ "" });

  if (!sizeof(words))
    return list_all(me, list);

  n = 0;
  rest = 2;
  if (sizeof(words) > 1)
    sscanf(words[1], "%d", n);
  // with only one recipe here, the number may be left out
  if (!n && sizeof(list) == 1)
  {
    n = 1;
    rest = 1;
  }

  if (n < 1 || n > sizeof(list))
  {
    notify_fail(_LANG_CMD_CRAFTS_NO_SUCH);
    return 0;
  }

  if (member_array(words[0], _LANG_CMD_CRAFTS_INFO_WORDS) != -1)
    return show_one(me, list[n - 1]);

  if (member_array(words[0], _LANG_CMD_CRAFTS_ORDER_WORDS) != -1)
    return commission(me, list[n - 1], implode(words[rest ..], " "));

  notify_fail(_LANG_CMD_CRAFTS_SYNTAX + "\n");
  return 0;
}
