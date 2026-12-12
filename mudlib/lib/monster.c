/*
 * Baldrick, Wonderflug, Taniwha 1996, moved "brains" to handler object.
 * Not for efficiency, just to allow more flexibility.
 *
 * Reviewed for CcMud, neverbot 6/03
 *
 * features about loved/hated/aggressive, etc moved to a /global/npc/friends.c
 * features about chat and talk moved to /global/npc/chatter.c
 * neverbot 04/2009
 */

#include <areas/weather.h>
#include <npc/npc.h>
#include <translations/language.h>
#include <translations/races.h>
#include <living/living.h>
#include <living/skills.h>
#include <living/races.h>
#include <living/consents.h>
#include <room/location.h>
#include <language.h>

inherit living     "/lib/living/living.c";
inherit friends    "/lib/monster/friends.c";
inherit chatter    "/lib/monster/chatter.c";
inherit combat     "/lib/monster/combat.c";
inherit pacing     "/lib/monster/pacing.c";
inherit memory     "/lib/monster/memory.c";

// already defined in living/combat.c
// static int combat_counter;  /* Counts what we should do next in combat */

mixed move_after;      /* wander cadence params ({ base, rand }); also the
                          "wander enabled" marker. The cadence and directed
                          travel live in the pacing mixin. */

string *move_zones,    /* zones that i may wander into */
*enter_commands;       /* commands to be done upon entering a room */

static int hbcheck;    /* a little patch to avoid slaughtering cowards */
static int only_one;   /* can be cloned only once */
int swims;             /* moves through water with ordinary exits */

static int _follow_move_handle;


nomask int query_player() { return 0; }
int query_concentrate_valid(object ob, object * attackers) { return 1; }
int query_npc() { return 1; }
int query_monster() { return 1; }
nomask int query_coder() { return 0; }

void create()
{
  int i;
  object * obs;
  string aux;

  reset_get();

  move_zones = ({ });
  enter_commands = ({ });
  only_one = 0;

  add_language(STD_LANG);
  set_language(STD_LANG);

  friends::create();
  chatter::create();
  combat::create();
  pacing::create();
  memory::create();
  // setup() call is inside this create(),
  // so this has to be the last one
  living::create();

  // every monster need a race, assign a default one
  // in other case -> this should not happen, please remember
  // to assign a race to every monster!!!
  if (!query_race_ob())
    set_race_ob(DEFAULT_RACE_OB);

  // same for classes, neverbot 01/2021
  if (!query_class_ob())
    set_class_ob(DEFAULT_CLASS_OB);

  // anybody may protect a monster, unless its setup said otherwise
  if (query_consent(PROTECT_CONS) == nil)
    set_consent(PROTECT_CONS, 1);

  combat_counter = 0;

  if (this_object()->query_weight() == 0)
    set_weight(1500);

  // if has to be unique and there is any other, this clone
  // has to be destroyed
  /*
  if (only_one)
  {
    aux = base_name(this_object());
    obs = children(aux);

    if (sizeof(obs))
      for (i = 0; i < sizeof(obs); i++)
      {
        // remove memory blueprint from the cloned list
        if (strsrch(file_name(obs[i]), "#") == -1)
            obs -= ({ obs[i] });
      }

    // this object is included too in the children() call, so we will 
    // have at least one
    if (sizeof(obs) > 1)
    {
      // this_object()->dest_me();
      destruct(this_object());
      return;
    }
  }
  */
} /* create() */

// only one copy of this npc at the same time
int query_only_one(){ return only_one; }

// A creature of the water (a fish) moves through it walking its exits, and
// is the only kind placed in a water location.
int query_swims() { return swims; }
void set_swims(int value) { swims = value; }

void set_only_one(int value)
{
  if (value != 0)
    only_one = 1;
  else
    only_one = 0;
}

int do_death(varargs object killer)
{
  return ::do_death(killer);
}

