/* Ok, this time it's this code I will walk through...
 * Baldrick, april '94
 * Removed the deathstuff and pu tit in death.c.
 * looks a lot better that way.
 * Hope it will work, Baldrick, june '96
 *
 * Añadido armed_combat, neverbot 6/03
 *
 */

#include <common/properties.h>
#include <user/xp.h>
#include <translations/pov.h>
#include <living/combat.h>
#include <living/traits.h>
#include <translations/combat.h>
#include <living/consents.h>
#include <living/skills.h>
#include <language.h>

inherit unarmed_combat "/lib/living/unarmed_combat.c";
inherit armed_combat   "/lib/living/armed_combat.c";

static object attackee;
static object *attacker_list, *call_outed, protector;
// when each rival in call_outed left the place
static mapping left_room_times;
// new attackers not told about yet: the notice waits for the first blow
static object *unannounced;

static object concentrate;
static int dodging;
static int combat_mode;
// the attitude is the player's choice, kept in the save file
int combat_role;

static object last_moving_env; // object with the last enviroment
static int combat_counter; // heart_beat counter
static int is_quiet;  // not moving or fighting
static int is_moving; // recently moved


int query_dodging() { return dodging; }
int query_combat_mode() { return combat_mode; }
void set_combat_mode(int i) { combat_mode = i; }
string query_pretty_combat_mode() { return COMBAT_MODE_STRINGS[combat_mode]; }
void set_pretty_combat_mode(string str) 
{ 
  int i;
  i = member_array(str, COMBAT_MODE_STRINGS); 

  if (i != -1)
    combat_mode = i;
}
int query_combat_role() { return combat_role; }
void set_combat_role(int i) { combat_role = i; }
string query_combat_role_string() { return COMBAT_ROLE_STRINGS[combat_role]; }
int query_my_att_level() { return (int)this_object()->query_level(); }
int set_concentrate(object ob)
{
  if ( member_array(ob, attacker_list) == -1 ) 
    return 0;
  concentrate = ob;
  return 1;
}
object query_concentrate() { return concentrate; }
// Whether a concentrate target holds past this round: a player's is forgotten
// after one, so whatever keeps it (the focus skill) renews it every round.
int query_concentrate_valid(object ob, object * attackers) { return 0; }

// Radix, added for unprotect add_action
void remove_protector(object ob) { protector = nil; }
object set_protector(object ob) { return (protector = ob); }
object query_protector() { return protector; }

int query_is_quiet() { return is_quiet; }
int query_is_moving() { return is_moving; }


void combat_commands() 
{
  add_private_action("do_combat_role", _LANG_COMBAT_ROLE_VERBS);
  add_private_action("do_combat_mode", _LANG_COMBAT_MODE_VERBS);

  armed_combat_commands();
  unarmed_combat_commands();
}

void create() 
{
  attacker_list = ({ });
  call_outed = ({ });
  left_room_times = ([ ]);
  unannounced = ({ });
  protector = nil;
  attackee = nil;
  concentrate = nil;
  dodging = 0;
  combat_mode = MORTAL_COMBAT;
  combat_role = DPS_ROLE;
  unarmed_combat::create();
  armed_combat::create();

  combat_counter  = 1; // start even
  last_moving_env = nil;
  is_moving       = 0;
  is_quiet        = 1;
}

void attack();
void announce_attackers();
int stop_fight(object ob, varargs int silent);

/**
 * Stops chasing every rival who left the place more than CHASE_EXPIRY_SECONDS
 * ago: the fight is forgotten.
 */
void expire_chases()
{
  object * expired;
  int i, now;

  if (!mappingp(left_room_times))
    left_room_times = ([ ]);

  now = time();
  expired = ({ });
  call_outed -= ({ nil });
  for (i = 0; i < sizeof(call_outed); i++)
  {
    // a rival chased before the time was kept starts counting now
    if (!left_room_times[call_outed[i]])
      left_room_times[call_outed[i]] = now;
    else if (now - left_room_times[call_outed[i]] > CHASE_EXPIRY_SECONDS)
      expired += ({ call_outed[i] });
  }

  for (i = 0; i < sizeof(expired); i++)
    this_object()->stop_fight(expired[i]);
}

