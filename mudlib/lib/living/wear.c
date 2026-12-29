/* Taniwha was here 09/94
 * extended the code to allow more types
 * so clothing like shirts can be worn with armour
 *
 * Wear.c used for wearable objects.. or rather for players to be able
 * to wear armour and other stuff.
 * Will make it possible for items to be worn even if they're not armour.
 * And also make armour heldable, not only wearable.
 * It is completely rewritten by Baldrick, april '94
 * (With a lot help from Aragorn)
 *
 * we will have different types of worn objects.
 * Body armour, Body clothing, boots/shoes and head will be one only.
 * Rings will be multipple.  Maybe add an amount_heads ? :=)
 * It won't be any problem to add new types later.
 *
 * max dex bon added, skill malus added, neverbot
 */

#include <common/properties.h>
#include <translations/armour.h>
#include <translations/combat.h> // ac types for clothing
#include <language.h>

#define MAXTYPES 20

private mixed * worn_objects;
private int * armour_types;
private int * worn_ac;
private int max_dex_bon;
private int skill_malus;

int query_skill_malus() { return skill_malus; }

int unwear_ob(object ob, varargs int forced);
int do_unwear_ob(object ob, varargs int forced);
int wear_ob(object ob);
int query_legal_wear(object ob);
int do_wear_ob(object ob);
void reset_types();
object *query_worn_ob(varargs int type);
int query_max_dex_bon() { return max_dex_bon; }
int set_max_dex_bon(int i) { return max_dex_bon = i; }
int * query_total_worn_ac() { return worn_ac; }
// physical types have a total rebuilt with each piece's bonus against them,
// elemental ones add the base ac of the worn pieces (they have no per-type bonus)
int query_worn_ac(int type)
{
  int i, ret;

  if (type < 0)
    return 0;
  if (type < sizeof(worn_ac))
    return worn_ac[type];

  ret = 0;
  for (i = 0; i < sizeof(worn_objects); i++)
    if (worn_objects[i] && !undefinedp(worn_objects[i]->query_ac()))
      ret += worn_objects[i]->query_ac();
  return ret;
}

/**
 * Rebuilds the ac and the skill malus of the worn pieces from the pieces
 * themselves, never adjusting a running total, and then everything else
 * they give (recalc_equip in equip.c).
 */
private void recalc_worn()
{
  mixed malus;
  int i, j;

  worn_ac = allocate_int(sizeof(AC_TYPES));
  skill_malus = 0;

  for (i = 0; i < sizeof(worn_objects); i++)
  {
    if (!worn_objects[i])
      continue;

    // ignore items with no ac
    if (!undefinedp(worn_objects[i]->query_ac()))
      for (j = 0; j < sizeof(AC_TYPES); j++)
        worn_ac[AC_TYPES[j]] += worn_objects[i]->query_ac_against(AC_TYPES[j]);

    malus = worn_objects[i]->query_skill_malus();
    if (intp(malus))
      skill_malus += malus;
  }

  // always negative or zero
  if (skill_malus > 0)
    skill_malus = 0;

  this_object()->recalc_equip();
}

void create()
{  
  worn_objects = ({ });
  // allocate with zero value
  worn_ac = allocate_int(sizeof(AC_TYPES));
  
  // a negative number means no max
  max_dex_bon = -1;
  reset_types();
}

void wear_commands()
{
  add_private_action("do_wear",   _LANG_WEAR_VERBS);
  add_private_action("do_unwear", _LANG_UNWEAR_VERBS);
}

object * query_worn_ob(varargs int type)
{
  int i;
  object * ret;

  ret = ({ });

  // out of range there are no items
  if (type < -1 || type > 14)
    return ({ });

  // if no type passed, return everything
  if (!type)
    return worn_objects;

  if (type == -1)
    type = 0; // to view items without type

  for (i = 0; i < sizeof(worn_objects); i++)
    if (worn_objects[i] && worn_objects[i]->query_armour_type()==type)
      ret += ({ worn_objects[i] });

  return ret;
}

/**
 * The worn piece that covers a body location.
 *
 * @param location name of the location (as given by obtain_location)
 * @return the first worn piece whose localization is that location, or nil
 *         (also nil for an empty location)
 */
object query_armour_at(string location)
{
  int i;

  if (!location || location == "")
    return nil;

  for (i = 0; i < sizeof(worn_objects); i++)
    if (worn_objects[i] && worn_objects[i]->query_localization() == location)
      return worn_objects[i];

  return nil;
}

/**
 * Picks a body location to hit (random, as the race decides) and the worn piece
 * that covers it. Weapons, unarmed combat, spells and skills all aim through it.
 *
 * @return ({ damage multiplier, location name, covering piece or nil }). A living
 *         without locations gives ({ 1.0, "", nil }).
 */
