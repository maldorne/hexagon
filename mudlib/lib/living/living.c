/* 
 * citizenship functions extracted, neverbot 4/2003
 * new alignment, neverbot 27/4/03
 * it_them removed
 * inheritance improved in general, neverbot 6/03
 * new combat system for CcMud, neverbot 6/03
 *
 * bring to his file the needed logic for recovering life, making it common
 * to players and npcs (old monster::heart_beat and player::heart_beat,
 * now living::heart_beat()), neverbot 04/09
 *
 * do_death added for npcs and players, neverbot 03/09
 */

#include <living/food.h>
#include <living/living.h>
#include <living/health.h>
#include <mud/mudos.h>
#include <common/properties.h>
#include <translations/combat.h>
#include <translations/races.h>

inherit alignment "/lib/core/basic/alignment";
inherit death     "/lib/living/death";
inherit force     "/lib/living/force";
inherit money     "/lib/living/money";
inherit effects   "/lib/living/effects";
inherit traits    "/lib/living/traits";
inherit equip     "/lib/living/equip";
inherit gender    "/lib/core/basic/gender";
inherit stats     "/lib/living/stats";
inherit combat    "/lib/living/combat";
inherit health    "/lib/living/health";
inherit handle    "/lib/living/handle";

inherit queue     "/lib/living/queue";
inherit movement  "/lib/living/movement";

inherit social    "/lib/living/social";
inherit body      "/lib/living/body";
inherit titles    "/lib/living/titles";
inherit family    "/lib/living/family";
inherit riding    "/lib/living/riding";
inherit drunk     "/lib/living/drunk";
inherit spells    "/lib/living/spells";
inherit consent   "/lib/living/consent";
inherit party     "/lib/living/party";
inherit visited   "/lib/living/visited";
inherit follow    "/lib/living/follow";
inherit comm      "/lib/living/communicate";

int hb_counter;
static int hp_counter, gp_counter;
static int no_heal; 

// What a living looks like to whoever looks at it: its description, its race,
// how hurt it is, what it wears and carries. Shared by players and npcs.
string long(string str, int dark)
{
  string s, my_long, race_name, race;
  object ob;

  race_name = "";
  my_long = query_long();
  race = this_object()->query_race_ob();
  ob = race ? load_object(race) : nil;

  if (!undefinedp(ob))
  {
    race_name = ob->query_race_gender_string(this_object(), 1);
  
    // if we have a race object and we do not have a
    // non default long description, use the one from the race object
    if (!strlen(my_long) || my_long == _LANG_RACES_UNKNOWN_DESC)
      my_long = ob->query_desc(this_object());
  }

  // nothing written and no race to ask: the generic description
  if (!strlen(my_long))
    my_long = _LANG_RACES_UNKNOWN_DESC;

  // every description closes its own line, like the race ones do
  if (my_long[strlen(my_long) - 1] != '\n')
    my_long += "\n";

  s = sprintf(
    "\n  %-=*s\n",
    (this_user() ? this_user()->query_cols() - 2 : 79),
    "   " + my_long
    );

  // neverbot, 7/03
  // query_race_gender_string flag returns the string without
  // the article ("human" instead of "the human")
  // a race whose word has a gender of its own gives the article itself
  if (!undefinedp(ob))
    if (race_name != "")
      s += capitalize(query_pronoun()) + _LANG_RACES_IS +
           (ob->query_race_article() ? ob->query_race_article()
                                     : query_numeral(race_name)) + " " +
           race_name + ".\n";

  // s += capitalize(query_pronoun())+" "+health_string(0)+".\n";
  s += capitalize(health_string(0))+".\n";
  s += query_trait_look();
  s += calc_extra_look();
  s += query_living_contents(0);
  return s;
}

void create()
{
  alignment::create();
  death::create();
  force::create();
  money::create();
  effects::create();
  traits::create();
  equip::create();
  gender::create();
  stats::create();
  combat::create();
  health::create();
  handle::create();
  queue::create();
  social::create();
  titles::create();
  riding::create();
  drunk::create();
  spells::create();
  consent::create();
  visited::create();
  comm::create();

  hp_counter = gp_counter = 0;
  hb_counter = 0;
  no_heal = 0;

  // from here we inherit object.c, were the call to
  // setup is, so it must be the last create call
  movement::create();

  // every living has enable_commands activated, so it will respond to living()
  // no, this will be done when set_living_name() is called on a living object, 
  // enable_commands does not exist anymore. Now this happens:
  //  - on a player: from the login object
  //  - on a npc: when set_name is called
  // enable_commands();

  equip_commands();
  hold_commands();
  wear_commands();
  combat_commands();    
  handle_commands();
  social_commands();
  spell_commands();
  consent_commands();
  communicate_commands();
}