/**
 * heart_beat features related to combat
 */
void heart_beat()
{
  // Added a combat_counter, so the combat aren't that quick.
  if (combat_counter % 2 == 0)
  {
    attack();
    this_object()->do_active_effects(attackee);

    if (combat_counter % 4 == 0)
    {
      if (last_moving_env != environment(this_object()))
      {
        last_moving_env = environment(this_object());
        is_moving = 1;
      }
      else
        is_moving = 0;
    }

    if (combat_counter >= 100)
     combat_counter = 1; 
    
    if (!this_object()->query_is_fighting() && !is_moving)
      is_quiet = 1;
    else
      is_quiet = 0;
  } 

  combat_counter++;

  if (sizeof(attacker_list) && this_object()->query_wants_to_flee())
    this_object()->run_away();
}

/**
 * Whether the living wants to run from the fight now: its health is under its
 * wimpy. An NPC also asks its components (see /lib/npc.c).
 *
 * @return 1 to run away
 */
int query_wants_to_flee()
{
  return this_object()->query_wimpy() &&
         this_object()->query_hp() <
           this_object()->query_max_hp() * this_object()->query_wimpy() / 100;
}

object query_attackee() { return attackee; }

int query_fighting()
{
  int i;

  attacker_list -= ({ nil });
  call_outed -= ({ nil });
  for (i=0;i<sizeof(attacker_list);i++)
  {
    if (interactive(attacker_list[i]))
      return 4;
    if (attacker_list[i]->query_aggressive())
      return 1;
    else
      return 2; 
  }

  for (i=0;i<sizeof(call_outed);i++)
  {
    if (interactive(call_outed[i]))
      return 4;
    if (call_outed[i]->query_aggressive())
      return 1;
    else
      return 2; 
  }
  return 0;
}

/**
 * Whether this living, protecting `protectee`, takes a blow from `attacker`.
 * The chance is 20 plus the protect ability, 20 less when not already fighting
 * the attacker, at most 95. Whoever does not know the skill (an NPC) rolls
 * with its starting value.
 */
int query_protect_valid(object attacker, object protectee)
{
  int ability, chance;

  // Wonderflug, dec 95, can't protect while berserk
  if ( this_object()->query_property(FLIPPED_PROP) )
    return 0;

  if (this_object()->query_known_skill(SKILL_PROTECT))
    ability = this_object()->query_skill_ability(SKILL_PROTECT);
  else
    ability = table("skills")->query_skill_data(SKILL_PROTECT)[SKILL_DATA_VALUE];

  chance = 20 + ability;
  if ( member_array( attacker, attacker_list ) == -1 )
    chance -= 20;
  if (chance > 95)
    chance = 95;

  return random(100) < chance;
}

/**
 * Extra single blows a living gives each round on top of its normal ones. None
 * by default; an NPC adds its template and its components in /lib/npc.c.
 *
 * @param target the rival about to be hit
 * @return number of extra blows
 */
int query_extra_attacks(object target)
{
  return 0;
}

/**
 * How many more times the whole round of blows is given: what a temporary
 * effect (haste, surge) holds.
 *
 * @param target the rival about to be hit
 * @return number of extra repetitions of the round
 */
int query_extra_rounds(object target)
{
  return this_object()->query_tmp_extra_rounds();
}