mixed * pick_hit_location()
{
  mixed local;

  local = this_object()->obtain_location();

  if (!local)
    return ({ 1.0, "", nil });

  return ({ local[0], local[1], query_armour_at(local[1]) });
}

// Armour absorption of elemental damage: the piece absorbs by its base ac,
// modified by its own resistance to the element (negative means a weakness,
// and the damage grows). The wearer's global resistance is not applied here,
// since wearing the piece already adds its resistance to it.
private int elemental_absorbed(object piece, int type, int damage)
{
  mixed piece_resistance;
  int percent;

  percent = piece->query_ac_against(type) * 10;
  if (percent > 100)
    percent = 100;
  if (percent < 0)
    percent = 0;

  piece_resistance = piece->query_property(DAMAGE_ELEMENTAL_TYPES[type - sizeof(AC_TYPES)]);
  if (intp(piece_resistance))
    percent += piece_resistance;

  if (percent > 100)
    percent = 100;
  if (percent < -100)
    percent = -100;

  return damage * percent / 100;
}

/**
 * How much of a hit a worn piece absorbs. It only computes: wearing the piece
 * down (piece->hit_item(n)) is up to the caller.
 *
 * @param piece the covering piece (see pick_hit_location)
 * @param type damage type: a physical type (AC_TYPES) or an elemental one
 * @param damage the damage before absorption
 * @return the absorbed damage; elemental damage may give a negative value
 *         when the piece is weak against the element
 */
int absorb_hit(object piece, int type, int damage)
{
  int percent;

  // elemental attacks use the elemental rule of the armour
  if (type >= sizeof(AC_TYPES))
    return elemental_absorbed(piece, type, damage);

  // calculate damage percentage absorbed by the armour
  if (piece->query_ac_against(type) > 0)
  {
    if (piece->query_ac_against(type) > 10)
      percent = 100;
    else
      percent = piece->query_ac_against(type) * 10;

    return damage * percent / 100;
  }

  return 0;
}

void reset_types()
{
  int e;
  armour_types = allocate(MAXTYPES);

  for (e = 0; e < MAXTYPES; e++)
    armour_types[e] = 0;
}

// `forced` takes off a piece that is going away (destroyed, broken) whatever
// holds it on: being busy, or a curse.
int unwear_ob(object ob, varargs int forced)
{
  if (!ob)
    return 0;

  if (!forced && this_object()->query_timed_property_exists(PASSED_OUT_PROP))
  {
    notify_fail(this_object()->query_timed_property(PASSED_OUT_PROP));
    return 0;
  }

  if (member_array(ob, worn_objects) == -1)
  {
    notify_fail(_LANG_UNWEAR_NOT_WEARING);
    return 0;
  }

  if (!forced)
    tell_object(this_object(), _LANG_UNWEAR_START);
  return do_unwear_ob(ob, forced);
}

int do_unwear_ob(object ob, varargs int forced)
{
  if (!ob)
    return 0;

  if ((ob->set_in_use(0) == 0) || forced)
  {
    worn_objects -= ({ ob });
    armour_types[ob->query_armour_type()]--;
    // tell_object(this_object(), _LANG_UNWEAR_END);

    // new ac system, neverbot 06/03
    // ac, skill malus and what the piece gives, rebuilt without it
    recalc_worn();

    // update max dex bon
    if (ob->query_max_dex_bon() >= 0)
      this_object()->recalc_max_dex_bon();

    if (ob->query_pieces())
    {
      string main_piece;
      object main_object;

      main_piece = ob->query_main_piece();
      main_object = nil;

      // look for the main piece
      if (base_name(ob) == main_piece)
        main_object = ob; // the piece we are unwearing is the main piece
      else
      {
        // the main piece is another one
        // look through the wear
        int i;
        for (i = 0; i < sizeof(worn_objects); i++)
        {
          // tell_object(find_living("neverbot"), "-- looking for main: " + file_name(worn_objects[i]) + "\n");
          if (base_name(worn_objects[i]) == main_piece)
          {
            main_object = worn_objects[i];
            break;
          }
        }
      }

      // if the main piece exists and we are wearing it
      // (and only if we are wearing the full set)
      if (main_object && sizeof(main_object->query_piece_object_list()))
      {
        // tell_object(find_living("neverbot"), "-- main is: " + file_name(main_object) + "\n");
        main_object->set_piece_object_list(({ }));
        tell_object(this_object(), _LANG_UNWEAR_FULL_SET);
        main_object->complete_set_off(this_object());
      }
    }
  }
  else
    tell_object(this_object(), _LANG_CANNOT_UNWEAR_MSG);

  return 1;
}