int cannot_get_stuff() { return 1; }

void dest_me() 
{
  object *obs;
  int i;

  // out of the party before anything else, so whoever is left keeps theirs
  party::leave_party();

  // and out of the registry of living names
  LIVING_HANDLER->remove_living(this_object());

  obs = deep_inventory(this_object());

  for (i = 0; i < sizeof(obs); i++)
    if (obs[i])
      obs[i]->dest_me();

  movement::dest_me();
}

// What a player sets up again on every entry, a linkdead reconnect included.
// What it carries (inventory and purse) is restored only on a fresh entry, by
// the player's own start_player; NPCs get their purse from the census.
void start_player()
{
  social::start_player();
  family::start_family();
}

// resolve multiple instances between 
// value.c (for every object) and money.c (only for livings)

int query_value() { return money::query_value(); }
mixed * query_money_array() { return money::query_money_array(); }
int query_money(string type) { return money::query_money(type); }
int adjust_money(mixed i, varargs string type) { return money::adjust_money(i, type); }

// end resolving multiple instances

/* 
 * New combat system for CcMud, neverbot 6/03
 * if the player has the PASSED_OUT_PROP, he has 5 less AC points
 */
int query_total_ac(varargs int type)
{
  int ret, eac, bac;
  ret = 0;

  if (undefinedp(type))
    eac = this_object()->query_equip_ac(BLUNT);
  else
    eac = this_object()->query_equip_ac(type);

  bac = this_object()->query_body_ac();

  if (this_object()->query_property(PASSED_OUT_PROP)) 
    ret += 5 + eac + bac;
  else
    ret += 10 + eac + bac;

  // bonus by constitution characteristic added
  ret += this_object()->query_stat_bonus_to_con();

  // bonus to ac by (race) size
  // size 5 == humano
  if (this_object()->query_body_size() <= 3)
    ret += 1;

  return ret;
}

/*
 * New combat system for CcMud, neverbot 6/03
 */
int query_total_wc()
{
  int ret;
  int mastery, i;
  string guild_class;
  object * obs;

  obs = this_object()->query_weapons_wielded();
  ret = 0;

  ret += this_object()->query_stat_bonus_to_dex();
  ret += this_object()->query_tohit_bonus();

  if (guild_class = this_object()->query_class_ob())
    ret += guild_class->query_combat_bonus();

  // if we are unarmed, the coeficient is different
  if (sizeof(obs) == 0)
  {
    ret += this_object()->query_current_unarmed_ability() / 10;
  }
  else // fighting with weapons
  {
    // add the difficulty of the weapon and its enchant
    for (i = 0; i < sizeof(obs); i++)
    {
      ret -= obs[i]->query_difficulty();
      ret += obs[i]->query_enchant();
    }

    // bonus by current mastery
    mastery = this_object()->query_current_mastery_value() / 10;
    
    if (mastery <= 0) mastery = 1;

    // with multiple weapons we divide the mastery value
    mastery = mastery/sizeof(obs);
    
    ret += mastery;
  }

  // add the bonus for the level
  // every 5 class levels, a wc point is added
  ret += this_object()->query_level() / 5;
  return ret;
}

int query_hb_counter()
{
  return hb_counter;
}

int query_hb_diff(int oldc)
{
  if (hb_counter > oldc) 
    return hb_counter - oldc;
  else return oldc - hb_counter;
}

void heal_hp(int i)
{
  if (i && (query_hp() < query_max_hp()) && (query_hp() >= 0) && !no_heal)
    hp++;
  return;
}

void heal_gp(int i, int intox)
{
  if (i && intox < 200 && query_gp() < query_max_gp() && !no_heal)
    gp++;
  return;
}

/**
 * The seconds a living with a stat value (its constitution for hit points,
 * its main stat for gp) waits on average for each point it regenerates: the
 * exact expectation of the rule in heart_beat, E[T] = sum of P(T > n), where
 * the counter reads n at the check of the beat n + 1.
 *
 * @param  stat  the constitution or main stat value
 * @return the average seconds per point
 */
