// hidden.c -- lying in wait, as an NPC component.
//
// The NPC is hidden as soon as it stands in the world, with the same shadow the
// hide skill puts on a player, so it does not show in the room and cannot be
// targeted. A search that finds it (the search skill against the hider) brings
// it out at once against whoever found it, opening with a skill when the
// template names one. Whatever brings it out (a search, a theft noticed, a
// step that was seen, a fight), it tries to hide again a little later, once
// nobody is fighting it.
//
// While it lies hidden it may also act on whoever walks in (on_arrival): an
// arrival only decides whether to try and schedules it a few seconds later;
// nothing is done inside the event. When the action comes everything is
// checked again (still hidden, not fighting, the newcomer still here and
// alive) and a skill is cast on the newcomer, or the NPC slips away. One
// action is pending at a time, and each entry rests for its own cooldown.
//
// Attributes, all optional:
//   skill       the id of the skill it opens with when found
//   on_arrival  a list of entries, tried in order on each arrival; the first
//               one whose roll comes up is scheduled. An entry is a mapping:
//                 skill     id of the skill cast on the newcomer ("backstab",
//                           "steal"...), or
//                 move      1: the NPC leaves by a random exit
//                 chance    percent per arrival                         (33)
//                 delay     seconds after the arrival, plus random(delay) (4)
//                 cooldown  seconds between two runs of this entry      (20)
//                 victims   "players" or "all" (other NPCs too)    ("players")
//                 align_below  only newcomers whose real alignment is
//                           strictly below this value (0: the evil ones)
//                 spare     id of a community in the game's diplomacy: its
//                           citizens, and those of its children and allies,
//                           are never the target
//               The steal skill is carried out by the thief component of the
//               NPC, which has the say on who may be robbed and what is taken.

#include <living/skills.h>

inherit component "/lib/npc/component.c";

#define HIDE_SHADOW "/lib/obj/skills/hide_sh.c"
// seconds before a try at hiding again, plus random(REHIDE_RAND)
#define REHIDE_DELAY 20
#define REHIDE_RAND  15

#define STEAL_SKILL_ID "steal"

#define DEFAULT_CHANCE 33
#define DEFAULT_DELAY 4
#define DEFAULT_COOLDOWN 20

#define VICTIMS_PLAYERS "players"
#define VICTIMS_ALL     "all"

private string opening_skill;
// the entries of on_arrival, as the template gave them
private mapping * arrival_entries;

// the pending try at hiding again, if any
static int rehide_handle;
// the pending arrival action, if any: its entry, its handle and who it is aimed at
static int arrival_handle;
static int arrival_index;
static object arrival_victim;
// entry index -> time() of its last run
static mapping arrival_last;

void create()
{
  component::create();
  opening_skill = nil;
  arrival_entries = ({ });
  arrival_last = ([ ]);
}

// Forget the pending arrival action, if any.
private void cancel_arrival()
{
  if (arrival_handle)
    remove_call_out(arrival_handle);
  arrival_handle = 0;
  arrival_victim = nil;
}

// Hide the owner, unless it is already hidden, dead or in a fight.
private void hide_owner()
{
  object npc;

  npc = query_entity();
  if (!npc || npc->query_dead() || npc->query_hide_shadow())
    return;
  if (sizeof(npc->query_attacker_list()))
    return;

  clone_object(HIDE_SHADOW)->setup_shadow(npc);
}

void placed()
{
  hide_owner();
}

// Schedule the next try at hiding again, replacing any pending one.
private void schedule_rehide()
{
  if (rehide_handle)
    remove_call_out(rehide_handle);
  rehide_handle = call_out("try_to_hide", REHIDE_DELAY + random(REHIDE_RAND));
}

/**
 * The hiding of the owner has just ended, whatever ended it: forget the
 * pending arrival action and hide again later.
 */
void event_unhidden()
{
  cancel_arrival();
  schedule_rehide();
}

// Somebody's search found the owner: go for them.
void event_revealed(object finder)
{
  object npc;
  mixed data;
  int opened;

  npc = query_entity();

  cancel_arrival();

  if (npc && finder && !finder->query_dead() &&
      environment(finder) == environment(npc))
  {
    if (opening_skill)
    {
      data = table("skills", npc)->query_skill_data(opening_skill);
      if (pointerp(data))
        opened = load_object(data[SKILL_DATA_PATH])->cast_effect(
                   finder->query_name(), npc, 0);
    }

    // with no skill, or one it could not use, a plain attack
    if (!opened)
      npc->attack_ob(finder);
  }
}

// Back into hiding once the fight is over.
void try_to_hide()
{
  object npc;

  rehide_handle = 0;
  npc = query_entity();
  if (!npc || npc->query_hide_shadow())
    return;

  if (npc->query_dead() || sizeof(npc->query_attacker_list()))
  {
    schedule_rehide();
    return;
  }

  hide_owner();
}

/**
 * Whether the NPC lies in wait right now and may act: alive, hidden and not
 * in a fight.
 */
private int lying_in_wait(object npc)
{
  if (!npc || npc->query_dead() || !environment(npc))
    return 0;
  if (!(npc->query_hide_shadow() ? 1 : 0))
    return 0;

  return !sizeof(npc->query_attacker_list());
}

/**
 * Whether a newcomer is a citizen of a community or of one friendly to it
 * (the same one, a child, or an ally of it or of its parents), as the diplomacy
 * handler of the game says now. Somebody with no citizenship is nobody's friend.
 *
 * @param npc the hidden NPC
 * @param node id of the community
 * @param ob who is looked at
 * @return 1 if the newcomer is spared by that community
 */