/**
 * Whether the guild of this living lets it wear a piece. A living without a
 * guild is free, and so is an NPC: its template chooses what it wears.
 * @param  ob  the piece
 */
int query_legal_wear(object ob)
{
  string guild;

  if (!this_object()->query_player())
    return 1;

  guild = this_object()->query_guild_ob();
  if (!stringp(guild))
    return 1;

  return guild->query_legal_wear(ob);
}

/**
 * Takes off every worn piece the guild does not allow, with a message for
 * each. Called when the living joins a guild.
 */
void unwear_illegal_armour()
{
  object ob;
  object * worn;
  int i;

  worn = query_worn_ob();

  for (i = 0; i < sizeof(worn); i++)
  {
    ob = worn[i];

    if (!query_legal_wear(ob))
    {
      tell_object(this_object(), _LANG_WEAR_ILLEGAL_UNWEAR);
      do_unwear_ob(ob, 1);
    }
  }
}

/**
 * Whether an object is a base object, cloned from a game's baseobs folder:
 * those may be worn in pairs, any other piece is unique.
 *
 * @param ob the object
 * @return 1 for a base object
 */
private int is_base_object(object ob)
{
  return member_array("baseobs", explode(base_name(ob), "/")) != -1;
}

int wear_ob(object ob)
{
  int a_type;
  // string *exp;
  string thisone;
  int aux, i;
  mixed local;

  /* Maybe this check is/can be another place ? */
  /* Made a query_holdable in living.c.. */
  if (this_object()->query_property(LOADING_PROP))
  {
    notify_fail(_LANG_WEAR_STILL_LOADING);
    return 0;
  }

  if (this_object()->query_timed_property_exists(PASSED_OUT_PROP))
  {
    notify_fail(this_object()->query_timed_property(PASSED_OUT_PROP));
    return 0;
  }

  // localization system adapted to CcMud, neverbot 4/03
  local = this_object()->obtain_location();

  if (local && local[2] && (local[2] != ob->query_body_type())) 
  {
    notify_fail(_LANG_WEAR_WRONG_BODY_TYPE);
    return 0;
  }

  // the guild may not allow this kind of armour
  if (!query_legal_wear(ob))
  {
    notify_fail(_LANG_WEAR_ILLEGAL_FOR_GUILD);
    return 0;
  }

  notify_fail(_LANG_WEAR_SAME_TYPE);

  thisone = base_name(ob);

  // only one copy of each object (i.e. can't wear the same magic ring in each hand),
  // except for base objects
  if (!is_base_object(ob))
  {
    for (i = 0; i < sizeof(worn_objects); i++)
    {
      if (thisone == base_name(worn_objects[i]))
        return 0;
    }
  }

  // max 4 amulet/necklace (type 5)
  // max 2 rings, so in case they are magic, only one type of magic per hand (type 7)
  // max two pendants (type 12)
  // max 4 tied objects (bagpack, quiver, etc) (type 13)
  a_type = (int)ob->query_armour_type();
  aux = 1;
  switch(a_type)
  {
    case 5:  if (armour_types[a_type] >= 4) aux = 0; break;
    case 7:  if (armour_types[a_type] >= 2) aux = 0; break;
    case 12: if (armour_types[a_type] >= 2) aux = 0; break;
    case 13: if (armour_types[a_type] >= 4) aux = 0; break;
    default: if (armour_types[a_type])      aux = 0; break;
  }

  if (!aux)
    return 0;

  if (!(aux = ob->query_size()))
  {
    notify_fail(_LANG_WEAR_NO_SIZE);
    return 0;
  }

  if (ob->set_in_use(1))
  {
    worn_objects += ({ ob });
    armour_types[a_type]++;
    // aux = aux / 5;
    tell_object(this_object(), _LANG_WEAR_START);

    // new ac system, neverbot 06/03
    // ac, skill malus and what the piece gives, rebuilt with it
    recalc_worn();

    // update max dex bonus
    if (max_dex_bon < 0)
      max_dex_bon = ob->query_max_dex_bon();
    else
      if ((ob->query_max_dex_bon() != -1) && (ob->query_max_dex_bon() < max_dex_bon))
        max_dex_bon = ob->query_max_dex_bon();

    // sets of items, neverbot
    // TO DO
    // this code is not optimal, it traverses two (short) lists and can be improved
    if (ob->query_pieces())
    {
      object main;
      object * set;
      string * pieces;
      string * wearing;
      int found;
      int position, central_piece;

      main = nil;
      set = ({ });
      pieces = ({ });
      wearing = ({ });
      found = 0;

      if (ob->query_main_piece() && (main = load_object(ob->query_main_piece())) )
      {
        // store the file names of worn items
        for (i = 0; i < sizeof(worn_objects); i++)
        {
          wearing += ({ base_name(worn_objects[i]) });
          // tell_object(find_living("neverbot"), "-- wearing: " + base_name(worn_objects[i]) + "\n");
        }

        pieces = main->query_piece_list();

        for (i = 0; i < sizeof(pieces); i++)
        {
          // tell_object(find_living("neverbot"), "-- comparing: " + pieces[i] + "\n");

          if ((position = member_array(pieces[i], wearing)) != -1)
          {
            // how many pieces of the set we are wearing
            found += 1;
            // tell_object(find_living("neverbot"), "-- add to the set: " + file_name(worn_objects[position]) + "\n");

            // store real objects (not file names) of the set
            set += ({ worn_objects[position] });

            // index of the main piece if the set
            if (worn_objects[position]->is_main_piece())
              central_piece = sizeof(set) - 1;
          }
          else
            // not present, stop searching
            break;
        }

        if ( (found > 0) && (found == sizeof(pieces)) )
        {
          set[central_piece]->set_piece_object_list(set);
          tell_object(this_object(), _LANG_WEAR_FULL_SET);
          set[central_piece]->complete_set_on(this_object());
        }
      }
    }

    // only for players
    if (this_object()->query_player())
      // not in the first minute of the connection (usually they equip)
      if (time() - this_object()->query_last_log_on() > 60)
        if (this_object()->query_time_remaining(PASSED_OUT_PROP) < aux/6)
            this_object()->add_timed_property(PASSED_OUT_PROP, _LANG_WEAR_PASSED_OUT_MSG, aux/6);

    return 1;
  }

  notify_fail(_LANG_CANNOT_WEAR_MSG);
  return 0;
} /* wear_ob */

