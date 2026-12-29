// Backstab — active skill. A stab in the back with a piercing weapon:
//
//   backstab <someone>
//
// The target must be in the same place, not fighting the thief, and the thief
// not fighting anybody. The target may sense it coming (the roll below); when it
// does not, the weapon's damage plus level, dexterity and practice lands at once.
// Either way the fight begins and the thief is no longer hidden.
//
// The roll: the target's best of intelligence and wisdom plus level, as a
// random number, against the thief's level plus dexterity. A thief who is not
// hidden adds a great malus to the target's side, so the skill is meant to be
// used from hiding; a target hit by a stab a moment ago is harder to catch, and
// one that senses life always notices.
//
// Every living needs a wielded piercing weapon, a monster too. A monster that
// knows the skill stabs in a fight (its own combat picks it like any other
// skill) and from hiding (the on_arrival entries of /lib/npc/components/
// hidden.c); in a fight there is nothing left to sneak, so a stab struck while
// the thief and the target already fight lands with no roll.
//
// Ported to Hexagon, neverbot, 12/2026, from the thieves' backstab command of the RL muds.

#include <living/effects.h>
#include <living/skills.h>
#include <living/combat.h>
#include <living/damage-types.h>
#include <common/properties.h>
#include <language.h>

inherit BASE_EFFECT;

#define BACKSTAB_COST 10
#define BACKSTAB_LOCKOUT 7

// the target's side of the roll gains this when the thief is not hidden
#define BACKSTAB_VISIBLE_MALUS 80
// ... and this when the target was stabbed a moment ago
#define BACKSTAB_ALERT_MALUS 45
// how long a stabbed target stays on guard: heartbeat units, 5 seconds each
#define BACKSTAB_ALERT_TICKS 1

// damage: weapon roll, plus this many times the level, plus up to dexterity
// and up to level at random, plus a tenth of the practice
#define BACKSTAB_LEVEL_FACTOR 2
// what a monster that does not know the skill counts as its ability
#define BACKSTAB_DEFAULT_ABILITY 50

void setup()
{
  set_common_effect(1);

  // Display name + aliases; the learning key is SKILL_BACKSTAB.
  set_effect_name(_LANG_SKILL_BACKSTAB_NAME);
  set_aliases(_LANG_SKILL_BACKSTAB_ALIASES);

  set_gp_cost(BACKSTAB_COST);
  set_lockout_time(BACKSTAB_LOCKOUT);

  set_target_type(TARGET_TYPE_ONE);
  set_effect_intent(EFFECT_INTENT_HARM);
  set_range(0);

  add_category(SKILL_TYPE_COMBAT, 1);

  allow_on_self = 0;
  allow_while_mounted = 0;
  allow_while_pacified = 0;
  allow_while_hidden = 1;
  allow_while_moving = 0;
  // a player is refused in a fight by extra_checks; a monster stabs in one
  allow_in_combat = 1;

  set_help_desc(_LANG_SKILL_BACKSTAB_HELP);

  // the room is told nothing before the stab: a hidden thief stays unseen
  set_start_phrases(_LANG_SKILL_BACKSTAB_START, "");

  // the stab goes at once
  set_fast_casting(1);
  set_rounds(({ "do_backstab" }));
}

/**
 * The first wielded weapon that pierces.
 *
 * @param caster who stabs
 * @return the weapon, or nil when none pierces
 */
private object piercing_weapon(object caster)
{
  mixed * held;
  int i;

  held = caster->query_weapons_wielded();
  if (!pointerp(held))
    return nil;

  for (i = 0; i < sizeof(held); i++)
    if (objectp(held[i]) && held[i]->query_attack_type() == PIERCING)
      return held[i];

  return nil;
}

/**
 * Every living needs a wielded piercing weapon; a player also needs no fight,
 * while a monster stabs in one (its own combat picks the skill like any other).
 */
mixed extra_checks(string str, object caster)
{
  if (caster->query_player() && sizeof(caster->query_attacker_list()))
    return _LANG_SKILL_BACKSTAB_IN_COMBAT;
  if (!piercing_weapon(caster))
    return _LANG_SKILL_BACKSTAB_NO_WEAPON;
  return 0;
}

/**
 * A player cannot stab somebody who already fights it; a monster can.
 */
mixed post_extra_checks(object target, object caster)
{
  if (caster->query_player() &&
      member_array(caster, target->query_attacker_list()) != -1)
    return _LANG_SKILL_BACKSTAB_FIGHTING;
  return 0;
}

/**
 * The dice of the first piercing attack of a weapon, rolled.
 *
 * @param weapon the weapon, nil for none
 * @return the damage of one blow, 0 without a piercing attack
 */
