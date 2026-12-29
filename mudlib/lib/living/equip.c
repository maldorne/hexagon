/*
 * This file merges wear.c and hold.c
 * 
 * old /global/living/armour.c now here too (long time ago hold and wear were 
 * inherited in armour.c)
 *
 * query_living_contents added here from /global/living/carrying.c, 
 * now removed
 *
 * new combat system for CcMud
 * neverbot@Cc, 06/03
 *
 * autoequip removed from here, now in consent.c, neverbot 08/09
 */

#include <basic/money.h>
#include <common/properties.h>
#include <translations/equip.h>
#include <translations/combat.h> // ac types
#include <living/damage-types.h>
#include <living/stats.h>
#include <language.h>

inherit wear "/lib/living/wear";
inherit hold "/lib/living/hold";

void create()
{
  wear::create();
  hold::create();
}

void equip_commands()
{
  add_private_action("do_equip", _LANG_EQUIP_VERBS);
}

void recalc_max_dex_bon()
{
  int max;
  object * obs;
  int i;

  max = 100;

  // create a list with every wielded and worn object
  obs = this_object()->query_weapons_wielded() - ({ nil });
  obs += this_object()->query_worn_ob() - ({ nil });

  for (i = 0; i < sizeof(obs); i++)
    // be sure the object has the query_max_dex_bon function
    //  (every armour and weapon have it)
    if ((obs[i]->query_armour() || obs[i]->query_weapon()) &&
       (obs[i]->query_max_dex_bon() != -1) &&
       (obs[i]->query_max_dex_bon() < max))
      max = obs[i]->query_max_dex_bon();

  if (max != 100)
    this_object()->set_max_dex_bon(max);
  else
    this_object()->set_max_dex_bon(-1);
}

/**
 * Rebuilds what the worn and held items give this living (stats, resistances,
 * ac, to-hit and damage) from the items themselves. Wearing, holding and
 * taking them off call it; call it too when what an item in use gives changes.
 */
void recalc_equip()
{
  object * items;
  mapping resistances;
  mixed stat_bon, value;
  string type;
  int * stats;
  int ac_bon, tohit_bon, damage_bon;
  int i, j;

  // a piece held in two hands is in the hands twice
  items = unique_array(query_worn_ob() + query_held_ob() - ({ nil }));

  stats = allocate_int(NUM_STATS);
  resistances = ([ ]);
  ac_bon = tohit_bon = damage_bon = 0;

  for (i = 0; i < sizeof(items); i++)
  {
    // resistances are properties of the item, by damage type
    for (j = 0; j < sizeof(DAMAGE_ELEMENTAL_TYPES); j++)
    {
      type = DAMAGE_ELEMENTAL_TYPES[j];
      value = items[i]->query_property(type);
      if (intp(value) && value)
        resistances[type] = (resistances[type] ? resistances[type] : 0) + value;
    }

    stat_bon = items[i]->query_equip_stat_bon();
    if (arrayp(stat_bon))
      for (j = 0; j < NUM_STATS && j < sizeof(stat_bon); j++)
        stats[j] += stat_bon[j];

    if (intp(items[i]->query_equip_ac_bon()))
      ac_bon += items[i]->query_equip_ac_bon();
    if (intp(items[i]->query_equip_tohit_bon()))
      tohit_bon += items[i]->query_equip_tohit_bon();
    if (intp(items[i]->query_equip_damage_bon()))
      damage_bon += items[i]->query_equip_damage_bon();
  }

  this_object()->set_equip_bonuses(stats, resistances, ac_bon, tohit_bon, damage_bon);
}

/**
 * What the items in use other than one add to a stat: whether a piece would
 * stack with another before it goes on.
 *
 * @param stat the position of the stat in <living/stats.h>
 * @param item the item left out
 * @return the sum the other worn and held items give
 */
int query_equip_stat_except(int stat, object item)
{
  object * items;
  mixed stat_bon;
  int i, total;

  items = unique_array(query_worn_ob() + query_held_ob() - ({ nil, item }));
  total = 0;

  for (i = 0; i < sizeof(items); i++)
  {
    stat_bon = items[i]->query_equip_stat_bon();
    if (arrayp(stat_bon) && stat >= 0 && stat < sizeof(stat_bon))
      total += stat_bon[stat];
  }
  return total;
}

int * query_total_equip_ac()
{
  int i;
  int * ret, * worn, * held;

  worn = query_total_worn_ac();
  held = query_total_held_ac();

  ret = allocate_int(sizeof(AC_TYPES));

  for (i = 0; i < sizeof(AC_TYPES); i++)
  {
    ret[i] = worn[i] + held[i];
  }

  return ret;
}