int do_wear(string woo)
{
  object *boo;
  int i, has;
  int size;

  if (this_object()->query_dead())
  {
    notify_fail(_LANG_CANNOT_DO_WHEN_DEAD);
    return 0;
  }

  if (!strlen(woo))
  {
    notify_fail(_LANG_WEAR_WHAT);
    return 0;
  }

  has = FALSE;
  boo = find_match(woo, this_object());

  if (sizeof(boo) >= 1)
    has = TRUE;

  if (!sizeof(boo))
  {
    notify_fail(_LANG_WEAR_NOT_IN_INV);
    return 0;
  }

  // Somewhat nasty but does the trick... -Aragorn
  /* what does this do ? Baldy..
   * It gives me an error message here, but not in hold.c */
  boo -= (mixed *)this_object()->query_worn_ob();

  if (sizeof(boo))
  {
    if (!boo[0]->query_wearable())
    {
      notify_fail(_LANG_WEAR_NOT_WEARABLE);
      return 0;
    }

    if (boo[0]->query_in_use())
    {
      notify_fail(_LANG_WEAR_ALREADY_WEARING);
      return 0;
    }

    if (size = boo[0]->query_size() == 0)
    {
      notify_fail(_LANG_WEAR_NO_SIZE);
      return 0;
    }

    size = size / 2;
    if (size < 1)
      size = 1;

    return wear_ob(boo[0]);
  }

  if (has)
  {
    notify_fail(_LANG_WEAR_ALREADY_WEARING);
    return 0;
  }

  return 1;
}

int do_unwear(string woo)
{
  object *boo;
  int i;

  if (this_object()->query_dead())
  {
    notify_fail(_LANG_CANNOT_DO_WHEN_DEAD);
    return 0;
  }
  
  if (!strlen(woo))
  {
    notify_fail(_LANG_UNWEAR_WHAT);
    return 0;
  }

  boo = find_match(woo, this_object());

  // As nasty as it gets but I'm just trying to get it to work
  // right now. Speedups later.
  // -Aragorn
  boo -= (all_inventory(this_object())-(mixed*)this_object()->query_worn_ob());

  if (!sizeof(boo))
  {
    notify_fail(_LANG_UNWEAR_NOT_WEARING);
    return 0;
  }

   // At the moment you can only unwear one thing at the time. -Aragorn
   return unwear_ob(boo[0]);
}

mixed * stats()
{
  return ({
      ({"Worn Objects (nosave)", worn_objects, }),
      ({"Armour Types (nosave)", armour_types, }),
      ({"Worn Ac (nosave)", worn_ac, }),
      ({"Max Dex Bon (nosave)", max_dex_bon, }),
      ({"Skill Malus (nosave)", skill_malus, }),
        });
}