void attack() 
{
  int i, dam, his_att_lvl, olav, blows, att_level, extra, round, rounds;
  string his_name;
  object ob, *ww;
  int bare_hands;
  int my_xp, my_xp_percentage;
  object * away_attackers;

  i = 0;
  away_attackers = ({ });
  bare_hands = 0;
  my_xp = 0; 
  my_xp_percentage = 0; 

  if (!attacker_list)
    attacker_list = ({ });

  // whoever started on us is told of before our own blow, as before theirs
  announce_attackers();

  while (i < sizeof(attacker_list)) 
  {
    if (this_object()->query_timed_property_exists(PASSED_OUT_PROP))
    {
      tell_object(this_object(), _LANG_COMBAT_PASSED_OUT_MSG);
      return;
    }

    if (!attacker_list[i]) // dw have they died unexpectedly? 
      attacker_list = delete(attacker_list, i, 1);
    else
    {
      // dw I will put all the ones not in the correct environ in a new list.
      if (environment(attacker_list[i]) != environment(this_object())) 
      {
        // tell_object(this_object(),"Estás persiguiendo a "+attacker_list[i]->short()+".\n");
        away_attackers += ({ attacker_list[i] });
        left_room_times[attacker_list[i]] = time();

        if (!call_outed)
          call_outed = ({ attacker_list[i] });
        else
          call_outed += ({ attacker_list[i] });
        attacker_list = delete(attacker_list, i, 1);
      } 
      else
        i++;
    }
  }

  // only those we can see are named: a hidden attacker has no short
  for (i = sizeof(away_attackers) - 1; i >= 0; i--)
    if (!away_attackers[i]->query_short())
      away_attackers = delete(away_attackers, i, 1);

  if (sizeof(away_attackers) > 0)
    tell_object(this_object(), _LANG_COMBAT_CHASING(
                capitalize(query_multiple_short(away_attackers)),
                sizeof(away_attackers) > 1));

  // dw check the not correct environ list to see if any one has come back.  
  expire_chases();
  i = 0;
  while (i < sizeof(call_outed))
  {
    if (!call_outed[i])
      call_outed = delete(call_outed,i,1);
    else if (environment(this_object()) == environment(call_outed[i])) 
    {
      attacker_list += ({ call_outed[i] });
      left_room_times[call_outed[i]] = nil;
      call_outed = delete(call_outed,i,1);
    } 
    else
      i++;
  }
  
  // dw not hitting anyone... do spell effects anyway... 
  if (!sizeof(attacker_list)) 
  {
    attackee = nil;
    return;
  }

  // dw choose a random person from the attacker list; they're in correct env.
  if (concentrate)
  {
    if (member_array( concentrate, attacker_list ) == -1)
    {
      // attackee = attacker_list[random(sizeof(attacker_list))];
      // Aggro, neverbot 01/2013
      attackee = this_object()->query_main_aggro_doer();
      concentrate = nil;
    }
    else
    {
      attackee = concentrate;
      if ( !this_object()->query_concentrate_valid(
        concentrate, attacker_list) )
        concentrate = nil;
    }
  }
  else
  {
    // attackee = attacker_list[random(sizeof(attacker_list))];
    // Aggro, neverbot 01/2013
    attackee = this_object()->query_main_aggro_doer();
  }

  // dw Check to see if they are being protected.
  if (protector && member_array(protector, attacker_list) != -1) 
  {
    tell_object(this_object(), protector->query_cap_name()+
      " se vuelve contra ti y deja de protegerte.\n");
    tell_object(protector, "Comienzas a pelear con "+
      this_object()->query_cap_name()+" y dejas de proteger"+
      ((this_object()->query_gender()==2)?"la":"le")+".\n");
    tell_room(environment(this_object()),protector->query_cap_name()+
      " se vuelve contra "+
      this_object()->query_cap_name()+" y comienza a atacar"+
      ((this_object()->query_gender()==2)?"la":"le")+".\n",
      ({ protector, this_object() }));

    protector = nil;
  }

  if ((ob = (object)attackee->query_protector()) &&
    environment(ob) == environment(attackee) &&
    ob->query_protect_valid(this_object(), attackee) )
  {
    if (!ob->query_dead())
    {
      tell_object(attackee, ob->query_cap_name()+
        " te protege valientemente.\n");
      tell_object(ob,"Proteges valientemente a "+attackee->query_cap_name()+".\n");
      tell_room(environment(this_object()),ob->query_cap_name()+
        " protege valientemente a "+
        attackee->query_cap_name()+".\n", ({ attackee, ob }));
      attackee = ob;
    }
  }

  his_att_lvl = maxi(({ (int)attackee->query_level(), 1 }) );
  his_name = (string)attackee->query_name();

  attackee->attack_by(this_object());
  attackee->announce_attackers();

  dam = 0;
  ww = (object *)this_object()->query_weapons_wielded();
  bare_hands = !sizeof(ww);

  // a round is the normal blows plus the extra single blows; haste and the
  // like repeat the whole round
  extra = (int)this_object()->query_extra_attacks(attackee);
  if (extra > COMBAT_MAX_EXTRA_ATTACKS)
    extra = COMBAT_MAX_EXTRA_ATTACKS;
  rounds = (int)this_object()->query_extra_rounds(attackee);
  if (rounds > COMBAT_MAX_EXTRA_ROUNDS)
    rounds = COMBAT_MAX_EXTRA_ROUNDS;

  for (round = 0; round <= rounds; round++)
  {
    // the rival died or left: no more blows
    if (round > 0 && (!attackee || attackee->query_dead() ||
        environment(attackee) != environment(this_object())))
      break;

    if (bare_hands)
    {
      // one blow per free hand; a body with no limbs (a beast, a worm) still
      // gives one with its natural weapons
      blows = this_object()->query_limbs()
                ? this_object()->query_free_hands_left() : 1;
      for (olav = 0; olav < blows; olav++)
        dam += this_object()->unarmed_attack(attackee, this_object());
    }
    else
    {
      for (olav = 0; olav < sizeof(ww); olav++)
        dam += (int)ww[olav]->weapon_attack(attackee, this_object());
      this_object()->reset_num_unarmed_hits();
    }

    // each extra blow is one more of the same kind, taking the wielded
    // weapons in turn
    for (olav = 0; olav < extra; olav++)
    {
      if (!attackee || attackee->query_dead() ||
          environment(attackee) != environment(this_object()))
        break;

      if (bare_hands)
        dam += this_object()->unarmed_attack(attackee, this_object());
      else
        dam += (int)ww[olav % sizeof(ww)]->weapon_attack(attackee,
                                                          this_object());
    }
  }

  if (!attackee) 
  {
    tell_object(this_object(), _LANG_COMBAT_KILL_NO_ATTACKEE_MSG_ME);
    tell_room(environment(this_object()), _LANG_COMBAT_KILL_NO_ATTACKEE_MSG_ROOM,
              ({ this_object() }));
  }

  att_level = (int)this_object()->query_level();
  att_level = att_level ? att_level : 1;

  if (map_sizeof(this_object()->query_xp_types()) == 0)
    my_xp_percentage = 100;
  else if (bare_hands)
  {
    // tell_object(this_object(), "[Debug unarmed_combat_xp]: damage: " + dam + " total: " + my_xp + " final: ");
    my_xp_percentage = this_object()->query_xp_types()[UNARMED_COMBAT_XP];
    // tell_object(this_object(), "" + my_xp + "(" + my_xp_percentage + ")% \n");
  }
  else
  {
    // tell_object(this_object(), "[Debug armed_combat_xp]: damage: " + dam + " total: " + my_xp + " final: ");
    my_xp_percentage = this_object()->query_xp_types()[ARMED_COMBAT_XP];
    // tell_object(this_object(), "" + my_xp + "(" + my_xp_percentage + ")%\n");
  }

  // only adjust xp with targets of similar or higher level
  if (his_att_lvl + 2 >= att_level)
  {
    // xp types, neverbot 07/04
    my_xp = dam * (his_att_lvl/att_level);
    my_xp = (my_xp * my_xp_percentage ) / 100;

    this_object()->adjust_xp(my_xp);
  }

  event(environment(this_object()), "fight_in_progress", ({ attackee, this_object() }));
}