private int weapon_roll(object weapon)
{
  mapping attacks;
  mixed * names, * attack;
  int i;

  if (!weapon)
    return 0;

  attacks = weapon->query_attacks();
  names = map_indices(attacks);
  for (i = 0; i < sizeof(names); i++)
  {
    attack = attacks[names[i]];
    if (attack[0] == PIERCING)
      return roll(attack[1], attack[2]) + attack[3] + weapon->query_enchant();
  }

  return 0;
}

/**
 * The damage of a landed stab.
 *
 * @param caster who stabs
 * @param weapon the piercing weapon
 * @return hit points taken off
 */
private int stab_damage(object caster, object weapon)
{
  int level, ability, damage, dex;

  level = query_casting_level(caster);
  ability = caster->query_known_skill(SKILL_BACKSTAB) ?
              caster->query_skill_ability(SKILL_BACKSTAB) :
              BACKSTAB_DEFAULT_ABILITY;

  damage = weapon_roll(weapon) + level * BACKSTAB_LEVEL_FACTOR;
  dex = caster->query_dex();
  damage += random(dex > 1 ? dex : 1) + 1;
  damage += random(level) + 1;
  damage += ability / 10;

  return damage;
}

/**
 * Whether the target senses the stab before it lands.
 *
 * @param caster who stabs
 * @param target who is stabbed
 * @param hidden whether the thief was hidden when it started
 * @return 1 when the target notices
 */
private int target_senses(object caster, object target, int hidden)
{
  int sense, wits;

  if (target->query_property(SENSE_LIFE_PROP))
    return 1;

  wits = target->query_int();
  if (target->query_wis() > wits)
    wits = target->query_wis();
  sense = wits + target->query_level();
  sense = random(sense > 1 ? sense : 1);

  if (target->query_property(BACKSTAB_ALERT_PROP))
    sense += BACKSTAB_ALERT_MALUS;
  if (!hidden)
    sense += BACKSTAB_VISIBLE_MALUS;

  return caster->query_level() + caster->query_dex() < sense;
}

/**
 * Fills the tokens of a message with the thief, the target and the weapon.
 */
private string stab_message(string template, object caster, object target,
                            object weapon)
{
  string name;

  name = weapon ? weapon->query_short() : nil;
  if (!stringp(name))
    name = _LANG_SKILL_BACKSTAB_WEAPON_FALLBACK;

  return replace_string(personalize_string(template, caster, target),
                        "$weapon$", lower_case(name));
}

/**
 * The stab. Run by a cast, or by run_now for a monster.
 *
 * @param caster who stabs
 * @param target who is stabbed (an object, or an array whose first one is)
 * @return 1 when it was done
 */
int do_backstab(object caster, mixed target, mixed out_range, int time, int quiet)
{
  object weapon, env;
  int hidden, fighting, damage;

  if (pointerp(target))
    target = sizeof(target) ? target[0] : nil;
  if (!objectp(target) || target == caster || target->query_dead())
    return 0;

  env = environment(caster);
  // the weapon may have been put away since the checks
  weapon = piercing_weapon(caster);
  if (!weapon)
    return 0;
  // only the hide shadow answers query_hidden
  hidden = caster->query_hidden() ? 1 : 0;

  // already in a fight there is nothing to sneak up on
  fighting = member_array(target, caster->query_attacker_list()) != -1 ||
             member_array(caster, target->query_attacker_list()) != -1;

  if (!fighting && target_senses(caster, target, hidden))
  {
    if (!quiet)
      tell_object(caster, stab_message(_LANG_SKILL_BACKSTAB_NOTICED_ME, caster, target, weapon));
    if (env)
      tell_room(env, stab_message(_LANG_SKILL_BACKSTAB_NOTICED_ROOM, caster, target, weapon),
        ({ caster, target }));
  }
  else
  {
    damage = stab_damage(caster, weapon);

    if (!quiet)
      tell_object(caster, stab_message(_LANG_SKILL_BACKSTAB_ME, caster, target, weapon));
    tell_object(target, stab_message(_LANG_SKILL_BACKSTAB_TARGET, caster, target, weapon));
    if (env)
      tell_room(env, stab_message(_LANG_SKILL_BACKSTAB_ROOM, caster, target, weapon),
        ({ caster, target }));

    target->add_timed_property(BACKSTAB_ALERT_PROP, 1, BACKSTAB_ALERT_TICKS);
    target->skill_damage(damage, DAMAGE_PIERCING, caster);
  }

  // the fight begins (and breaks the hiding), stab or no stab
  if (!fighting && !target->query_dead())
    caster->attack_ob(target);

  return 1;
}
