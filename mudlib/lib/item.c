/* Item.c
 * Made by Baldrick.
 * to be used instead of /std/object on *EVERY* object that can be carried.
 *
 * Right now it's only armour.c and weapon.c that inherits it.
 * and for now that's the only one needing it..
 * unless you have any wear / wieldable items.. the should also inherit this
 *
 * Modified by neverbot@Cc, April/03, to generalize and include functions from 
 * other files (/std/basic/item_misc.c).
 *
 * Removed /obj/handlers/item_handler.c, to change the way guilds, races, 
 *  deities, etc. of the item are checked, neverbot 4/03
 * Now the item has a list of strings that correspond to the query_name of 
 *  each living object (query_guild_name, query_race_name, etc.), instead of 
 *  working through properties.
 *
 * How to customize objects:
 *
 * If we need it to be for a specific race, guild, deity, etc., we just have 
 *  to set_guild_ob("/path/of/the/guild.c") (or an array of them, any of which may use it, .c included, compared
 *  exactly with the guild_ob of the wielder or wearer; query_guild_obs() gives the list), set_race, etc., or gender
 *  with set_needed_gender(1 or 2). Never filter by properties: the check is made in set_in_use.
 * The object can be made for a single player by using 
 *  add_property("player", name);
 * The object can be made for a quest by adding the property 
 *  add_property("property", property) and only players who have the property 
 *  <property> can use it.
 * If the CURSED_PROP property is set (see properties.h), it cannot be removed 
 *  or wielded, and the message returned by object->query_property(CURSED_PROP) 
 *  will be displayed. A list of two messages can be used instead of a single 
 *  string, and the second message will be displayed in the room where the 
 *  character is located.
 * The same applies to the "messon" and "messoff" properties for giving messages 
 *  when equipping and unequipping.
 * Removed properties for increasing stats, ac or thac0... we will leave that 
 *  for people who know how to use temporary combat bonuses and similar 
 *  functions instead of allowing any programmer to create powerful objects.
 *
 * Added inheritance of read_desc, formerly in all objects in the mud, now 
 *  only in items. neverbot 24/08/2008
 *
 * Added magical resistances to objects through properties
 *    add_property("resistance type", percentage);
 *    Resistance types are the damage type ids in <living/damage-types.h>
 *    neverbot 13/17/2009
 * 
 * hit_item() added, old hit_weapon, hit_armour, hit_shield removed, neverbot 02/2023
 *
 * What an item gives whoever wears or holds it (stats, ac, to-hit, damage and
 *  the resistance properties) is declared with set_equip_*, and the living
 *  rebuilds it from its items in use on every change, neverbot 12/2026
 * 
 */

inherit obj       "/lib/core/object";
inherit alignment "/lib/core/basic/alignment";
inherit condition "/lib/core/basic/condition";
inherit read_desc "/lib/core/basic/read_desc";

// included so items have the same nomber of social objects than a living
//  (race, race_group, guild, etc).
#include <living/living.h>
#include <common/properties.h>
#include <basic/condition.h>
#include <living/social.h>
#include <living/damage-types.h> // resistances definitions
#include <living/stats.h> // stat positions
#include <language.h>

int wearable;
int holdable;
int size;
int hands;  /* Hamlet */
int in_use;
int gender_needed;
string * list; // name list (similar to the object list of a living)
// the guilds that may use it, when it is restricted to more than one
string * guild_obs;
// the races that may use it, when it is restricted to more than one
string * race_ids;
// the perceived alignment a user needs, see set_needed_ext_align
int needed_ext_align;
// what it gives whoever wears or holds it: stats by position in
// <living/stats.h> (nil when none), and ac, to-hit and damage bonuses
private int * equip_stat_bon;
private int equip_ac_bon, equip_tohit_bon, equip_damage_bon;

int query_valid_race(object who);
int query_valid_align(int align);

void create()
{
  int i;
  holdable = wearable = 0;
  size = 0;                 // Fix by Wonderflug
  gender_needed = 0;
  needed_ext_align = 0;
  hands = 1;

  list = allocate(NUM_SOCIAL_OBJECTS);
  for (i = 0; i<sizeof(list); i++)
    list[i] = NULL_SOCIAL_VALUE;

  alignment::create(); // neverbot
  condition::create();
  obj::create();
  read_desc::create();
}