void attack_by(object ob) 
{
  if (ob == this_object())
    return;

  // a rider and its own mount never fight each other
  if (handler("riding", this_object())->query_mates(this_object(), ob))
    return;

  // a rival back after the chase ran out starts a new fight
  expire_chases();

  // a place may keep two of its inhabitants out of each other's reach
  if (ob && environment() && environment() == environment(ob) &&
      environment()->query_out_of_reach(ob, this_object()))
    return;

  if (this_object()->query_hidden())
    return;

  // the blow, and the fight, break the trance of both sides
  this_object()->remove_trait(TRAIT_TRANCE, TRAIT_END_INTERRUPTED);
  if (ob)
    ob->remove_trait(TRAIT_TRANCE, TRAIT_END_INTERRUPTED);

  if (!attacker_list)
    attacker_list = ({ });

  if (!sizeof(attacker_list)) 
  {
    dodging = (int)this_object()->query_level();
  }

  if (member_array(ob, attacker_list) == -1 &&
      member_array(ob, call_outed) == -1) 
  {
    // told at the first blow, together with whoever else started at once
    if (!unannounced)
      unannounced = ({ });
    unannounced += ({ ob });

    attacker_list += ({ ob });
  }

  if (!query_heart_beat())
    set_heart_beat(1);

  // the mount of a rider joins in, and the riders of a mount
  if (this_object()->query_riding())
    handler("riding", this_object())->rider_attacked(this_object(), ob);
  else if (mappingp(this_object()->query_rideable()))
    handler("riding", this_object())->mount_attacked(this_object(), ob);
}

