
#include <common/properties.h>
#include <living/food.h>
#include <living/combat.h>
#include <living/quests.h>
#include <living/skills.h>
#include <living/traits.h>
#include <living/effects.h>
#include <mud/secure.h>
#include <user/xp.h>
#include <language.h>

int max_hp, max_gp, total_xp, wimpy;
int hp, xp, gp;

int * volumes;

static int display_monitor_handle;

static mapping damage_done;
static mapping aggro_done;

int headache;

void create() 
{
  damage_done = ([ ]);
  aggro_done = ([ ]);
  volumes = allocate_int(D_SIZEOF);
  max_gp = 1;
  max_hp = 1;
  display_monitor_handle = 0;
  headache = 0;
}

int query_volume(int type);
void update_volumes();

void heart_beat()
{
  int intox;

  intox = query_volume(D_ALCOHOL);

  // handle intoxication dispersion by our selves...
  // they just handle hp recival and sp recival... 
  if (headache)
    if (!--headache) 
    {
      tell_object(this_object(), _LANG_HEALTH_DRUNK_PASSES);
      headache = 0;
    }

  if (intox) 
  {
    if (!(intox-1)) 
    {
      headache = 15;
      tell_object(this_object(), _LANG_HEALTH_DRUNK_STARTS);
      hp -= 2;
      if (hp < 1)
        hp = 1;
    }
  }

  update_volumes();
}

int query_hp() { return hp; }
int query_max_hp() { return max_hp; }
int query_gp() { return gp; }
int query_max_gp() { return max_gp; }
int query_xp() { return xp; }
int query_total_xp() { return total_xp; }
mapping query_damage_done() { return damage_done; }
mapping query_aggro_done() { return aggro_done; }

int set_wimpy(int i)
{
  int j;
  j = this_object()->query_property(FEAR_PROP);

  if (i < j) 
    i = j;
  if (i <= 0)
    i = 0;
  if (i >= 100)
    i = 99;
  
  return (wimpy = i);
}

int query_wimpy() { return wimpy; }

int set_max_hp(int i) 
{
  if (max_hp)
    hp = hp*i/max_hp;
  else
    hp = max_hp;
  max_hp = i;
  if (max_hp==1)
    max_hp = 2;
  if (hp>max_hp)
    hp = max_hp;
  return max_hp;
}

// Made varargs : Radix - March 3, 1997
int set_hp(int i, varargs object hp_remover)
{
  if (i > max_hp)
    i = max_hp;
  hp = i;
  if (hp < 0)
    call_out("do_death", 0,  hp_remover);
  return hp;
}

void end_practise(object loser, object winner)
{
  tell_player(loser, _LANG_HEALTH_PRACTICE_LOSER);
  tell_player(winner, _LANG_HEALTH_PRACTICE_WINNER);
  
  loser->stop_fight(winner);
  winner->stop_fight(loser);    
  
  // 5 hbs == 10 seconds
  loser->add_timed_property(PASSED_OUT_PROP, _LANG_HEALTH_PRACTICE_PASSED_PROP, 5);
}

/**
 * Tells the crimes handler that a player has beaten this NPC in non-lethal
 * combat; it decides whether a guard comes for it.
 *
 * @param winner the player who won
 */
void report_beaten(object winner)
{
  if (winner)
    catch(handler("crimes", this_object())->capture(winner, this_object()));
}

int adjust_aggro(int i, object aggro_doer)
{
  if (aggro_doer && !(int)aggro_doer->query_dead() )
  {
    aggro_done[aggro_doer] += i;
  } 

  return aggro_done[aggro_doer];
}

object query_main_aggro_doer()
{
  object doer;
  object * atts;
  int i, max;
  
  doer = nil;
  atts = this_object()->query_attacker_list();
  max = 0; // aggro values are negative!

  for (i = 0; i < sizeof(atts); i++)
  {
    if (aggro_done[atts[i]] && (aggro_done[atts[i]] < max))
    {
      doer = atts[i];
      max = aggro_done[atts[i]];
    }
  }

  // in case they are starting combat
  if (sizeof(atts) && !doer)
    doer = atts[0];

  return doer;
}