void init()
{
  obj::init();
}

void set_holdable(int i)
{
  holdable = i;
  if (wearable && holdable)
    wearable = 0;
}

void set_wearable(int i)
{
  wearable = i;
  if (wearable && holdable)
    holdable = 0;
}

int query_holdable() { return holdable; }
int query_wearable() { return wearable; }
int query_in_use() { return in_use; }

/**
 * Has whoever uses this item rebuild what its items give, when what this one
 * gives changes while it is worn or held.
 */
private void update_wearer()
{
  if (in_use && environment() && living(environment()))
    environment()->recalc_equip();
}

/**
 * Sets what the item adds to a stat of whoever wears or holds it.
 *
 * @param stat the position of the stat in <living/stats.h> (INT_POS...)
 * @param value what it adds, negative to take away
 */
void set_equip_stat_bon(int stat, int value)
{
  if (stat < 0 || stat >= NUM_STATS)
    return;

  if (!equip_stat_bon)
    equip_stat_bon = allocate_int(NUM_STATS);

  equip_stat_bon[stat] = value;
  update_wearer();
}

int * query_equip_stat_bon() { return equip_stat_bon; }

/**
 * Sets what the item adds to the body ac of whoever wears or holds it, on top
 * of the ac of the item itself.
 */
void set_equip_ac_bon(int value)
{
  equip_ac_bon = value;
  update_wearer();
}

int query_equip_ac_bon() { return equip_ac_bon; }

/**
 * Sets what the item adds to hit to whoever wears or holds it, in every attack.
 */
void set_equip_tohit_bon(int value)
{
  equip_tohit_bon = value;
  update_wearer();
}

int query_equip_tohit_bon() { return equip_tohit_bon; }

/**
 * Sets what the item adds to the damage of whoever wears or holds it, in
 * every attack.
 */
void set_equip_damage_bon(int value)
{
  equip_damage_bon = value;
  update_wearer();
}

int query_equip_damage_bon() { return equip_damage_bon; }

/* Sizes.. This will be used in wield and wear and later also by containers.
 * Will have it here and not in /std/object because the roomsize is something
 * else..
 * Baldrick aug '95.
 */
void set_size(int i)
{
    size = i;
} /* void size */

int adjust_size(int i)
{
    size += i;
    return size;
} /* adjust_size */

int query_size()
{
    return size;
}

/* Hamlet Sep 1995 */
void set_hands_needed(int i)
{
    hands = i;
}

int query_hands_needed() { return hands; }

// Radix, needed for long()
// string cond_string() { return(0); }

// Radix moved long() from /obj/weapon.c & armour.c to here.
// Also added calc_extra_look() cause it was unused (though inherited)
// Jan 18, 1996
string long(varargs string s, int dark)
{
  string cond, xtra, help;
  if ((this_object()->query_weapon()) ||
      (this_object()->query_armour()) ||
      (this_object()->query_shield()) )
  {
    cond = cond_string();
  }

  xtra = calc_extra_look();

  if (function_exists("query_help", this_object()))
    help = _LANG_ITEM_HAS_HELP;

  if (!cond)
    cond = "";
  if (!xtra)
    xtra = "";
  if (!help)
    help = "";

  return wrap(obj::long(), (this_user() ? this_user()->query_cols() : 80), 1) + 
         read_desc::long() + xtra + help + cond;
}

/* **************************
 *  old /std/basic/item_misc.c added here, it was not being used
 *  anywhere else, neverbot 4/03
 * **************************/

// Move hack so that wearables/holdables will leave the wear/hold
// arrays of living creatures.

int move(mixed dest, varargs mixed messout, mixed messin)
{
  object ob;
  int i;
  int unused_it;

  unused_it = 0;  /* Hamlet's nastiness */

  /* Next line is Hamlet's and it's ugly, but needed */
  if (this_object()->query_in_use())
  {
    this_object()->set_in_use(0);
    unused_it = 1;
  }

  ob = environment(this_object());
  i = (int)obj::move(dest, messout, messin);

  // it has left, so the wearer forgets it even if busy (forced)
  if (!i && unused_it && objectp(ob) && living(ob))
  {
    if (this_object()->query_holdable())  /* Hamlet fixed me */
      ob->unhold_ob(this_object());
    else if (this_object()->query_wearable()) /* hamlet fixed me */
      ob->unwear_ob(this_object(), 1);
  }

  if (i && unused_it)
    this_object()->set_in_use(1); /* Hamlet */

  return i;
}

