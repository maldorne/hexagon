// Meditate: active skill, 'meditate'. It sinks the character into a
// trance (see /lib/obj/traits/trance.c) that recovers gp; used again, it ends
// it. Not fighting, riding or hidden.
//
// A levelled skill (1 or 2): the level is how well the character meditates,
// and the guild or job that allows the skill may cap it (a related skill with
// a maximum level, see add_guild_related_skill): the level used is the learned
// one, up to that cap. Nothing grants it; a quest teaches it.

#include <living/effects.h>
#include <living/skills.h>
#include <living/traits.h>
#include <language.h>

inherit BASE_EFFECT;

void setup()
{
  set_effect_name(_LANG_SKILL_MEDITATE_NAME);
  set_aliases(_LANG_SKILL_MEDITATE_ALIASES);

  set_gp_cost(0);
  set_lockout_time(1);

  set_target_type(TARGET_TYPE_PASS);
  set_effect_intent(EFFECT_INTENT_HELP);
  set_range(0);

  add_category(SKILL_TYPE_BASIC, 1);

  allow_while_mounted = 0;
  allow_while_hidden = 0;
  allow_in_combat = 0;

  set_help_desc(_LANG_SKILL_MEDITATE_HELP);

  set_start_phrases("", "");
  set_fast_casting(1);
  set_rounds(({ "do_meditate" }));
}

/**
 * The cap on the level that one guild or job sets for this skill.
 *
 * @return -1 when it does not allow the skill, 0 when it allows it with no
 *         cap, else the highest level
 */
private int cap_of(string path)
{
  object social;

  if (!path)
    return -1;

  social = nil;
  catch(social = load_object(path));
  if (!social || !social->query_allows(query_effect_key()))
    return -1;

  return (int)social->query_ability_skill_cap(query_effect_key());
}

/**
 * How well the character meditates: the level learned, up to the highest cap
 * of the guild and the jobs ever joined that allow the skill (a source that
 * sets no cap sets no limit).
 */
int query_meditate_level(object caster)
{
  int level, cap, job_cap, i;
  string * jobs;

  level = caster->query_skill_level(SKILL_MEDITATE);
  cap = cap_of(caster->query_guild_ob());
  jobs = map_indices(caster->query_jobs_joined());

  for (i = 0; i < sizeof(jobs); i++)
  {
    job_cap = cap_of(jobs[i]);
    if (job_cap == 0 || (cap != 0 && job_cap > cap))
      cap = job_cap;
  }

  // an uncapped source lets the whole level through
  if (cap == 0)
    return level;

  if (cap > 0 && level > cap)
    level = cap;

  return level;
}

/**
 * The trance can always be left; it can only start from a calm state, which
 * the base already asks (no fight, mount or hiding).
 */
int do_meditate(object caster, mixed target, mixed out_range, int time, int quiet)
{
  if (caster->query_trait_flag(TRAIT_TRANCE))
  {
    caster->remove_trait(TRAIT_TRANCE);
    return 1;
  }

  caster->add_trait(TRAIT_TRANCE, ([ "level" : query_meditate_level(caster) ]));
  return 1;
}