// Taniwha 1996. Simply for the convenience of it
void add_clone(string what, varargs int how_many)
{
  object ob;
  int i;

  if (!how_many) 
    how_many = 1;

  for (i = 0; i < how_many; i++)
  {
    ob = clone_object(what);
    if (ob)
    {
      if (ob->move(this_object())) // move ok returns 0
      {
        if (ob && environment(this_object()) )
        {
          tell_room(environment(this_object()), _LANG_MONSTER_CANNOT_CLONE);
          ob->move(environment(this_object()));
        }
        else
        {
          ob->dest_me();
        }
      }
    }
    else
    {
      if (package("issues"))
        package("issues")->add_issue("Cannot clone " + what, this_object());
    }
  }
}

void attack_by(object ob)
{
  // For NPC's remember the man who shot my paw ;) Taniwha 1995
  // every blow renews the grudge, see memory.c
  add_grudge(ob);

  do_equip("");

  // Combat interrupts whatever the NPC had lined up: abandon any route and drop
  // the pending queue so it stops mid-errand and fights. It does not resume the
  // old route once the fight ends.
  if (travelling())
    stop_travel();
  flush_actions();

  ::attack_by(ob);
}

int stop_fight(object ob, varargs int silent)
{
  remove_grudge(ob);
  return ::stop_fight(ob, silent);
}

int check_anyone_here();
void set_random_stats(int low, int high);
void do_move_after(int bing);
void movement_heart_beat();

int query_cols() { return 79; }

// This can be masked to get more limbs..
// int query_limbs()
// {
//  object ob = load_object(query_race_ob());
//  if (ob)
//      return ob->query_limbs();
//  return 2;
// }

void set_name(string n)
{
  if (name && name != "object")
    return;
  name = n;

  // default short and long, just in case
  set_short(capitalize(name));
  set_long(_LANG_RACES_UNKNOWN_DESC);
  
  set_living_name(n);
}

void init_command(string str) { call_out("do_command", 0, str); }
void init_equip() { call_out("do_equip", 0, ""); }

// int do_command(string str)
// {
//   if (stringp(str))
//   {
//     // return command(str);
//     queue_action(str);
//     return 1;
//   }
//   else
//     write(printf("Parametro inválido para do_command %O en monster %O, env %O.\n", str,
//           this_object(), environment()));
// }

void init()
{
  if (!query_heart_beat())
  {
    if (check_anyone_here() || sizeof(query_attacker_list()))
      set_heart_beat(1);
  }
  // else
  // heartheal++;

  ::init();
}

void event_enter(object ob, varargs string mess, object from, mixed avoid)
{
  if (!ob)
    return;

  // Taniwha 1995, I remember you you bastard, you attacked me then logged off
  if (has_grudge(ob))
  {
    attack_by(ob);
    // This should avoid problems with players entering, attacking and repeat
    // yeah, I removed it, taniwha
    // {
    attack(); // Taniwha 1995.
    hbcheck++;
    // }
    return;
  }

  do_aggressive_check(ob);
}

int check_anyone_here()
{
  object *arr;
  int i;

  if (!environment())
    return 0;
  arr = all_inventory(environment());
  arr -= ({ this_object() });

  for (i = 0; i < sizeof(arr); i++)
    // heart_beat has to continue if there are other npcs in the room
      // if (arr[i] && interactive(arr[i]))
    if (arr[i] && living(arr[i]))
      return 1;
  return 0;
}

// Enable idle wander and set its cadence: a random step every after +
// random(rand) heart_beats. move_after is the "wander enabled" marker (and
// feeds stats); the cadence itself, and directed travel, live in the pacing
// mixin (set_wander_speed / move_ready / travel_to).
void set_move_after(int after, int rand)
{
  move_after = ({ after, rand });
  set_wander_speed(after, rand);
}