// Tell this living who has started attacking it since the last notice, in
// one line, grouping the alike: called by an attacker right before its blow.
// Those already dead or gone are left out.
void announce_attackers()
{
  object * here, * group;
  string * names, * shorts;
  string name, color;
  int i, j;

  if (!unannounced || !sizeof(unannounced))
    return;

  here = ({ });
  for (i = 0; i < sizeof(unannounced); i++)
    if (unannounced[i] && !unannounced[i]->query_dead() &&
        environment(unannounced[i]) == environment(this_object()))
      here += ({ unannounced[i] });
  unannounced = ({ });

  if (!sizeof(here))
    return;

  // the alike together, each group in the colour the viewer sees it in
  names = ({ });
  shorts = ({ });
  for (i = 0; i < sizeof(here); i++)
  {
    if (member_array(here[i]->query_short(), shorts) != -1)
      continue;
    shorts += ({ here[i]->query_short() });

    group = ({ });
    for (j = i; j < sizeof(here); j++)
      if (here[j]->query_short() == here[i]->query_short())
        group += ({ here[j] });

    // change player appereance from /handler/pov.c, neverbot 01/2020
    color = (string)POV->query_color(this_object(), here[i]);
    name = (sizeof(group) == 1) ? here[i]->query_short() :
           query_num(sizeof(group), 20) + " " + here[i]->query_plural();
    names += ({ strlen(color) ? color + name + "%^RESET%^" : name });
  }

  name = query_multiple_short(names);
  tell_object(this_object(), _LANG_COMBAT_BEING_ATTACKED);
}

// Hmm, this is called by the attacker, object ob is the victim 
void attack_ob(object ob) 
{
  if (ob == this_object())
    return;
  if (ob->query_dead())
    return;

  // a rider and its own mount never fight each other
  if (handler("riding", this_object())->query_mates(this_object(), ob))
    return;

  // a place may keep two of its inhabitants out of each other's reach
  if (environment() && environment() == environment(ob) &&
      environment()->query_out_of_reach(this_object(), ob))
    return;

  // a rival back after the chase ran out starts a new fight
  expire_chases();

  // Should use the one used by death.c before.
  if (!attacker_list)
    attacker_list = ({ });

  if (!sizeof(attacker_list)) 
  {
    // This will be changed later.. 
    dodging = (int)this_object()->query_level();
  }

  if (member_array(ob, attacker_list) == -1 &&
    member_array(ob, call_outed) == -1) 
  {
    // a new quarrel may be an offence against the law of the place
    if (environment(ob))
      catch(handler("crimes", environment(ob))->report_attack(this_object(), ob));

    attacker_list += ({ ob });

    // the mount of a rider joins the fight
    if (this_object()->query_riding())
      handler("riding", this_object())->rider_fights(this_object(), ob);
  }

  if (ob)
    ob->attack_by(this_object());
}

void check_stop_fight(object ob) 
{
  int i;
  if ((i=member_array(ob,call_outed)) != -1)
    call_outed = delete(call_outed,i,1);
}