/* Added april '95 by Baldrick, does the same as the move, just for dest_me
 * Not sure if it will work tho
 */
void dest_me()
{
  object ob;

  ob = environment(this_object());

  if (in_use && objectp(ob) && living(ob))
    if (this_object()->query_holdable()) /* Hamlet fixed me */
      ob->unhold_ob(this_object());
    else if (this_object()->query_wearable()) /* Hamlet */
      ob->unwear_ob(this_object(), 1);
  ::dest_me();
} /* void dest_me */

// Major hack, Taniwha 1996, most of it is in HANDLER
// To clean up adding resistances on magic stuff, stat mods etc
// handler removed to do here the checks, neverbot 4/03
// (changed the way guilds/races/etc are handeled for objects).
int set_in_use(int i)
{
  mixed str;

  // taking off what is not in use does nothing, so a second call (move
  // takes it off and then has the wearer forget it) repeats no message
  if (!i && !in_use)
    return 0;

  // every refusal below puts it back
  in_use = i;

  // Taniwha, see if there is any cute stuff
  /*
  if ( (!(sizeof(map_prop) || sizeof(timed_prop) ||
         sizeof(query_static_properties())) &&
       (this_object()->query_align() == 0) )) return i;
  */
  // check contrary alignment in items, idea of Iolo@Rl
  // (only to put it on: taking it off is never refused for it)
  if (i && intp(this_object()->query_align()))
  {
    if ( ((this_object()->query_align()<0) && (environment(this_object())->query_align()>100)) ||
          ((this_object()->query_align()>100) && (environment(this_object())->query_align()<0)) )
    {
      tell_object(environment(this_object()),"Sientes un extraño remordimiento al coger "+
                 (this_object()->query_gender()?(this_object()->query_article(this_object()->short())+" "):"tu ")+
                 this_object()->short()+". Te ves obligado a soltarlo.\n");
      in_use = 0;
      return 0;
    }
  }

  if (i)
  {
    // check race
    if (list[RACE_OB] != NULL_SOCIAL_VALUE)
    {
      if (!query_valid_race(environment(this_object())))
      {
        tell_object(environment(this_object()), "Este objeto requiere que seas de una raza "+
                    "concreta para que puedas usarlo.\n");
        in_use = 0;
        return 0;
      }
    }

    // check perceived alignment
    if (!query_valid_align(environment(this_object())->query_ext_align()))
    {
      tell_object(environment(this_object()), "Este objeto requiere que tengas una "+
                  "alineación concreta para que puedas usarlo.\n");
      in_use = 0;
      return 0;
    }

    // check class
    if (list[CLASS_OB] != NULL_SOCIAL_VALUE)
    {
      if (list[CLASS_OB] != environment(this_object())->query_class_id())
      {
        tell_object(environment(this_object()), "Este objeto requiere que seas de una clase "+
                    "concreta para que puedas usarlo.\n");
        in_use = 0;
        return 0;
      }
    }

    // check guild
    if (list[GUILD_OB] != NULL_SOCIAL_VALUE)
    {
      if (member_array(environment(this_object())->query_guild_ob(),
                       guild_obs ? guild_obs : ({ list[GUILD_OB] })) == -1)
      {
        tell_object(environment(this_object()), "Este objeto requiere que seas de un gremio "+
                    "concreto para que puedas usarlo.\n");
        in_use = 0;
        return 0;
      }
    }

    // check job
    if (list[JOB_OB] != NULL_SOCIAL_VALUE)
    {
      if (member_array(list[JOB_OB],
            environment(this_object())->query_job_names()) == -1)
      {
        tell_object(environment(this_object()), "Este objeto requiere que seas de un oficio "+
                    "concreto para que puedas usarlo.\n");
        in_use = 0;
        return 0;
      }
    }

    // check race group
    if (list[RACEG_OB] != NULL_SOCIAL_VALUE)
    {
      if (list[RACEG_OB] != environment(this_object())->query_race_group_name())
      {
        tell_object(environment(this_object()), "Este objeto requiere que seas de un grupo "+
                    "racial concreto para que puedas usarlo.\n");
        in_use = 0;
        return 0;
      }
    }

    // check clan
    if (list[GROUP_OB] != NULL_SOCIAL_VALUE)
    {
      if (list[GROUP_OB] != environment(this_object())->query_group_name())
      {
        tell_object(environment(this_object()), "Este objeto requiere que seas de un grupo "+
                    "concreto para que puedas usarlo.\n");
        in_use = 0;
        return 0;
      }
    }

    // check deity
    if (list[DEITY_OB] != NULL_SOCIAL_VALUE)
    {
      if (list[DEITY_OB] != environment(this_object())->query_deity_name())
      {
        tell_object(environment(this_object()), "Este objeto requiere que adores a una deidad "+
                    "concreta para que puedas usarlo.\n");
        in_use = 0;
        return 0;
      }
    }

    // check citizenship
    if (list[CITY_OB] != NULL_SOCIAL_VALUE)
    {
      if (list[CITY_OB] != environment(this_object())->query_city_name())
      {
        tell_object(environment(this_object()), "Este objeto requiere que tengas una ciudadanía "+
                    "concreta para que puedas usarlo.\n");
        in_use = 0;
        return 0;
      }
    }

    // check gender of wearer/wielder
    if (gender_needed > 0)
    {
      if (gender_needed != environment(this_object())->query_gender() )
      {
        tell_object(environment(this_object()), "Este objeto esta diseñado para alguien "+
                     "de otro sexo.\n");
        in_use = 0;
        return 0;
      }
    }

    // checks taken from the old item_handler.c
    // individual player
    if (this_object()->query_property("player") &&
       (environment(this_object())->query_name() != this_object()->query_property("player")))
    {
      tell_object(environment(this_object()),"No puedes usar "+(string)this_object()->short()+
         ", ya que ha sido diseñado específicamente para otra persona.\n");
      in_use = 0;
      return 0;
    }

    // quest item, tagged when got
    if (this_object()->query_property("property") &&
       (!environment(this_object())->query_property(this_object()->query_property("property"))))
    {
      tell_object(environment(this_object()), "No puedes utilizar "+(string)this_object()->short()+
           ", ya que no te has ganado el derecho a usarlo.\n");
      in_use = 0;
      return 0;
    }

    str = this_object()->query_property("messon");

    if (stringp(str))
      tell_object(environment(this_object()), str +".\n"); // single string, tell wearer
    else if (pointerp(str)) // array, wearer + tell_room
    {
      tell_object(environment(this_object()),str[0]+".\n");
      if (sizeof(str) > 1 && environment(environment(this_object())))
      {
          tell_room(environment(environment(this_object())),str[1]+".\n",environment(this_object()));
      }
    }

    // the resistances it gives are read by the wearer (recalc_equip), it
    // never adds them itself
  } // end we are wearing
  else  // unwearing
  {
    str = this_object()->query_property(CURSED_PROP);

    if (str)
    {
      if (stringp(str))
        tell_object(environment(this_object()),str+".\n");
      else if (pointerp(str))
      {
        tell_object(environment(this_object()),str[0]+".\n");
        if (sizeof(str) >1  && environment(environment(this_object())))
          tell_room(environment(environment(this_object())), str[1]+".\n", environment(this_object()));
      }

      tell_object(environment(this_object()),"Lo siento, "+
           (string)this_object()->short()+ " está maldito.\n");
      // a cursed item stays on
      in_use = 1;
      return 1;
    }

    str = this_object()->query_property("messoff");

    if (stringp(str))
       tell_object(environment(this_object()),str+".\n");
    else if (pointerp(str))
    {
      tell_object(environment(this_object()),str[0]+".\n");
      if (sizeof(str) > 1 && environment(environment(this_object())))
      {
        tell_room(environment(environment(this_object())),str[1]+".\n",environment(this_object()));
      }
    }
  }

  // catch(in_use = HANDLER->local_in_use(i, environment(this_object()), this_object()));
  return in_use;
} /* set_in_use() */