int query_hb_counter() { return hb_counter; }
int query_hb_diff(int oldv)
{
  if (hb_counter > oldv)
    return (hb_counter - oldv);
  else
    return (oldv - hb_counter);
}

/* More heart_beat stuff, removing pieces from void heart_beat to make the
 * function less complex.
 * First go is the start and stop of heartbeats.
 * Baldrick, march '95
 */
int check_heart_beat()
{
  if ( hp == max_hp && gp == max_gp &&
    !sizeof(query_attacker_list()) &&
    !this_object()->query_action_pending() &&
    !check_anyone_here() && !sizeof(query_effects()) &&
    !sizeof(query_lasting_effects()) &&
    !map_sizeof(query_traits()) &&
    !this_object()->ai_actions_pending() &&
    !travelling())
  {
    set_heart_beat(0);
    protecting = 0;
  }
}

/* Movement cadence tick, called from heart_beat while not in combat. Directed
 * travel takes priority over idle wander; both share the single pacing counter,
 * so exactly one movement is issued per due tick.
 * Wonderflug's old move_after_heart_beat, generalised onto the pacing mixin.
 */
void movement_heart_beat()
{
  // count down the shared cadence; nothing to do until a step is due
  if (!move_ready())
    return;

  if (travelling())
  {
    travel_step();
    return;
  }

  // Taniwha 07 02 97, NO_WANDER disables autonomous wandering on busy uptimes;
  // directed travel above is a deliberate order and still runs.
#ifndef NO_WANDER
  // somebody whose routine has put them to bed at home stays in
  if (move_after && !this_object()->query_staying_put())
    do_move_after(0);
#endif
}

/*
 * This code is *ugly* and it has to be possible to make it cleaner and faster!
 *   Hrmf..
 * Well, actually done that now, moved a lot of the stuff in it to their
 *   own funtions (right above), they are as ugly as before, but it looks a bit
 *   cleaner.
 *   Baldrick. march '95
 */
void heart_beat()
{
  hbcheck = 0; // Taniwha, so they don't attack TOO often

  living::heart_beat();

  // This is the attack part
  // it runs when the monsie is in fight
  if ( (sizeof(attacker_list) || sizeof(call_outed)) )
  {
    chatter(achat_chance, achat_string);
  }
  // chats are written for the working day: off work, the NPC keeps quiet
  else if (!this_object()->query_resting())
  {
    chatter(chat_chance, chat_string);
  }

  combat_effects_heart_beat();

  // Movement: directed travel or idle wander, paced by the shared cadence and
  // frozen while in combat. Only tick it when there is a reason to move.
  if (!sizeof(attacker_list) && (travelling() || move_after))
    movement_heart_beat();

  // No race objects have this
  // catch(query_race_ob()->monster_heart_beat(race, mclass, query_race_ob(), query_guild_ob()));

  // This will start and stop the heartbeats dependant on a lot of
  // variables. this is to lessen the cpu
  check_heart_beat();
}

void set_random_stats(int low, int max)
{
  set_str(random(low, max));
  set_dex(random(low, max));
  set_int(random(low, max));
  set_con(random(low, max));
  set_wis(random(low, max));
  set_cha(random(low, max));
  set_wil(random(low, max));
  set_per(random(low, max));
}

int set_guild_level(int i)
{
  if (i < 1)
    i = 1;

  adjust_guild_level(i - query_guild_level());
  return query_guild_level();
}

int set_level(int i)
{
  if (i < 1)
    i = 1;

  // without a class, the adjust level won't work
  if (!query_class_ob())
    set_class_ob(DEFAULT_CLASS_OB);

  adjust_class_level(i - query_class_level());

  set_max_hp(query_con() * query_level());
  set_hp(query_max_hp(), this_object());

  set_max_gp(query_gp_main_stat() * query_level());
  set_gp(query_max_gp());

  // removes tmp bonuses (only the tmp ones!)
  reset_all();

  // player ranking for unique npcs too, neverbot 06/10
  // queued in the ranking handler, which weighs them all in one call_out
  RANKING_OB->queue_check(this_object());

  return query_class_level();
}