int query_equip_ac(int tipo) { return query_held_ac(tipo) + query_worn_ac(tipo); }

// do_equip() by Aragorn
//
// Has to be slightly intelligent as the NPCs depend on this for
//
// Here is how it works (should work :-)
//
// 1. A weapon
// 2. A piece of holdable armour (holdable non-weapon with ac)
// 3. Anything holdable, starting with weapons, then armour, then the rest
// 4. Wearable armour (wearable objects with ac)
// 5. Wearable objects
//
// This means we're going to have a _lot_ of arrays here to do a basic
// job. Luckily equip is only called every blue moon. :-)

// Ok, Aragorn is finished, time for me to clean it up and fix the bugs,
// he forgot to put query_wearable & query_holdable in here, so everything is..
// He had holdable, but not wearable..

int do_equip(string str)
{
  object *obs, *holds, *wears, *cursed;
  string * words;
  int i, j;

  if (this_object()->query_dead())
  {
    notify_fail(_LANG_CANNOT_DO_WHEN_DEAD);
    return 0;
  }

  // 'equip auto [yes|no]': whether a player equips on entering the game
  if (strlen(str))
  {
    words = explode(lower_case(str), " ") - ({ "" });

    if (sizeof(words) && sizeof(words) <= 2 && words[0] == _LANG_EQUIP_AUTO &&
        function_exists("set_auto_equip", this_object()))
    {
      if (sizeof(words) == 2)
      {
        if (affirmative(words[1]))
          this_object()->set_auto_equip(1);
        else if (negative(words[1]))
          this_object()->set_auto_equip(0);
        else
        {
          tell_object(this_object(), _LANG_EQUIP_SYNTAX);
          return 1;
        }
      }

      tell_object(this_object(), this_object()->query_auto_equip() ?
        _LANG_EQUIP_AUTO_ON : _LANG_EQUIP_AUTO_OFF);
      return 1;
    }

    tell_object(this_object(), _LANG_EQUIP_SYNTAX);
    return 1;
  }

  if (this_object()->query_timed_property_exists(PASSED_OUT_PROP))
  {
    notify_fail(this_object()->query_timed_property(PASSED_OUT_PROP));
    return 0;
  }

  // Don't blow your top, the empty array is a shared array. No memory wasted.
  holds = wears = ({ });
  // Get the objects from the player, we don't care about what he's got
  // in various containers
  obs = all_inventory(this_object());

  // Cursed items go first, so they always get their slot
  cursed = ({ });
  for (i = 0; i < sizeof(obs); i++)
    if (obs[i]->query_property(CURSED_PROP))
      cursed += ({ obs[i] });
  obs = cursed + (obs - cursed);

  // Split into holdables and wearables
  for (i = 0; i < sizeof(obs); i++)
  {
    if (!interactive(this_object()) && obs[i]->query_static_property(PC_GAVE_NPC_PROP))
     continue;
    if ( (obs[i]->query_holdable()) && !obs[i]->query_in_use() )
      holds += ({ obs[i] });
    // Items can be both not_holdable & not_wearable, so we have to
    // check both.
    if ((obs[i]->query_wearable()) && !obs[i]->query_in_use() )
      wears += ({ obs[i] });
  }

  // First of all, take care of holdables.
  // The 'if' here is to save a few for-loop checks later
  if (sizeof(holds))
  {
    object *wpns, *harms;
    wpns = harms = ({ });

    // Split in weapons, holdable armour and other objects
    for (i = 0; i < sizeof(holds); i++)
      if (holds[i]->query_weapon())
        wpns += ({ holds[i] });
      // Weapons can have AC, but they are taken care of by the above
      // else if (holds[i]->query_ac_type()) // neverbot
      else if (holds[i]->query_ac() && !holds[i]->query_armour())
        harms += ({ holds[i] });

    holds = holds - wpns - harms;
    
    // Wield a weapon, remember to check if it's actually wielded
    // as it may be a twohanded weapon (or worse) and the person
    // may only have 1 hand. I.e. a loop...
    for (j = 0; j < sizeof(wpns); j++)
      if (this_object()->hold_ob(wpns[j]))
      {
        wpns -= ({ wpns[j] });
        break;
      }

    // Time for a shield of some sort.
    // Note the flaw in the logic:
    //  Someone as a twohanded weapon, a onehanded weapon and a shield.
    //  Assuming the person has 2 hands the two handed weapon _might_
    //  get wielded. Would 1 weapon and 1 shield be better?
    for (j = 0; j < sizeof(harms); j++)
      if (this_object()->hold_ob(harms[j]))
      {
        harms -= ({ harms[j] });
        break;
      }

    // Now just pile the rest of the objects in, starting with weapons
    // Note that we can't really find out if the hold array is full or
    // not. Need another function in hold.c for that.
    // As the number of objects in someone inv tend to be low, this ain't
    // too bad...
    for (j = 0; j < sizeof(wpns); j++)
      this_object()->hold_ob(wpns[j]);
    // More holdable armour, same problem as above.
    for (j = 0; j < sizeof(harms); j++)
      this_object()->hold_ob(harms[j]);
    // holding rest of junk (torches, whatever)
    for (j = 0; j < sizeof(holds); j++)
      this_object()->hold_ob(holds[j]);

    // End of the line for holdable objects. Either we've got
    // no hands left or no holdable objects left.
  }

  // Then put some clothes/armour on the naked critter.
  if (sizeof(wears))
  {
    object *warms;
    warms = ({ });
    // Split in wearable armours and other wearables
    for (i = 0; i < sizeof(wears); i++)
     // if (wears[i]->query_ac_type())
     if (wears[i]->query_ac())
       warms += ({ wears[i] });

    // Subtract one from the other to split the original array
    wears -= warms;

    // equip-all puts on every piece in one go. Once the login grace period has
    // passed, wear_ob leaves the wearer briefly "busy" (PASSED_OUT_PROP) after
    // each piece, and that busy state makes the next wear_ob bounce -- so a
    // second item (e.g. a ring after the trousers) was silently skipped. Clear
    // that per-piece busy between pieces so the whole set goes on, the same way
    // the first-minute-of-login path already equips everything at once.
    for ( j = 0; j < sizeof(warms); j++)
    {
      this_object()->remove_timed_property(PASSED_OUT_PROP);
      this_object()->wear_ob(warms[j]);
    }

    // Then anything without ac.
    for ( j = 0; j < sizeof(wears); j++)
    {
      this_object()->remove_timed_property(PASSED_OUT_PROP);
      this_object()->wear_ob(wears[j]);
    }

    // leave the wearer free after a bulk equip (the last piece would otherwise
    // keep them briefly busy)
    this_object()->remove_timed_property(PASSED_OUT_PROP);

    // End of line here as well.
    // No more objects to wear or no more slots free.
  }

  // Mission accomplished
  return 1;
}