int adjust_hp(int i, varargs object hp_remover)
{
  int color, spared;
  mixed recent;
  hp += i;

  // the damage breaks the trance
  if (i < 0)
    this_object()->remove_trait(TRAIT_TRANCE, TRAIT_END_INTERRUPTED);

  // a caster notes the damage it takes: it keeps it from starting a spell
  if (i < 0 && this_object()->query_known_skill(SKILL_CONCENTRATION))
  {
    recent = this_object()->query_timed_property(PROPERTY_RECENT_DAMAGE);
    this_object()->add_timed_property(PROPERTY_RECENT_DAMAGE,
      (intp(recent) ? recent : 0) - i, 1);
  }

  color = 1; // for color on hp monitor - Radix

  if (hp_remover && !(int)hp_remover->query_dead())
  {
    if (damage_done[hp_remover])
      damage_done[hp_remover] += i;
    else
      damage_done[hp_remover] = i;
    
    if (aggro_done[hp_remover])
      aggro_done[hp_remover] += i;
    else
      aggro_done[hp_remover] = i;
  }

  if (hp > max_hp)
    hp = max_hp;

  // a guard of a citizenship whose guards do not kill never lands the killing
  // blow: the crimes handler passes the loser out and arrests them
  spared = 0;
  if (hp < 1 && hp_remover && hp_remover != this_object() &&
      !hp_remover->query_player() &&
      hp_remover->query_combat_mode() != SAFE_COMBAT)
  {
    if (catch(spared = (int)handler("crimes", this_object())->
                         spare_blow(hp_remover, this_object())))
      spared = 0;
  }

  if (spared)
    hp = 1;
  else if (hp < 0) /* eeek we died! */
  {
    // safe combat, we finish the practice
    if ( // (sizeof(this_object()->query_attacker_list()) == 1) &&  
      hp_remover && (hp_remover->query_combat_mode() == SAFE_COMBAT))
    {
      hp = 1;
      this_object()->stop_fight(hp_remover);
      hp_remover->stop_fight(this_object());
      call_out("end_practise", 0, this_object(), hp_remover);

      // quests of winning in combat (non lethal)
      if (hp_remover->query_player())
      {
        handler(QUESTS_HANDLER, hp_remover)->beaten(hp_remover, this_object());

        // the law may take a beaten NPC to prison, once the fight has ended
        if (!this_object()->query_player())
          call_out("report_beaten", 1, hp_remover);
      }
    }
    else // non safe combat, they die
    {
      if (i > 0 && hp_remover == this_object()) 
        call_out("do_death", 0, nil); // NOT this object, use attacker list
      else
        call_out("do_death", 0, hp_remover);
    }   
  }

  // Radix Jan 1996
  if (hp < max_hp/5)
    color = 0;

  if (interactive(this_object()))
  {
    if (display_monitor_handle)
      remove_call_out(display_monitor_handle);
    display_monitor_handle = call_out("show_monitor", 0, color);
  }

  return hp;
}

/**
 * Shows the hp monitor and forgets its call out: the driver reuses a handle
 * once its call out has run, so a stale one could cancel another (do_death).
 *
 * @param color 0 to show the monitor in the low-health colour
 */
void show_monitor(int color)
{
  display_monitor_handle = 0;
  this_object()->display_monitor(color);
}

int set_max_gp(int i) 
{
  if (max_gp)
    gp = gp * i / max_gp;
  else
    gp = max_gp;

  max_gp = i;

  if (gp > max_gp)
    gp = max_gp;

  return max_gp;
}

int set_gp(int i) 
{
  gp = i;
  if (gp > max_gp)
    gp = max_gp;
  return gp;
}

int adjust_gp(int i) 
{
  if (gp + i < 0)
    return -1;

  gp += i;

  if (gp > max_gp)
    gp = max_gp;

  return gp;
}

void logit(string what, int amount)
{
  if (interactive(this_object()))
  {
    log_file(LOG_XP, "["+ctime(time(),4)+"] " + (string)this_object()->query_cap_name()+" got "+amount+" "+what+
      " from: " + (previous_object()->query_name() ? previous_object()->query_name() : "") +
      ", file: " + file_name(previous_object()) +
      "\n");
  }
}

// new auto-adjust level advancing system, neverbot 7/03
int adjust_xp(int i)
{
  object ob;
  int next_level;

  if (!SECURE->valid_adjust_xp(previous_object(), this_object(), i))
    return xp;

  if (i > XP_LIMIT)
  { 
    logit("xp", i);
    i = XP_LIMIT;
  }

  if (i > 0) 
  {
    i = (100 - wimpy) * i / 100;
    total_xp += i;
  }

  xp += i;

  /* 
  // changed, now guild advancing is via quest
  // neverbot 06/2010
  
  ob = this_object()->query_guild_ob();
  if (ob && (i > 0)) 
  {
    next_level = ob->query_next_level_xp(this_object());
    if ((xp > next_level) && 
      (this_object()->query_guild_level() < ob->query_max_level()) )
    {
      this_object()->adjust_guild_level(1);
      xp -= next_level;
      this_object()->save();
    }
  }
  */

  ob = load_object(this_object()->query_class_ob());
  if (ob && (i > 0)) 
  {
    next_level = ob->query_next_level_xp(this_object());
    if ((xp > next_level) && 
      (this_object()->query_class_level() < ob->query_max_level()) )
    {
      this_object()->adjust_level(1);
      xp -= next_level;
      this_object()->save();
    }
  }

  return xp;
}