// check if we have to add this npc to the ranking
void check_ranking()
{
  object ranking;

  // only unique npcs, and those that are one particular person
  if (!query_only_one() && !this_object()->has_proper_name())
    return;

  // only cloned objects
  if (!environment(this_object()))
    return;

  ranking = load_object(RANKING_OB);

  if (ranking)
    ranking->update(this_object());
}

int set_class_level(int i) { return set_level(i); }

void add_move_zone(mixed zone)
{
  int i;

  if (pointerp(zone))
    for (i=0;i<sizeof(zone);i++)
      add_move_zone(zone[i]);
  else if (member_array(zone, move_zones) != -1)
    return;
  else
    move_zones += ({ zone });

  if (!move_after)
    set_move_after(MOVE_DEFAULT[0], MOVE_DEFAULT[1]);
}

string *query_move_zones() { return move_zones; }
void set_move_zones(string *zones)
{
  int i;

  for (i = 0; i < sizeof(zones); i++)
  add_move_zone(zones[i]);
}

void remove_move_zone(mixed zone)
{
  int i;

  if (pointerp(zone))
    for (i = 0; i < sizeof(zone); i++)
      remove_move_zone(zone[i]);
  else
  {
    if ((i = member_array(zone, move_zones)) == -1)
      return;
    move_zones = delete(move_zones, i, 1);
  }

  if ( !sizeof(move_zones) )
    move_after = 0;
}

string *query_enter_commands() { return enter_commands; }
int add_enter_commands(mixed str)
{
  if (stringp(str))
    enter_commands += ({ str });
  else if (pointerp(str))
    enter_commands += str;
  return 1;
}

int reset_enter_commands()
{
  enter_commands = ({ });
}

int move_living(string dir, mixed dest, varargs mixed message, mixed enter)
{
  int i, j;

  i = ::move_living(dir, dest, message, enter);
  protecting = 0;

  if (i)
  {
    for (j = 0; j < sizeof(enter_commands); j++)
      init_command(enter_commands[j]);
    return i;
  }

  return 0;
}

mixed query_move_after() { return move_after; }

/**
 * The command a step in a direction is taken with. A hidden monster that may
 * use the sneak skill sneaks, so walking does not give its hiding away; any
 * other walks plainly.
 *
 * @param dir the direction, in the mud's language
 * @return the command to queue
 */
string query_step_command(string dir)
{
  mixed data;
  object skill;

  if (!this_object()->query_hidden() || query_skill_ability(SKILL_SNEAK) < 1)
    return dir;

  data = table("skills", this_object())->query_skill_data(SKILL_SNEAK);
  if (!pointerp(data))
    return dir;

  skill = load_object(data[SKILL_DATA_PATH]);
  if (!skill || !skill->query_usable_by(this_object()))
    return dir;

  return skill->query_effect_name() + " " + dir;
}

