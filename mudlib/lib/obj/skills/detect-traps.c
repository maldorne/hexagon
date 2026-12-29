// Detect traps — active skill. Looks over the place for a hidden trap
// (/lib/location/components/trap.c). Whoever finds it learns what it is and
// where, and the trap will not spring on them while the location stays
// loaded. Failing by a wide margin may set it off.

#include <living/effects.h>
#include <living/skills.h>
#include <room/location.h>
#include <language.h>

inherit BASE_EFFECT;

void setup()
{
  set_common_effect(1);

  // the learning key is the English id SKILL_DETECT_TRAPS (= this filename)
  set_effect_name(_LANG_SKILL_DETECT_TRAPS_NAME);
  set_aliases(_LANG_SKILL_DETECT_TRAPS_ALIASES);

  set_gp_cost(2);
  set_target_type(TARGET_TYPE_NONE);
  set_range(0);

  add_category(SKILL_TYPE_STEALTH, 1);

  allow_in_combat = 0;
  allow_while_hidden = 0;
  allow_on_dead = 0;
  allow_while_dead = 0;
  set_lockout_time(0);

  set_help_desc(_LANG_SKILL_DETECT_TRAPS_HELP);

  set_start_phrases("", "");
  set_fast_casting(1);

  set_rounds(({ "do_detect" }));
}

int do_detect(object caster, mixed target, mixed out_range, int time, int quiet)
{
  object place, trap;
  int roll, value;

  place = environment(caster);
  if (!place)
    return 0;

  tell_object(caster, _LANG_SKILL_DETECT_TRAPS_START);

  trap = place->query_component_by_type(LOCATION_COMPONENT_TRAP);
  if (!trap || trap->query_disarmed())
  {
    tell_object(caster, _LANG_SKILL_DETECT_TRAPS_NONE);
    return 1;
  }

  roll = trap->query_skill_roll(caster, SKILL_DETECT_TRAPS);
  value = trap->query_difficulty_value();

  if (roll >= value)
  {
    trap->add_detected(caster);
    tell_object(caster, _LANG_SKILL_DETECT_TRAPS_FOUND +
                trap->query_description() + ".\n");
    return 1;
  }

  // missing it by a wide margin may set it off, at once
  if (roll < value / 2 && !random(3))
  {
    tell_object(caster, _LANG_SKILL_DETECT_TRAPS_SPRUNG);
    trap->fire(caster);
    return 1;
  }

  tell_object(caster, _LANG_SKILL_DETECT_TRAPS_NONE);
  return 1;
}
