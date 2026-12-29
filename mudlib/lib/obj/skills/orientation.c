// Orientation — passive skill. Measures the character's ability to find their
// way; queried by the movement / maze systems, it has no active command.

#include <living/effects.h>
#include <living/skills.h>
#include <language.h>

inherit BASE_EFFECT;

void setup()
{
  set_common_effect(1);

  // Display name + accent-less aliases (both translated per language)
  set_effect_name(_LANG_SKILL_ORIENTATION_NAME);
  set_aliases(_LANG_SKILL_ORIENTATION_ALIASES);

  is_passive = 1;

  add_category(SKILL_TYPE_MOVEMENT, 1);
  set_help_desc(_LANG_SKILL_ORIENTATION_HELP);
}