// functions for item personalization
int query_gender_needed(){ return gender_needed; }
void set_gender_needed(int i){ gender_needed = i; }

// race and class are ids, see <living/races.h> and <living/classes.h>
void set_class(string str){ list[CLASS_OB] = str; }
/**
 * Restricts the item to a guild, or to any of several: the full path of each
 * guild object, .c included.
 */
void set_guild_ob(mixed path)
{
  if (pointerp(path))
  {
    guild_obs = ({ }) + path;
    list[GUILD_OB] = sizeof(path) ? path[0] : NULL_SOCIAL_VALUE;
    return;
  }
  guild_obs = nil;
  list[GUILD_OB] = path;
}

string * query_guild_obs()
{
  return guild_obs ? guild_obs : (list[GUILD_OB] != NULL_SOCIAL_VALUE ? ({ list[GUILD_OB] }) : ({ }));
}
/**
 * Restricts the item to a race, or to any of several: the race ids. A race
 * named admits every lineage of it, a lineage named admits only that lineage.
 */
void set_race(mixed ids)
{
  if (pointerp(ids))
  {
    race_ids = ({ }) + ids;
    list[RACE_OB] = sizeof(ids) ? ids[0] : NULL_SOCIAL_VALUE;
    return;
  }
  race_ids = nil;
  list[RACE_OB] = ids;
}

