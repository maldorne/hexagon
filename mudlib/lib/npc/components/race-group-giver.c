// race-group-giver.c -- the NPC that gives a new character the group of their
// people (a clan, a house, a tribe), as an NPC component.
//
// The character walks up to it after the quest that closes their starting
// zone and says what they choose. `choose` alone lists the groups of their
// race: the ones they may take and, for the others, why not. `choose <group>`
// takes one. The roster, the policy of the race and the sponsorships are the
// race groups handler's; this component only talks.
//
// Attributes:
//   "required_quest" - quest id ("<game>:<quest>") that has to be completed
//                      first; without it anybody may choose
//   "races"          - race ids it serves; without them every race
//   "announce"       - what the NPC says when somebody is given a group, with
//                      $player$ and $group$ for the names

#include <living/race-groups.h>
#include <language.h>

inherit component "/lib/npc/component.c";

private string required_quest, announce;
private string * served_races;

void create()
{
  component::create();
  required_quest = "";
  announce = "";
  served_races = ({ });
}

mapping query_component_actions()
{
  mapping out;
  string * verbs;
  int i;

  out = ([ ]);
  verbs = _LANG_RACE_GROUP_GIVER_VERBS;

  for (i = 0; i < sizeof(verbs); i++)
    out[verbs[i]] = "do_choose";

  return out;
}

// Whether the NPC serves the race of somebody: by race id, and a lineage
// counts as its base race too.
private int serves(object who)
{
  if (!sizeof(served_races))
    return 1;

  return member_array(who->query_race_id(), served_races) != -1 ||
         member_array(who->query_base_race_id(), served_races) != -1;
}

// Whether somebody has finished the quest that comes first.
private int quest_done(object who)
{
  string game;

  if (!strlen(required_quest))
    return 1;

  game = game_name(who);

  return who->has_completed_quest(game, required_quest);
}

// The group of a list of options the words name: its name, its short, or a
// part of the short that only one of them has.
private string match_group(object handler_ob, mapping options, string words)
{
  string * ids, found;
  string short;
  int i;

  words = lower_case(words);
  ids = map_indices(options);
  found = "";

  for (i = 0; i < sizeof(ids); i++)
  {
    short = lower_case(handler_ob->query_group(ids[i])->query_short());

    if (ids[i] == words || short == words)
      return ids[i];

    if (strsrch(short, words) != -1)
    {
      if (strlen(found))
        return "";

      found = ids[i];
    }
  }

  return found;
}

// What the NPC says to somebody who asks what there is to choose.
private string listing(object handler_ob, mapping options)
{
  string * ids;
  string text, short;
  int i;

  ids = map_indices(options);
  text = _LANG_RACE_GROUP_GIVER_LIST_HEADER;

  for (i = 0; i < sizeof(ids); i++)
  {
    short = handler_ob->query_group(ids[i])->query_short();

    if (options[ids[i]][0])
      text += sprintf(_LANG_RACE_GROUP_GIVER_LIST_OPEN, short,
                      strlen(options[ids[i]][1]) ? " (" + options[ids[i]][1] + ")" : "");
    else
      text += sprintf(_LANG_RACE_GROUP_GIVER_LIST_CLOSED, short, options[ids[i]][1]);
  }

  return text;
}

int do_choose(string str)
{
  object who, npc, handler_ob;
  mapping options;
  string id, err, line;

  who = this_player();
  npc = query_entity();

  if (!who || !npc || !who->query_player())
    return 0;

  handler_ob = handler(RACE_GROUPS_HANDLER, who);

  if (!serves(who))
  {
    npc->do_say(_LANG_RACE_GROUP_GIVER_NOT_YOURS);
    return 1;
  }

  if (!quest_done(who))
  {
    npc->do_say(_LANG_RACE_GROUP_GIVER_NOT_YET);
    return 1;
  }

  if (who->query_race_group_ob())
  {
    npc->do_say(_LANG_RACE_GROUP_GIVER_ALREADY);
    return 1;
  }

  options = handler_ob->query_join_options(who);

  if (!map_sizeof(options))
  {
    npc->do_say(_LANG_RACE_GROUP_GIVER_NOTHING);
    return 1;
  }

  if (!str || !strlen(str))
  {
    tell_object(who, listing(handler_ob, options));
    return 1;
  }

  id = match_group(handler_ob, options, str);

  if (!strlen(id))
  {
    npc->do_say(_LANG_RACE_GROUP_GIVER_UNKNOWN);
    return 1;
  }

  err = handler_ob->join(who, id);

  if (strlen(err))
  {
    npc->do_say(err);
    return 1;
  }

  line = strlen(announce) ? announce : _LANG_RACE_GROUP_GIVER_DEFAULT_ANNOUNCE;
  npc->do_say(replace(line, ({ "$player$", who->query_cap_name(),
                               "$group$", handler_ob->query_group(id)->query_short() })));

  return 1;
}

mapping query_auto_load_attributes()
{
  return component::query_auto_load_attributes() +
         ([ "required_quest" : required_quest, "races" : served_races,
            "announce" : announce ]);
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);

  if (!args)
    return;

  if (stringp(args["required_quest"]))
    required_quest = args["required_quest"];
  if (pointerp(args["races"]))
    served_races = args["races"];
  if (stringp(args["announce"]))
    announce = args["announce"];
}

mixed * stats()
{
  return component::stats() + ({ ({ "Required quest", required_quest }),
                                 ({ "Races", served_races }) });
}
