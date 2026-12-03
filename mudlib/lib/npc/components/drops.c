// drops.c -- what an NPC leaves behind when it dies, as an NPC component.
//
// Things it does not carry in life (so it never wears or wields them) but that
// turn up when it falls: cloned onto the body, to end up in the corpse with the
// rest of what it carries, or onto the ground where it died. An optional line
// tells the room about it.
//
// Attributes:
//   "items"   - the files to clone, one each
//   "random"  - ([ file : weight ]): one more of them, drawn at random, a
//               file of weight 3 turning up three times as often as one of 1
//   "where"   - "body" (the default) or "room"
//   "message" - what the room sees as they turn up (optional)
//   "chance"  - percentage of deaths that drop anything (optional, 100 by default)
//   "requires" - ([ kind : value ]) conditions on who killed it (optional): the
//               drop happens only if one player who dealt the blow or was in
//               its attacker list when it died meets all of them. Kinds:
//               "quest" - the id of a quest the player has completed

inherit component "/lib/npc/component.c";

#define DROPS_REQ_QUEST "quest"

#define DROPS_ON_BODY "body"
#define DROPS_ON_ROOM "room"

private string * drop_items;
private mapping drop_random;
private string drop_where;
private string drop_message;
private int drop_chance;
private mapping drop_requires;

void create()
{
  component::create();
  drop_items = ({ });
  drop_random = ([ ]);
  drop_where = DROPS_ON_BODY;
  drop_message = nil;
  drop_chance = 100;
  drop_requires = ([ ]);
}

/**
 * Whether one player meets every requirement of the drop.
 *
 * @param  who  a player who took part in the kill
 * @return 1 when all the requirements hold
 */
private int _meets_requires(object who)
{
  string * kinds;
  int i;

  kinds = map_indices(drop_requires);
  for (i = 0; i < sizeof(kinds); i++)
  {
    switch (kinds[i])
    {
      case DROPS_REQ_QUEST:
        if (!who->has_completed_quest(game_name(who), drop_requires[kinds[i]]))
          return 0;
        break;
      default:
        // a kind this component does not know never holds
        return 0;
    }
  }

  return 1;
}

/**
 * Whether the drop is allowed: no requirements, or at least one player among
 * the killer and the attacker list of the NPC meets them. Same set of players
 * the quest objectives of a kill are credited to.
 *
 * @param  npc     the dying NPC
 * @param  killer  who dealt the death blow, if anybody
 * @return 1 when the drop may happen
 */
private int _requirements_met(object npc, object killer)
{
  object * takers;
  int i;

  if (!map_sizeof(drop_requires))
    return 1;

  takers = npc->query_attacker_list() - ({ nil });
  if (killer && member_array(killer, takers) == -1)
    takers += ({ killer });

  for (i = 0; i < sizeof(takers); i++)
    if (takers[i]->query_player() && _meets_requires(takers[i]))
      return 1;

  return 0;
}

/**
 * One file of the random list, drawn by weight; nil when the list is empty.
 */
private string _draw_random()
{
  string * files;
  int i, total, roll;

  if (!drop_random || !map_sizeof(drop_random))
    return nil;

  files = map_indices(drop_random);
  total = 0;
  for (i = 0; i < sizeof(files); i++)
    if (intp(drop_random[files[i]]) && drop_random[files[i]] > 0)
      total += drop_random[files[i]];
  if (!total)
    return nil;

  roll = random(total);
  for (i = 0; i < sizeof(files); i++)
  {
    if (!intp(drop_random[files[i]]) || drop_random[files[i]] <= 0)
      continue;
    roll -= drop_random[files[i]];
    if (roll < 0)
      return files[i];
  }

  return nil;
}

// The NPC is dying: its body is still in the room.
void died(object killer)
{
  object npc, env, ob;
  string * files;
  string drawn;
  int i;

  npc = query_entity();
  if (!npc || !(env = environment(npc)))
    return;

  if (!_requirements_met(npc, killer))
    return;

  // the whole drop is rolled at once
  if (drop_chance < 100 && random(100) >= drop_chance)
    return;

  files = ({ }) + drop_items;
  drawn = _draw_random();
  if (drawn)
    files += ({ drawn });
  if (!sizeof(files))
    return;

  if (drop_message)
    tell_room(env, drop_message);

  for (i = 0; i < sizeof(files); i++)
  {
    ob = clone_object(files[i]);
    if (!ob)
      continue;

    // a body that cannot take it lets it fall where it stands
    if (drop_where == DROPS_ON_ROOM || ob->move(npc))
      ob->move(env);
  }
}

mapping query_auto_load_attributes()
{
  return component::query_auto_load_attributes() +
         ([ "items" : drop_items, "random" : drop_random,
            "where" : drop_where, "chance" : drop_chance ]) +
         (map_sizeof(drop_requires) ? ([ "requires" : drop_requires ]) : ([ ])) +
         (drop_message ? ([ "message" : drop_message ]) : ([ ]));
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);
  if (!args)
    return;
  if (pointerp(args["items"]))
    drop_items = args["items"];
  if (mappingp(args["random"]))
    drop_random = args["random"];
  if (args["where"] == DROPS_ON_ROOM)
    drop_where = DROPS_ON_ROOM;
  if (intp(args["chance"]))
    drop_chance = args["chance"];
  if (mappingp(args["requires"]))
    drop_requires = args["requires"];
  if (stringp(args["message"]))
    drop_message = args["message"];
}

mixed * stats()
{
  return component::stats() + ({ ({ "Drops", drop_items }),
                                 ({ "Random drops", drop_random }),
                                 ({ "Where", drop_where }),
                                 ({ "Requires", drop_requires }) });
}
