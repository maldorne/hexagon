// crafter.c -- an npc that makes things to order, as a component.
//
// Everything a crafter knows and does comes from /lib/crafts/crafter.c; this
// file only adds what a component needs on top: being attached to an npc and
// saved with it. Declared in the npc template's components (see the mixin for
// the shape of the recipes).

inherit component "/lib/npc/component.c";
inherit crafter   "/lib/crafts/crafter.c";

#include <language.h>

void create()
{
  component::create();
}

// Looking at the npc tells whoever it deals with how to ask.
void initialize(object npc)
{
  component::initialize(npc);

  if (npc)
    npc->add_extra_look(this_object());
}

/**
 * The shortcut verb for handing an item over, only for a crafter that has
 * upgrade recipes: it exists near them and nowhere else.
 */
mapping query_component_actions()
{
  mapping out;
  string * verbs;
  mapping * list;
  int i, j;

  out = ([ ]);
  list = query_recipes();

  for (i = 0; i < sizeof(list); i++)
    if (is_upgrade(list[i]))
    {
      verbs = _LANG_CRAFTER_DELIVER_VERBS;
      for (j = 0; j < sizeof(verbs); j++)
        out[verbs[j]] = "do_deliver";
      break;
    }

  return out;
}

/**
 * The deliver verb: the crafts command finds the upgrade recipe that fits the
 * item among the crafters here and performs it.
 */
int do_deliver(string str)
{
  return (int)"/lib/cmds/player/crafts"->deliver(this_player(), str);
}

object query_crafter_owner() { return query_entity(); }

mapping query_auto_load_attributes()
{
  return component::query_auto_load_attributes() +
    ([ "craft_recipes"           : query_recipes(),
       "craft_needs_quests"      : query_needs_quests(),
       "craft_needs_guilds"      : query_needs_guilds(),
       "craft_needs_races"       : query_needs_races(),
       "craft_needs_jobs"        : query_needs_jobs(),
       "craft_needs_citizenships": query_needs_citizenships() ]);
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);

  if (!args)
    return;

  if (!undefinedp(args["craft_recipes"]))
    set_recipes(args["craft_recipes"]);
  if (!undefinedp(args["craft_needs_quests"]))
    set_needs_quests(args["craft_needs_quests"]);
  if (!undefinedp(args["craft_needs_guilds"]))
    set_needs_guilds(args["craft_needs_guilds"]);
  if (!undefinedp(args["craft_needs_races"]))
    set_needs_races(args["craft_needs_races"]);
  if (!undefinedp(args["craft_needs_jobs"]))
    set_needs_jobs(args["craft_needs_jobs"]);
  if (!undefinedp(args["craft_needs_citizenships"]))
    set_needs_citizenships(args["craft_needs_citizenships"]);
}