int stop_fight(object ob, varargs int silent) 
{
  int i;
  
  if ((i = member_array(ob, call_outed)) != -1) 
  {
    if (!silent)
      tell_object(this_object(), _LANG_COMBAT_STOP_CHASING(
        call_outed[i]->short(0)));
    
    call_outed = delete(call_outed, i, 1);
  }
  if (ob && mappingp(left_room_times))
    left_room_times[ob] = nil;
  if ((i = member_array(ob,attacker_list)) != -1)
    attacker_list = delete(attacker_list, i, 1);
}

mixed * query_attacker_list()
{
  attacker_list -= ({ nil });
  return attacker_list;
}

mixed * query_call_outed()
{
  call_outed -= ({ nil });
  return call_outed;
}

int query_is_fighting()
{
  return (sizeof(query_attacker_list()) || sizeof(query_call_outed()));
}

/** added by Raskolnikov Oct 96 **/
mixed * remove_call_outed()
{
  call_outed = ({ });
  left_room_times = ([ ]);
  return call_outed;
}

/** added by Raskolnikov Oct 96 **/
mixed * reset_attacker_list()
{
  attacker_list = ({ });
  return attacker_list;
}

mixed add_attacker_list(object ob)
{
  if (member_array(ob, call_outed) > -1)
  {
    call_outed -= ({ ob });
    attacker_list += ({ ob });
  }
  else
    attacker_list += ({ ob });

  return attacker_list;
}

static string combat_role_message(int new_role)
{
  return _LANG_COMBAT_ROLE_CHANGED;
}

// A player may choose another attitude once every five minutes.
int query_can_change_combat_role()
{
  int last_time;

  last_time = this_object()->query_static_property(COMBAT_ROLE_CHANGED_PROP);
  return !last_time || time() - last_time >= 300;
}

// The attitude a player chooses, by its name: 0 if there is none by that name
// or the last change was too recent.
int set_combat_role_name(string name)
{
  int i;

  if ((i = member_array(name, COMBAT_ROLE_STRINGS)) == -1)
    return 0;

  if (i == combat_role)
    return 1;

  if (!query_can_change_combat_role())
    return 0;

  this_object()->add_static_property(COMBAT_ROLE_CHANGED_PROP, time());
  set_combat_role(i);
  return 1;
}

// Funcion para cambios forzados del rol de combate (al ejecutar dotes, por ejemplo)
int change_combat_role(int new_role)
{
  if (combat_role != new_role)
  {
    set_combat_role(new_role);
    tell_player(this_object(), combat_role_message(new_role));
  }
  return 1;
}

// Funcion para cambios del rol de combate ejecutados por el player activamente
int do_combat_role(string str)
{
  int i;

  if (!strlen(str))
  {
    tell_object(this_object(), _LANG_COMBAT_ROLE_CURRENT);
    return 1;
  }

  if ((i = member_array(str, COMBAT_ROLE_STRINGS)) == -1)
  {
    notify_fail(_LANG_COMBAT_ROLE_SYNTAX);
    return 0;
  }

  if (!set_combat_role_name(str))
  {
    notify_fail(_LANG_COMBAT_ROLE_TOO_SOON);
    return 0;
  }

  tell_object(this_object(), combat_role_message(i));
  return 1;
}

int do_combat_mode(string str)
{
  int i;

  if (!strlen(str))
  {
    tell_object(this_object(), _LANG_COMBAT_MODE_CURRENT);
    return 1;
  }

  if ((i = member_array(str, COMBAT_MODE_STRINGS)) == -1)
  {
    notify_fail(_LANG_COMBAT_MODE_SYNTAX);
    return 0;
  }

  set_combat_mode(i);
  tell_object(this_object(), _LANG_COMBAT_MODE_SET);

  return 1;
}

mixed * stats() 
{
  mixed *ret;
  ret = ({ 
    ({ "Combat Mode (nosave)",  combat_mode, }), 
    ({ "Combat Role (nosave)",  combat_role, }), 
    ({ "Protector (nosave)",  protector, }), 
      });
  ret += unarmed_combat::stats() + armed_combat::stats();
  
  return (ret);
}
