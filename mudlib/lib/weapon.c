/*
 * Weapon.c, reviewed for CcMud, neverbot 6/03
 *
 * old weapon_logic.c added
 * weapon difficulty, max dex bon, weapon family for masteries 
 *   neverbot 6/03
 *
 * armed styles auto-learning
 *   neverbot 08/05
 * 
 * reviewed for Hexagon
 * part of the old weapon_table.c added here
 *   neverbot 03/23  
 */

inherit item "/lib/item.c";

#include <basic/move.h>
#include <living/combat.h>
#include <basic/condition.h>
#include <item/item.h>
#include <translations/weapon.h>
#include <translations/combat.h>
#include <item/material.h>
#include <language.h>

int enchant;

// whether the last attack worked out was a critical hit, for its message
static int critical_hit;

static int basic_cost, // cost of a basic weapon of this type
  ench_basic_cost,     // cost of a basic weapon of this type with enchant

  attack_type,         // attack type, 1 slashing, 2 blunt, 3 piercing
  difficulty,          // difficulty of handling
  max_dex_bon,         // max dex bonus if using this weapon
  multiplier,          // multiplier to damage if we do a critical hit
  num_of_attacks,      // number of attacks (usually one, only two in exotic
                       //   weapons like double swords, etc)
  hands_needed;

// made of: a number from the weapon table or a material id (item/material.h);
// the table gives the default and set_material in setup() overrides it
static mixed material;

static string weapon_name,   // weapon name
              weapon_family; // weapon family (to check masteries)

static object attacker, defender;
mapping attacks;
// elemental damage that only lands when a physical attack hits, by id
mapping extra_damage;
// what a spell put on the weapon, by id: ({ who cast it, their level, data }),
// see add_magic_mark
mapping magic_marks;


void create() 
{
  hands_needed = 1;
  enchant = 0;
  attacks = ([]);
  extra_damage = ([]);
  magic_marks = ([]);
  item::create();
  set_holdable(1);
  // the look of a weapon that holds some magic
  add_extra_look(this_object());
} 

// prototypes
string query_attack_type_name(int num);
void add_attack(string name, int type, int num_dice, int type_dice, int bonus);

// functions
int query_weapon() { return 1; } 
string query_weapon_name() { return weapon_name; }
string query_weapon_family() { return weapon_family; }
string query_base_weapon() { return weapon_name; }
void set_weapon_type(int n) { attack_type = n; }
int query_weapon_type() { return attack_type; }
int query_attack_type() { return attack_type; }
mixed query_material() { return material; }
void set_material(mixed value) { material = value; }
string query_material_name()
{
  return table("materials")->query_material_name(table("materials")->query_material_id(material));
}
int query_enchant() { return enchant; }
int query_difficulty() { return difficulty; }
int query_max_dex_bon() { return max_dex_bon; }
int query_multiplier() { return multiplier; }
int query_num_of_attacks() { return num_of_attacks; }

int query_hands_needed() { return hands_needed; }

// added for ranged weapons, neverbot 12/2006
// in any other weapon it should not be needed, it would take this data
// directly from the weapon table
void set_hands_needed(int h) { hands_needed = h; }
// void set_twohanded(int flag) { twohanded = flag; }
// int query_twohanded() { return twohanded; }

void set_value(int i);

void set_base_weapon(string lookup)
{
  mixed *data;
  
  data = table("weapons")->lookup_weapon_data(lookup);
  weapon_name = lookup;
  basic_cost = data[0];
  ench_basic_cost = data[1];
  set_weight(data[2]);
  set_size(data[3]);
  attack_type = data[4];
  material = data[8]; 
  difficulty = data[9];
  max_dex_bon = data[10];
  multiplier = data[11];
  weapon_family = data[12];
  hands_needed = data[13];
  num_of_attacks = data[14];

  add_attack(BASIC_ATTACK_NAME, attack_type, data[5], data[6], data[7]);

  set_value(basic_cost);
}

void set_value(int i)
{
  if (enchant <= 0)
    ::set_value(basic_cost + (MAX_COND - cond) * COST_MULTIPLIER_TO_FIX_WEAPON);
  else
    ::set_value(ench_basic_cost * enchant + (MAX_COND - cond) * COST_MULTIPLIER_TO_FIX_WEAPON);
}

void set_enchant(int i)
{
  if (i > 6)
    i = 6;
  if (i < -3)
    i = -3;
  // damage because of enchant is already added in weapon_attack
  // roll_add += (i - enchant);
  enchant = i;
} 