void do_move_after(int bing)
{
  mixed *direcs, *direcstemp;
  int i, dd, bong;
  string * zones;

  if (!environment(this_object()))
  {
    call_out("dest_me", 0);
    return;
  }

  direcstemp = (string *)environment()->query_dest_dir();
  direcs = ({ });

  // the ways out that lead somewhere: a location is its .o, which only the
  // location handler loads
  for (dd = 0; dd < sizeof(direcstemp); dd += 2)
  {
    string dest;

    dest = direcstemp[dd + 1];
    if ((strlen(dest) > 2 && dest[strlen(dest) - 2..] == ".o" &&
         load_object(LOCATION_HANDLER)->load_location(dest)) ||
        load_object(dest))
      direcs += direcstemp[dd..dd + 1];
  }

  while (!bong && sizeof(direcs))
  {
    object where;

    i = random(sizeof(direcs)/2)*2;
    bong = 0;

    // if direcs[i+1] ends in .o, it's a location
    if (direcs[i + 1][strlen(direcs[i + 1]) - 2..strlen(direcs[i + 1]) - 1] == ".o")
      where = load_object(LOCATION_HANDLER)->load_location(direcs[i + 1]);
    else // it's a room
      where = load_object(direcs[i + 1]);

    if (bing > 1)
      catch(bong = (int)where->query_property("no throw out"));

    // Where this creature is allowed to wander. move_zones is a whitelist: it
    // names the zones it belongs to, and a destination is refused unless it
    // carries one of them. An untagged destination shares nothing, so it is
    // out of bounds too -- which is what keeps a town's dog in the town
    // instead of following the road out of it.
    zones = nil;
    catch(zones = (string *)where->query_room_zones());
    if (!zones)
      zones = ({ });

    if (sizeof(move_zones) || bong)
    {
      if (bong || sizeof(intersection(zones, move_zones)) == 0)
      {
        direcs = delete(direcs, i, 2);
        continue;
      }
    }

    queue_action(query_step_command(direcs[i]));
    bong = 1;

    if (!bong)
      direcs = delete(direcs, i, 2);
  } /* while */
} /* do_move_after() */

// Added by Wonderflug. To fix add_protect.
void event_death(object caller, varargs object killer,
                                        object * attackers,
                                        mixed avoid)
{
  if ( caller == this_object() )
    return;
  else
    protecting = 0;
}

/**
 * called when a fight starts in the room
 * @param ob the object that send the event (can be ignored)
 * @param fighters the two fighters involved in the fight
 */
void event_fight_in_progress(object ob, object * fighters)
{
  if (join_fights)
  {
    attacker_list -= ({ nil });
    pile_in(fighters[0], fighters[1]);
    pile_in(fighters[1], fighters[0]);
  }
}

void event_exit(object ob, varargs string mess, object dest, mixed avoid)
{
  mixed *bing;
  int i;
  string zone, file;

  ::event_exit(ob, mess, dest, avoid);

  // we dont move :(, or a strategy decides where this one goes
  if (!move_after || this_object()->query_strategy_owns("follow"))
    return;

  // follow the suckers.
  if (member_array(ob, attacker_list) != -1)
  {
    bing = (mixed *)environment()->query_dest_dir();

    // if ((i = member_array(dest, bing)) == -1)
    // {
      // if (!objectp(dest))
      //   dest = find_object(dest); // arhghh must have teleported... scums.
      // else
      file = file_name(dest);
      if ((i = member_array(file, bing)) == -1)
        return; // lost cause
    // }

    zone = (string)dest->query_move_zone();

    if (move_zones && sizeof(move_zones))
    {
      if (member_array(zone, move_zones) == -1)
      {
        return; /* If we are suppose to wander in move_zones.. dont go
                  * where we are not supposed to... get stuck */
      }
    }

    remove_call_out(_follow_move_handle);
    _follow_move_handle = call_out("do_follow_move", 2 + random(query_follow_speed()), bing[i-1]);
  }
}

string expand_nickname(string str) { return str; }

/*
// Added by Asmodean to make em go away like good monies
// Its 2:30am, give me a break.
int clean_up(int used)
{
return ::clean_up(used);
}
*/


mixed * stats()
{
  mixed * zone;
  mixed * ret;
  int i;

  zone = ({ });

  for (i = 0; i < sizeof(move_zones); i++)
    zone += ({ ({ "Move zone " + i, move_zones[i] }) });

  ret = living::stats() + zone;

  if (query_move_after())
    ret += ({
        ({ "Move After-fix", query_move_after()[0] }),
        ({ "Move After-rand", query_move_after()[1] }),
      });

  return ret + friends::stats() + chatter::stats() +
      combat::stats() + memory::stats();
}