string * query_races()
{
  return race_ids ? race_ids : (list[RACE_OB] != NULL_SOCIAL_VALUE ? ({ list[RACE_OB] }) : ({ }));
}

/**
 * Whether a living is of a race the item admits; true when it names none.
 *
 * @param who the wearer or wielder
 */
int query_valid_race(object who)
{
  string * ids;
  string base;

  ids = query_races();
  if (!sizeof(ids))
    return 1;

  base = who->query_base_race_id();
  return member_array(who->query_race_id(), ids) != -1 ||
         (strlen(base) && member_array(base, ids) != -1);
}

/**
 * Restricts the item by the perceived alignment of the user, with the values
 * of the guilds: 0 does not matter, 1 neutral, 100 good, -100 evil.
 */
void set_needed_ext_align(int value) { needed_ext_align = value; }

int query_needed_ext_align() { return needed_ext_align; }

/**
 * Whether a perceived alignment satisfies set_needed_ext_align.
 */
int query_valid_align(int align)
{
  switch (needed_ext_align)
  {
    case 1:    return align >= 0 && align <= 100;
    case 100:  return align > 100;
    case -100: return align < 0;
    default:   return 1;
  }
}
void set_race_group(string str){ list[RACEG_OB] = str; }
void set_group(string str){ list[GROUP_OB] = str; }
void set_deity(string str){ list[DEITY_OB] = str; }
void set_city(string str){ list[CITY_OB] = str; }
void set_job(string str){ list[JOB_OB] = str; }

// added by neverbot, 6/03
// we should check if this won't make weapons ruin too fast nor too slow
int hit_item(varargs int damage)
{
  int res;
  res = this_object()->adjust_cond(-1);

  if ((res <= 0) && interactive(environment(this_object())) )
    tell_player(environment(this_object()), _LANG_ITEM_BREAKS);
  
  return res;
}

mapping query_auto_load_attributes()
{
  return ([ 
      "::" : ::query_auto_load_attributes() 
    ]) + 
    ((cond != MAX_COND) ? ([ "condition" : cond ]) : ([ ]));
}

void init_auto_load_attributes(mapping attribute_map)
{
  if (!undefinedp(attribute_map["condition"]))
    cond = attribute_map["condition"];
  else
    cond = MAX_COND;

  if (!undefinedp(attribute_map["::"]))
    ::init_auto_load_attributes(attribute_map["::"]);

  // resistance properties saved when the damage types were keyed by their
  // translated names are renamed to the ids
  if (map_sizeof(map_prop))
    map_prop = table("damage-types")->migrate_legacy_keys(map_prop);
}

mixed * stats()
{
  mixed * ret;

  ret = obj::stats() +
    alignment::stats() +
    condition::stats() +
    read_desc::stats();

  ret += ({
     ({ "Wearable", wearable, }),
     ({ "Holdable", holdable, }),
     ({ "Size", size, }),
     ({ "Hands", hands, }),
     ({ "In Use", in_use, }),
     ({ "Gender Needed", gender_needed, }),
     ({ "Data List", list, }),
         });
  return ret;
}