void dest_me()
{
  enchant = 0;
  ::dest_me();
}

/**
 * The damage type id of an attack type (DAMAGE_*): slashing for one it does
 * not know.
 */
string query_attack_type_id(int type)
{
  switch (type)
  {
    case SLASHING:
      return DAMAGE_SLASHING;
    case BLUNT:
      return DAMAGE_BLUNT;
    case PIERCING:
      return DAMAGE_PIERCING;
    default:
      // elemental types are named after their element
      if (type >= sizeof(AC_TYPES) && (type - sizeof(AC_TYPES)) < sizeof(DAMAGE_ELEMENTAL_TYPES))
        return DAMAGE_ELEMENTAL_TYPES[type - sizeof(AC_TYPES)];
      return DAMAGE_SLASHING;
  }
}

/**
 * The name of the damage type of an attack type, as a player reads it.
 */
string query_attack_type_name(int type)
{
  return table("damage-types")->query_damage_type_name(query_attack_type_id(type));
}

mixed * stats()
{
  return item::stats() + ({ 
              ({ "Enchant", enchant, }),
              ({ "Hands Needed (nosave)", hands_needed, }),
              ({ "Basic Cost (nosave)", basic_cost, }),
              ({ "Ench Basic Cost (nosave)", ench_basic_cost, }),
              ({ "Max Dex Bon (nosave)", max_dex_bon, }),
              ({ "Difficulty (nosave)", difficulty, }),
              ({ "Material (nosave)", material, }),
              ({ "Weapon Name (nosave)", weapon_name, }),
              ({ "Weapon Family (nosave)", weapon_family, }),
              ({ "Attack Type (nosave)", attack_type, }),
              ({ "Attacks", attacks, }),
              ({ "Extra Damage", extra_damage, }),
              ({ "Magic Marks", magic_marks, }),
          }); 
} 

mapping query_auto_load_attributes() 
{
  mapping ret;

  ret = item::query_auto_load_attributes() + ([ "attacks" : attacks, ]);

  if (enchant != 0)
    ret["enchant"] = enchant;
  if (map_sizeof(extra_damage))
    ret["extra damage"] = extra_damage;
  if (map_sizeof(magic_marks))
    ret["magic marks"] = magic_marks;

  return ret;
}

void init_auto_load_attributes(mapping args) 
{
  if (!undefinedp(args["enchant"]))
    enchant = args["enchant"];
  if (!undefinedp(args["attacks"]))
    attacks = args["attacks"];
  if (!undefinedp(args["extra damage"]))
    extra_damage = args["extra damage"];
  if (!undefinedp(args["magic marks"]))
    magic_marks = args["magic marks"];

  item::init_auto_load_attributes(args);
}

// *************************************************
//   old weapon_logic.c
// *************************************************

mapping remove_attack(string name)
{
  extra_damage = m_delete(extra_damage, name);
  return attacks = m_delete(attacks, name);
}
mapping query_attacks() { return attacks; }

void add_attack(string name,   // to index
                int type,      // piercing, blunt, slashing
                int num_dice,  // num of dice
                int type_dice, // num of faces of the dice
                int bonus)     // bonus to add
                               // format: 2D6+6
{
  attacks[name] = ({ type, num_dice, type_dice, bonus });
}       

// The extra damage of one attack goes with it.
mapping remove_extra_damage(string attack)
{
  return extra_damage = m_delete(extra_damage, attack);
}
mapping query_extra_damage() { return extra_damage; }

/**
 * Whether the extra damage of this weapon lands on a target. A weapon that
 * only adds it against some targets (by alignment, race...) redefines it.
 * @param target the living being the attack hit
 */
int has_extra_damage_against(object target) { return 1; }

// Extra damage is elemental damage added to every hit of one physical attack of
// this weapon, the one named (BASIC_ATTACK_NAME for the attack the weapon comes
// with, or any added with add_attack). It does not roll to hit by itself, unlike
// an elemental attack added with add_attack. An attack may carry several.
// Format: 2D6+6, with an element type (see translations/combat.h).
// Each one prints a line after the hit, by element. A weapon may give its own
// messages instead: ({ for the attacker, for the defender, for the room }), with the
// tokens $weapon$ (the weapon, already with its owner), $attacker$ and $defender$.
// A last optional text is what detect magic reads about this extra damage (without
// it, the line of the element and the dice).
void add_extra_damage(string attack,   // name of the attack it goes with
                      int type,        // elemental type
                      int num_dice,    // num of dice
                      int type_dice,   // num of faces of the dice
                      int bonus,       // bonus to add
                      varargs mixed * messages, // optional own messages
                      string description)       // optional text for detect magic
{
  // physical types have no extra damage, use add_attack for them
  if (type < sizeof(AC_TYPES) || (type - sizeof(AC_TYPES)) >= sizeof(DAMAGE_ELEMENTAL_TYPES))
    return;

  if (!extra_damage[attack])
    extra_damage[attack] = ({ });
  // entries saved before the messages existed have four elements
  extra_damage[attack] += ({ ({ type, num_dice, type_dice, bonus, messages, description }) });
}