// int set_xp(int i) { xp = i; return xp; }
int set_xp(int i) 
{
  // Radix : Aug 1997
  if (!SECURE->valid_adjust_xp(previous_object(), this_object(), i))
    return xp;

  if ( (i-xp) > XP_LIMIT) 
    logit("xp",(i-xp));

  if ( (xp-i) > XP_LIMIT) 
    logit("xp", -(xp-i));

  if (i == -1 || !i) 
    logit("xp", i);

  xp = i;
  return xp;
}

// self added, neverbot 02/2006
string health_string(int self) 
{
  string ret;
  
  if (hp < max_hp/20)
    ret = _LANG_HEALTH_DEATH_THRESHOLD;
  else if (hp < max_hp/10)
    ret = _LANG_HEALTH_CRITICAL_THRESHOLD;
  else if (hp < max_hp/5)
    ret = _LANG_HEALTH_BAD_THRESHOLD;
  else if (hp < max_hp/2)
    ret = _LANG_HEALTH_FAIR_THRESHOLD;
  else if ((float)hp < (float)max_hp/1.2)
    ret = _LANG_HEALTH_SLIGHTLY_INJURED;
  else if (hp == max_hp)
    ret = _LANG_HEALTH_PERFECT_HEALTH;
  else 
    ret = _LANG_HEALTH_GOOD_HEALTH;

  if (!self)
    return _LANG_HEALTH_THEY_ARE + " " + ret;
  else
    return _LANG_HEALTH_YOU_ARE + " " + ret;
}

// functions related to foods and drinks
int adjust_volume(int type, int amt) 
{ 
  if (!pointerp(volumes))
    volumes = allocate_int(D_SIZEOF);
  if (type != D_FOOD && type != D_DRINK)
    return 0;
  return volumes[type] += amt;
}

int query_intoxication() { return volumes[D_ALCOHOL]; }
int adjust_intox(int amt)
{
  if (!pointerp(volumes))
    volumes = allocate_int(D_SIZEOF);
  return volumes[D_ALCOHOL] += amt;
}

int * query_volumes() { return volumes; }
int query_volume(int type) 
{
  if (!pointerp(volumes))
    volumes = allocate_int(D_SIZEOF);
  if (type >= sizeof(volumes))
    return 0;
  return volumes[type];
}

void update_volumes() 
{
  int i;

  if (!volumes)
    return ;
  for (i = 0; i < sizeof(volumes); i++)
    if (volumes[i] > 0)
    volumes[i]--;
  else
    volumes[i] = 0;
}

string intox_string()
{
  if (volumes[D_ALCOHOL] <= 0)
    return _LANG_HEALTH_VOLUME_SOBER;
  if (volumes[D_ALCOHOL] <= 50)
    return _LANG_HEALTH_VOLUME_HAPPY;
  if (volumes[D_ALCOHOL] <= 100)
    return _LANG_HEALTH_VOLUME_DRUNK;
  if (volumes[D_ALCOHOL] <= 500)
    return _LANG_HEALTH_VOLUME_VERY_DRUNK;
  if (volumes[D_ALCOHOL] <= 2000)
    return _LANG_HEALTH_VOLUME_DEAD_DRUNK;
  if (volumes[D_ALCOHOL] <= 6000)
    return _LANG_HEALTH_VOLUME_NEAR_DEATH;
  return _LANG_HEALTH_VOLUME_PRAYING_FOR_DEATH;
}

mixed * stats() 
{
  return ({ ({"Max Hp", max_hp, }),
    ({"Hp", hp, }),
    ({"Max Gp", max_gp, }),
    ({"Gp", gp, }),
    ({"Xp", xp, }),
    ({"Total Xp", total_xp, }),
    ({"Wimpy", wimpy, }),
    ({"Damage Done (nosave)", damage_done, }),
    ({"Aggro Done (nosave)", aggro_done, }),
    ({"Volumes", volumes, }),
    });
}