// *************************************************************
//  old /global/living/carrying.c
// *************************************************************

int filter_short(object ob, varargs mixed args...)
{
  return (strlen(ob->query_short()));
}

// This function returns a string containing the formatted output
// of someones inventory. Neatly split up into wielded objects,
// held objects, worn objects and carried objects. And money.
// 'Someone' includes players, npc and corpses.
//
// A few extra lines here and we can have info like:
//   - Which hand something is held/wielded in.
//   - If the object is 1 handed, 2 handed, etc etc
//
// 'self' is true if someone is looking at himself. Basically
// changes a few minor things like:
//    - 'You' instead of 'Playername'
//    - Show exact amount of money instead of the usual messages
//     like 'His purse is fit to burst!'
// Wrap a list to width columns, the lines after the first indented under it.
// Colour tokens are turned into terminal codes first, so they take no width.
private string wrap_list(string text, int width)
{
  string * lines;
  int i;

  lines = explode(sprintf("%-=*s", width, fix_string(text)), "\n") - ({ "" });

  for (i = 0; i < sizeof(lines); i++)
  {
    while (strlen(lines[i]) && lines[i][strlen(lines[i]) - 1] == ' ')
      lines[i] = lines[i][0..strlen(lines[i]) - 2];
  }

  return implode(lines, "\n" + sprintf("%15s", ""));
}