/**
 * Whether the weapon holds any magic: extra damage, an enchant (or a curse,
 * which is a negative one) or something a spell put on it.
 */
int has_magic()
{
  return map_sizeof(extra_damage) || enchant != 0 || map_sizeof(magic_marks);
}

/**
 * What a spell put on the weapon, to be told apart and undone later (see
 * dispel_magic). The kinds are the spells'; a second mark of the same id
 * replaces the first.
 *
 * @param  id     what it is, e.g. "curse"
 * @param  who    the name of who cast it
 * @param  level  the level of who cast it, what a dispel has to beat
 * @param  data   optional: "enchant" (points a dispel gives back to the
 *                enchant), "attack" (the attack whose extra damage a dispel
 *                removes), "property" (a property a dispel removes) and "text"
 *                (what detect magic reads)
 */
void add_magic_mark(string id, string who, int level, varargs mapping data)
{
  magic_marks[id] = ({ who, level, data ? data : ([ ]) });
}

mapping query_magic_marks() { return magic_marks; }

/**
 * Called after a dispel undid a mark, for a weapon that has to change more
 * than the generic data says.
 */
void magic_dispelled(string id, mixed * mark) { }

/**
 * A dispel magic cast on the weapon: undoes every mark put by a caster of a
 * lower level than the one who dispels, and nothing else.
 *
 * @param  level  the level of who dispels, in the same scale as the marks
 * @return the ids of the marks undone
 */
string * dispel_magic(int level)
{
  string * ids, * removed;
  mixed * mark;
  mapping data;
  int i;

  ids = map_indices(magic_marks);
  removed = ({ });

  for (i = 0; i < sizeof(ids); i++)
  {
    mark = magic_marks[ids[i]];
    if (mark[1] >= level)
      continue;

    data = mark[2];
    if (data["enchant"])
      set_enchant(enchant + data["enchant"]);
    if (data["attack"])
      remove_extra_damage(data["attack"]);
    if (data["property"])
      remove_property(data["property"]);

    magic_marks = m_delete(magic_marks, ids[i]);
    removed += ({ ids[i] });
    magic_dispelled(ids[i], mark);
  }

  return removed;
}

/**
 * What detect magic reads in the weapon, one exact sentence for each thing.
 */
string * query_magic_descriptions()
{
  return handler("weapons")->query_magic_descriptions(this_object());
}

/**
 * Anybody looking at a weapon with magic notices something, but not what.
 */
string extra_look()
{
  return has_magic() ? _LANG_WEAPON_SPECIAL_LOOK : "";
}