private int is_friend_of(object npc, string node, object ob)
{
  object citizenship;
  mixed path;

  path = ob->query_city_ob();
  if (!stringp(path) || !strlen(path))
    return 0;
  citizenship = load_object(path);
  if (!citizenship)
    return 0;

  return handler("diplomacy", npc)->is_ally(node,
                                           (string)citizenship->query_name());
}

/**
 * Whether a newcomer may be the target of an entry, apart from its roll.
 *
 * @param npc the hidden NPC
 * @param entry the on_arrival entry
 * @param ob who is looked at
 * @return 1 if the entry may act on it
 */
private int valid_newcomer(object npc, mapping entry, object ob)
{
  object thief;

  if (!ob || ob == npc || !living(ob) || ob->query_dead())
    return 0;
  if (environment(ob) != environment(npc) || ob->query_coder())
    return 0;

  // the thief component rules who is robbed
  if (entry["skill"] == STEAL_SKILL_ID)
  {
    thief = npc->query_component_by_type("thief");
    return thief ? (thief->valid_victim(ob) ? 1 : 0) : 0;
  }

  if (!ob->query_player() && entry["victims"] != VICTIMS_ALL)
    return 0;

  if (intp(entry["align_below"]) &&
      (int)ob->query_real_align() >= entry["align_below"])
    return 0;

  if (stringp(entry["spare"]) && is_friend_of(npc, entry["spare"], ob))
    return 0;

  return 1;
}

/**
 * Somebody arrived where the owner stands: while it lies hidden, maybe
 * schedule one of its on_arrival entries against the newcomer.
 */
void event_enter(object ob, varargs string mess, object from, mixed avoid)
{
  object npc;
  mapping entry;
  int i, cooldown, chance, delay;

  npc = query_entity();
  if (arrival_handle || !sizeof(arrival_entries) || !ob || ob == npc)
    return;
  if (!lying_in_wait(npc))
    return;

  for (i = 0; i < sizeof(arrival_entries); i++)
  {
    entry = arrival_entries[i];

    cooldown = intp(entry["cooldown"]) ? entry["cooldown"] : DEFAULT_COOLDOWN;
    if (arrival_last[i] && time() - arrival_last[i] < cooldown)
      continue;
    if (!valid_newcomer(npc, entry, ob))
      continue;

    chance = intp(entry["chance"]) ? entry["chance"] : DEFAULT_CHANCE;
    if (random(100) >= chance)
      continue;

    delay = intp(entry["delay"]) && entry["delay"] > 0 ? entry["delay"] :
            DEFAULT_DELAY;
    arrival_index = i;
    arrival_victim = ob;
    arrival_handle = call_out("run_arrival", delay + random(delay));
    return;
  }
}

/**
 * The owner leaves by a random exit of its place.
 *
 * @param npc the hidden NPC
 */
private void slip_away(object npc)
{
  mixed * exits;

  if (npc->query_staying_put())
    return;

  exits = (mixed *)environment(npc)->query_dest_dir();
  if (!sizeof(exits))
    return;

  npc->insert_action(exits[random(sizeof(exits) / 2) * 2]);
}

/**
 * The scheduled action itself, called out from an arrival. Everything is
 * checked again: the NPC still lies in wait and, for a skill, the newcomer is
 * still here and alive.
 */
void run_arrival()
{
  object npc, victim, thief, skill;
  mapping entry;
  mixed data;
  int i;

  victim = arrival_victim;
  i = arrival_index;
  arrival_victim = nil;
  arrival_handle = 0;

  npc = query_entity();
  if (!lying_in_wait(npc) || i >= sizeof(arrival_entries))
    return;

  entry = arrival_entries[i];
  if (!entry["move"] && !valid_newcomer(npc, entry, victim))
    return;

  arrival_last[i] = time();

  if (entry["move"])
  {
    slip_away(npc);
    return;
  }

  if (entry["skill"] == STEAL_SKILL_ID)
  {
    npc->query_component_by_type("thief")->try_theft(victim);
    return;
  }

  data = table("skills", npc)->query_skill_data(entry["skill"]);
  if (!pointerp(data))
    return;

  skill = load_object(data[SKILL_DATA_PATH]);
  if (skill)
    skill->cast_effect_on(({ victim }), npc);
}

void dest_me()
{
  cancel_arrival();
  if (rehide_handle)
    remove_call_out(rehide_handle);
  rehide_handle = 0;
  component::dest_me();
}

mapping query_auto_load_attributes()
{
  mapping attrs;

  attrs = component::query_auto_load_attributes();

  if (opening_skill)
    attrs["skill"] = opening_skill;
  if (sizeof(arrival_entries))
    attrs["on_arrival"] = arrival_entries;

  return attrs;
}

void init_auto_load_attributes(mapping args)
{
  int i;

  component::init_auto_load_attributes(args);

  if (!args)
    return;

  if (stringp(args["skill"]))
    opening_skill = args["skill"];

  // only the entries that name something to do
  if (pointerp(args["on_arrival"]))
  {
    arrival_entries = ({ });
    for (i = 0; i < sizeof(args["on_arrival"]); i++)
      if (mappingp(args["on_arrival"][i]) &&
          (stringp(args["on_arrival"][i]["skill"]) ||
           args["on_arrival"][i]["move"]))
        arrival_entries += ({ args["on_arrival"][i] });
  }
}

mixed * stats()
{
  mixed * lines;
  int i;

  lines = component::stats() + ({ ({ "Opening skill", opening_skill }) });
  for (i = 0; i < sizeof(arrival_entries); i++)
    lines += ({ ({ "On arrival " + i, arrival_entries[i] }) });

  return lines;
}
