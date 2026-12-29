// Disarm traps — active skill. Disarms a trap the caster detected here
// (see detect-traps): it is harmless until the location unloads. Failing sets
// it off on the caster.

#include <living/effects.h>
#include <living/skills.h>
#include <room/location.h>
#include <language.h>

inherit BASE_EFFECT;

void setup()
{
  set_common_effect(1);

  // the learning key is the English id SKILL_DISARM_TRAPS (= this filename)
  set_effect_name(_LANG_SKILL_DISARM_TRAPS_NAME);
  set_aliases(_LANG_SKILL_DISARM_TRAPS_ALIASES);

  set_gp_cost(2);
  set_target_type(TARGET_TYPE_NONE);
  set_range(0);

  add_category(SKILL_TYPE_STEALTH, 1);

  allow_in_combat = 0;
  allow_while_hidden = 0;
  allow_on_dead = 0;
  allow_while_dead = 0;
  set_lockout_time(0);

  set_help_desc(_LANG_SKILL_DISARM_TRAPS_HELP);

  set_start_phrases("", "");
  set_fast_casting(1);

  set_rounds(({ "do_disarm" }));
}

/**
 * The trap of the place that the caster detected and that is still armed.
 */
private object query_known_trap(object caster)
{
  object trap;

  if (!environment(caster))
    return nil;

  trap = environment(caster)->query_component_by_type(LOCATION_COMPONENT_TRAP);
  if (!trap || trap->query_disarmed() || !trap->query_detected(caster))
    return nil;

  return trap;
}

// Why the skill cannot start: there is no trap the caster knows of
mixed extra_checks(string str, object caster)
{
  if (!query_known_trap(caster))
    return _LANG_SKILL_DISARM_TRAPS_NONE;

  return 0;
}

int do_disarm(object caster, mixed target, mixed out_range, int time, int quiet)
{
  object trap;
  int roll;

  trap = query_known_trap(caster);
  if (!trap)
  {
    tell_object(caster, _LANG_SKILL_DISARM_TRAPS_NONE);
    return 0;
  }

  tell_object(caster, _LANG_SKILL_DISARM_TRAPS_START);

  roll = trap->query_skill_roll(caster, SKILL_DISARM_TRAPS);

  if (roll >= trap->query_difficulty_value())
  {
    trap->disarm();
    tell_object(caster, _LANG_SKILL_DISARM_TRAPS_SUCCESS);
    return 1;
  }

  tell_object(caster, _LANG_SKILL_DISARM_TRAPS_FAIL);
  trap->fire(caster);
  return 1;
}