// workout_attack taken from unarmed_combat to make them similar, neverbot 6/03
mixed * workout_attack(int type, int rolls, int dice, int roll_add)
{
  string happen;
  int result, attackerwc, defenderac, damage_done;
  
  // just in case, neverbot 4/03
  if (!defender || !attacker)
     return ({ MISS, 0 });

  damage_done = 0;
  critical_hit = 0;

  // luck factor
  if (roll(1, 200) < 10)
  {
    // fumble message added
    tell_object(this_object(), _LANG_WEAPON_FUMBLE_MSG);
    return ({ FUMBLE, 0 });
  }

  attackerwc = (int)attacker->query_total_wc();

  // check defender AC to know it we hit or not
  // important to check the type of protection against this type of weapon
  defenderac = defender->query_total_ac(type) + defender->query_skill_malus();
  
  // idea taken from the localization system by Iolo@Rl, the more attackers you
  // have, the more hits you will receive
  //   1 or 2 attackers, same AC
  //   3 or 4 attackers, half AC
  //   5 or 6 attackers, one third of the ac ...  

  // if ( sizeof(defender->query_attacker_list()) > 2)
  //   defenderac = (defenderac / (sizeof(defender->query_attacker_list()) / 2));

  // changed by neverbot, 10/2009. It does not depend of the number of attackers, but the difference
  // between your attackers and your oponent's. This way we avoid modifiying the AC in big battles 
  // like 6 vs 6
  {
    int atts_diff;
    atts_diff = sizeof(defender->query_attacker_list()) - sizeof(attacker->query_attacker_list());
  	// if there are two more people in one group
    if (atts_diff >= 2)
    	defenderac = (defenderac / ((atts_diff + 2) / 2));	
  }

  // attacker ability plus some luck (1d10), minus deffender ac.
  result = ((attackerwc + roll(1, 10)) - defenderac);

  if (result >= 1)
  {
    happen = HIT;
    damage_done = (int)roll(rolls, dice) + roll_add + 
                  this_object()->query_enchant() +
                  (int)attacker->query_damage_bonus() + 
                  (int)attacker->query_stat_bonus_to_str();

    if (damage_done <= 0)
      damage_done = 1;

    // luck factor
    if (roll(1, 200) < 10) 
    {
      // critical hit message added
      tell_object(this_object(), _LANG_WEAPON_CRITICAL_MSG);
      damage_done *= multiplier;
      critical_hit = 1;
    }

    // masteries auto-learning system, neverbot 08/05, modified 09/2012

    // ignore ranged weapons (you can hit with them in melee combat, but that should
    // not improve your "bow" mastery)
    if (!this_object()->query_ranged_weapon())
      attacker->adjust_num_armed_hits(1, this_object()->query_weapon_family());
  }
  else
  {
    // calculate if the miss was because of the defender dodging or because the attacker
    // fails (the result is irrelevant except in "narrative", we will change the messages
    // shown)
    result = ((attacker->query_level() + 
               attacker->query_dex() + 
               attacker->query_skill_malus()) + 
               roll(1,10)) -
             ((defender->query_level() + 
               defender->query_dex() + 
               defender->query_skill_malus()) + 
               roll(1,10));
  
    if (result < 0)
    {
      happen = DODGE;
      damage_done = 0;
    }
    else
    {
      happen = MISS;
      damage_done = 0;
    }
  }

  return ({ happen, damage_done });
} /* workout_attack */

// similar to the localization sytem Iolo used in Rl
// returns ({ damage, location name, worn piece covering it or nil })
mixed * recalc_damage(int i)
{
  int hps;
  mixed local;

  hps = 0;
  local = defender->pick_hit_location();

  // apply the modifications for the localization
  // (depending of the place, we'll do more or less damage with the same hit)
  hps = (int)((float)i * local[0]);

  return ({ hps, local[1], local[2] });
}