string query_living_contents(int self)
{
  object * wpn, * held, * worn, * carry, money;
  string s, ret, * strs;
  int i, j, col;
  // types of existing armours 
  string * armour_type_locations;

  armour_type_locations = ({
          BODY_OBJECT,
          SHIELD_OBJECT,
          HEAD_OBJECT,
          FEET_OBJECT,
          NECK_OBJECT,
          SHOULDERS_OBJECT,
          FINGER_OBJECT,
          HANDS_OBJECT,
          ARM_OBJECT,
          BELT_OBJECT,
          LEGS_OBJECT,
          PENDANT_OBJECT,
          // This one must be the last
          TIED_OBJECT, // Wearable in a non specific position
          // UNIDENTIFIED_OBJECT,  // Unidentified object
       });

  s = "";
  strs  = ({ });
  carry = ({ });

  wpn  = this_object()->query_weapons_wielded();  // Weapons
  held = this_object()->query_held_ob();          // Every held object (includes weapons)
  worn = this_object()->query_worn_ob();          // Worn objects

  if (!pointerp(wpn))  wpn  = ({ }); else wpn  -= ({ nil });
  if (!pointerp(held)) held = ({ }); else held -= ({ nil });
  if (!pointerp(worn)) worn = ({ }); else worn -= ({ nil });

  held -= wpn;
  // use the sort function of the armour table
  worn = sort_array(worn, "sort_armours", table("armours"));
  money = present(MONEY_NAME, this_object()); // money
  carry = all_inventory(this_object()) - wpn - held - worn - ({ money }); // rest of items
  carry = filter(carry, "filter_short");      // remove hidden items, remain only those responding
                                              // to query_short

  if (sizeof(wpn))
    strs += ({ sprintf( "%-13s", _LANG_EQUIP_WIELDING), capitalize(query_multiple_short(wpn, 1)) + "."});

  // Guess first weapon is in the right/main hand and second in the left/seconday hand:
  // if (sizeof(wpn)){
  //   if (sizeof(wpn) == 2){
  //      strs+=({_LANG_EQUIP_WIELDING, capitalize(wpn[0]->pretty_short())+
  //                       " (right hand).\n             "+
  //                       capitalize(wpn[1]->pretty_short())+
  //                       " (left hand)."});
  //   }
  //   else{
  //     strs += ({_LANG_EQUIP_WIELDING,  query_multiple_short(wpn, 1) + "."});
  //   }
  // }

  if (sizeof(held))
    strs += ({ sprintf( "%-13s", _LANG_EQUIP_HOLDING), capitalize(query_multiple_short(held, 1)) + "."});

  if (sizeof(worn))
  {
    // remove items with type 0
    wpn   = this_object()->query_worn_ob(-1);
    ret   = query_multiple_short(wpn, 1);
    worn -= wpn;

    if (ret != "")
      ret += ".";

    strs += ({ sprintf( "%-13s", _LANG_EQUIP_WEARING), ret });

    col = 0;
    wpn = ({ });

    for (i = 0; i < sizeof(armour_type_locations); i++)
    {
      wpn = ({ });
      for (j = 0; j < sizeof(worn); j++)
      {
        if (worn[j]->query_armour_type() == i+1)
        {
          wpn += ({ worn[j] });
        }
      }
      if (sizeof(wpn))
      {
        if (armour_type_locations[i] != TIED_OBJECT)
          strs += ({ sprintf( "%-13s", " * " + armour_type_locations[i] ), query_multiple_short(wpn, 1) + ".", });
        else
          strs += ({ sprintf( "%-13s", _LANG_EQUIP_TIED), query_multiple_short(wpn, 1) + ".", });
      }
    }
  }

  if (sizeof(carry) && (self != 2))
    strs += ({ sprintf( "%-13s", _LANG_EQUIP_CARRYING), query_multiple_short(carry, 1) + "." });

  // the list after each label wraps to the width of whoever is looking,
  // keeping its continuation lines under the list
  col = (this_user() ? this_user()->query_cols() : 80) - 15;

  for (i = 0; i < sizeof(strs); i++)
  {
    s += strs[i] + ": " + wrap_list(strs[++i], col) + "\n";
    // s += sprintf("%-=13s: %-=*s", strs[i], col,
    //           capitalize(strs[++i])) + "\n";
  }

  if (self == 1)
  {
    if (!sizeof(strs))
      s = _LANG_EQUIP_EMPTY_HANDS + "\n";

    ret = (money ? money->short(0) : "");

    if (!strlen(ret))
      s += _LANG_EQUIP_NO_MONEY;
    else
      s += sprintf("%-*s", this_user()->query_cols(), _LANG_EQUIP_MONEY);
  }
  else
    if (money)
    {
      switch(money->query_number_coins())
      {
        case 0..5:     s += _LANG_EQUIP_OTHER_MONEY_1; break;
        case 6..50:    s += _LANG_EQUIP_OTHER_MONEY_2; break;
        case 51..300:  s += _LANG_EQUIP_OTHER_MONEY_3; break;
        default:       s += _LANG_EQUIP_OTHER_MONEY_4;
      }
    }

  // avoid extra line when empty inventory
  if (s != "")
    s += "\n";
  return s;
}

mixed * stats()
{
  return wear::stats() + hold::stats();
}