float query_regen_seconds(int stat)
{
  float waiting, beats, chance;
  int beat;

  waiting = 1.0;
  beats = 0.0;

  for (beat = 0; beat < 200 && waiting > 0.0; beat++)
  {
    // P(T > beat): no point yet at any of the earlier checks
    beats += waiting;

    chance = (float)(beat + stat - REGEN_THRESHOLD + 1) / (float)REGEN_RANDOM;
    if (chance < 0.0)
      chance = 0.0;
    if (chance > 1.0)
      chance = 1.0;

    waiting *= 1.0 - chance;
  }

  return beats * (float)HEART_BEAT_TIME;
}

// Hamlet -- this is so noncombat rooms can keep players from healing
void set_no_heal() { no_heal = 1; }
void set_heal() { no_heal = 0; }

void heart_beat()
{
  int regen_gp, regen_hp;
  int race_regen_gp, race_regen_hp;

  regen_gp = regen_hp = 0;
  race_regen_gp = race_regen_hp = 0;

  // before combat, so whatever a lasting effect sets holds for this round
  effects::tick_lasting_effects();

  if (!this_object())
    return;

  // the traits tick at the same point, and may kill or destruct as well
  traits::tick_traits();

  if (!this_object())
    return;

  // the place hears this living is there another beat (a pool burns, the
  // water drowns or drags), and may kill it
  if (environment())
    environment()->event_heart_beat(this_object());

  if (!this_object())
    return;

  combat::heart_beat();

  // Both of these can destruct us and everything below would then run on an
  // object that is no longer there: combat can kill, and the queue performs
  // whatever the player typed -- quitting among it. queue.c guards its own
  // continuation the same way.
  if (!this_object())
    return;

  queue::heart_beat(); // queue.c, will do act()

  if (!this_object())
    return;

  hb_counter++;

  if (query_race_ob() && !(hb_counter & 31) )
    query_race_ob()->race_heartbeat(this_object());

  // weather only for players
  if (this_object()->query_player() && 
     ((hb_counter%5) == 0) && 
      environment(this_object()))
  {
    this_object()->weather_heart_beat();
  }

  // Quark, adding heart beat to curses.
  // if (!(hb_counter & 31))
  //   this_object()->curses_heart_beat();

  // hp regen system updated, neverbot@Cc, 13/7/03
  if ((hp_counter + query_con()) >= REGEN_THRESHOLD + random(REGEN_RANDOM))
    regen_hp = 1;
  if ((gp_counter + query_gp_main_stat()) >= REGEN_THRESHOLD + random(REGEN_RANDOM))
    regen_gp = 1;

  if (regen_hp || regen_gp) 
  {
    if (regen_hp)
      hp_counter = -1;
    if (regen_gp)
      gp_counter = -1;

    if (query_race_ob())
    {
      // racial check (if the race is in a condition to regen hp)
      //  ie: drows only in the underdark, etc...
      if (regen_hp && query_race_ob()->query_regen_hp(this_object()))
        heal_hp(regen_hp);
      if (regen_gp && query_race_ob()->query_regen_gp(this_object()))
        heal_gp(regen_gp, query_volume(D_ALCOHOL));
    }
    else
    {
      if (regen_hp)
        heal_hp(regen_hp);
      if (regen_gp)
        heal_gp(regen_gp, query_volume(D_ALCOHOL));
    }
  }

  hp_counter++;
  gp_counter++;
 
  if (this_object()->query_player() && this_object()->query_is_quiet())
  {
    hp_counter++;
    gp_counter++;
  }

  health::heart_beat();
  drunk::heart_beat();
  comm::heart_beat();
}

/**
 * Drops everything the living was running: every effect in execution, every
 * lasting effect and the action queue.
 *
 * The heart_beat handler calls it when the heart_beat errors, and the restart
 * command before turning the heart_beat back on, so a broken effect cannot
 * fail again on the next beat.
 */
void heart_beat_failed()
{
  // each on its own, so one failing does not keep the others
  catch(effects::clear_active_effects());
  catch(effects::clear_lasting_effects());
  catch(queue::flush_actions());
}

mixed * stats() 
{
  return alignment::stats() +
         death::stats() +
         force::stats() +
         money::stats() +
         effects::stats() +
         traits::stats() +
         equip::stats() +
         gender::stats() + 
         stats::stats() + 
         combat::stats() + 
         health::stats() + 
         handle::stats() + 
         queue::stats() + 
         social::stats() +
         riding::stats() +
         drunk::stats() +
         spells::stats() +
         consent::stats() +
         visited::stats() +
         follow::follow_stats() +
         comm::stats() +
         movement::stats();
}