int weapon_attack(object def, object att)
{
  mixed *att_val;
  mixed damage, extra_hits;
  int absorbed_damage, extra_absorbed, extra_total;
  mixed * extras;
  object * obs;
  object where;
  int i, k, m, ret;
  string * attack_names;

  attack_names = keys(attacks);
  attacker = att;
  defender = def;
  att_val = ({ });
  ret = 0;
  where = nil;
  
  // loop added, neverbot 6/03
  // with exotic weapons we do double number of attacks (two handed sword, etc)
  // WARNING!!: if we add a second attack to the table, it will happen twice too
  for (k = 0; k < num_of_attacks; k++)
  for (i = 0; i < sizeof(attack_names); i++)
  {  
    att_val = workout_attack(attacks[attack_names[i]][0],
                             attacks[attack_names[i]][1],
                             attacks[attack_names[i]][2],
                             attacks[attack_names[i]][3]);
  
    if (att_val[0] == HIT) 
    {
      damage = recalc_damage(att_val[1]);
      absorbed_damage = 0;
      extra_absorbed = 0;
      extra_total = 0;
      where = nil;

      // The extra damage adds its elemental damage to this hit, each rolled once per
      // hit and are not multiplied by the critical hit or the localization,
      // only the physical damage is.
      extra_hits = ({ });
      if (attacks[attack_names[i]][0] < sizeof(AC_TYPES) &&
          extra_damage[attack_names[i]] &&
          has_extra_damage_against(defender))
      {
        extras = extra_damage[attack_names[i]];
        for (m = 0; m < sizeof(extras); m++)
        {
          extra_hits += ({ ({ extras[m][0],
                              roll(extras[m][1], extras[m][2]) + extras[m][3],
                              (sizeof(extras[m]) > 4) ? extras[m][4] : nil }) });
          if (extra_hits[m][1] < 0)
            extra_hits[m][1] = 0;
          extra_total += extra_hits[m][1];
        }
      }

      // look for the protection item to ruin it
      if (damage[2] != nil)
      {
        // if we found the armour protecting the localization, ruin both objects 
        // if we did not found the armour, do not ruin the weapon
        where = damage[2];

        // calculate damage percentage absorbed by the armour
        // (elemental attacks use the elemental rule of the armour)
        absorbed_damage = defender->absorb_hit(where, attacks[attack_names[i]][0],
                                               damage[0]);

        // the extra_damage of a physical hit are absorbed by the same piece
        for (m = 0; m < sizeof(extra_hits); m++)
          extra_absorbed += defender->absorb_hit(where, extra_hits[m][0],
                                                 extra_hits[m][1]);

        // if the armour did not absorbed anything (equiment without ac)
        // we make full damage AND ruin the armour
        where->hit_item((absorbed_damage > 0) ? absorbed_damage : 1);
        this_object()->hit_item(1);
      }

      // tell_object(find_living("neverbot"), "@@ "+attacker->query_cap_name()+": "+
      //                                         absorbed_damage+"/"+damage[0]+"\n");
      // apply final damage
      // the extra_damage do their (possibly absorbed) damage on top of the hit,
      // in a single adjustment so the defender dies only once
      defender->adjust_hp(-((damage[0] - absorbed_damage) +
                            (extra_total - extra_absorbed)), attacker);

      handler("weapons")->write_message(damage[0], attacks[attack_names[i]][0],
                     damage[1], attacker, defender, where, critical_hit);
      // one line for each extra damage, after the hit message
      for (m = 0; m < sizeof(extra_hits); m++)
        if (extra_hits[m][1] > 0)
          handler("weapons")->write_extra_damage_message(extra_hits[m][0], attacker,
                                                      defender, this_object(),
                                                      extra_hits[m][2]);

      ret += damage[0] + extra_total - extra_absorbed;
    }
    else 
    {
      if (att_val[0] == DODGE)
      {
        tell_object(attacker, defender->query_cap_name() + _LANG_WEAPON_DODGE_MSG_ATTACKER);
        tell_object(defender, attacker->query_cap_name() + _LANG_WEAPON_DODGE_MSG_DEFENDER);
        tell_room(environment(attacker), attacker->query_cap_name() + 
                  _LANG_WEAPON_DODGE_MSG_ROOM + defender->query_cap_name() + 
                  _LANG_WEAPON_DODGE_MSG_ROOM_END, ({attacker, defender}));
        continue;
      }

      // fumble
      if (att_val[0] == FUMBLE)
      {
        tell_object(attacker, _LANG_WEAPON_FUMBLE_MSG_ATTACKER + defender->query_cap_name() + ".\n");
        tell_object(defender, attacker->query_cap_name() + _LANG_WEAPON_FUMBLE_MSG_DEFENDER);
        tell_room(environment(attacker), attacker->query_cap_name() + 
                  _LANG_WEAPON_FUMBLE_MSG_ROOM + defender->query_cap_name() + 
                  ".\n", ({attacker, defender}));
        continue;
      }

      // up to this point att_val[0] should be MISS
      // to show more "flavour": if the defender has weapons or shields, show a message
      // like they parry the attack

      obs = defender->query_held_ob();
      obs -= ({ nil });

      // defender parries
      if (sizeof(obs) && (random(3) == 0))
      {
        // take a random item
        where = obs[random(sizeof(obs))];
        tell_object(attacker, defender->query_cap_name() + _LANG_WEAPON_PARRY_MSG_ATTACKER +
                    where->query_name() + ".\n");
        tell_object(defender, attacker->query_cap_name() + _LANG_WEAPON_PARRY_MSG_DEFENDER +
                    where->query_name() + ".\n");
        tell_room(environment(attacker), attacker->query_cap_name() + 
                    _LANG_WEAPON_PARRY_MSG_ROOM + defender->query_cap_name() + 
                    _LANG_WEAPON_PARRY_MSG_ROOM_END + where->query_name() + ".\n", 
                    ({attacker, defender}));
                    
        // ruin both items
        where->hit_item(1);
        this_object()->hit_item(1);
      }
      else // attacker fails
      {
        tell_object(attacker, _LANG_WEAPON_NO_HIT + defender->query_cap_name() + ".\n");
        tell_object(defender, attacker->query_cap_name() + _LANG_WEAPON_NOT_HIT + "\n");
        tell_room(environment(attacker), attacker->query_cap_name() + 
                  _LANG_WEAPON_NO_HIT_ROOM + defender->query_cap_name() + 
                  ".\n", ({attacker, defender}));
      }
    }
  }

  return ret;
} /* weapon_attack */
