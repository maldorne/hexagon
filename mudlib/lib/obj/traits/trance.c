// Trance: the living is sunk in meditation (see the meditate skill). It hears
// nothing and recovers gp faster than it would resting, the more the better it
// meditates; hit points are not touched. It ends by itself when the gp are
// full, and early when the living is hurt, attacked, moved, speaks or casts.
// Raises the flags "trance" and "deaf". Data: "level" (the meditate level, 1
// or 2) and "beats" (heart_beats since the last gp).

#include <living/traits.h>
#include <language.h>

inherit TRAIT_BASE;

// heart_beats between two gp regained, by meditate level
#define TRANCE_BEATS_LEVEL_1 2
#define TRANCE_BEATS_LEVEL_2 1

/**
 * The state flags the checks ask for: the trance itself (query_trait_flag) and
 * the deafness it brings.
 */
mapping trait_effects(object living, mapping data)
{
  return ([ TRAIT_EFFECT_FLAGS : ({ TRAIT_TRANCE, "deaf" }) ]);
}

/**
 * The living sinks into the trance, and the place sees it.
 */
void trait_added(object living, mapping data)
{
  data["beats"] = 0;

  tell_object(living, _LANG_TRAIT_TRANCE_STARTS);

  if (environment(living))
    tell_room(environment(living), _LANG_TRAIT_TRANCE_ROOM, ({ living }));
}

/**
 * The living comes out; it is told why unless it died or the trance was
 * replaced.
 */
void trait_removed(object living, mapping data, string reason)
{
  if (reason == TRAIT_END_REPLACED || reason == TRAIT_END_DEATH ||
      living->query_dead())
    return;

  if (reason == TRAIT_END_INTERRUPTED)
  {
    tell_object(living, _LANG_TRAIT_TRANCE_BROKEN);
    return;
  }

  if (reason == TRAIT_END_EXPIRED)
    tell_object(living, _LANG_TRAIT_TRANCE_RESTED);
  else
    tell_object(living, _LANG_TRAIT_TRANCE_ENDS);

  if (environment(living))
    tell_room(environment(living), _LANG_TRAIT_TRANCE_ENDS_ROOM, ({ living }));
}

string trait_look(object living, mapping data)
{
  return _LANG_TRAIT_TRANCE_LOOK;
}

/**
 * Regains gp at the pace of the meditate level, and ends when they are full.
 */
int trait_tick(object living, mapping data)
{
  int every;

  if (living->query_gp() >= living->query_max_gp())
    return 1;

  every = (int)data["level"] >= 2 ? TRANCE_BEATS_LEVEL_2 : TRANCE_BEATS_LEVEL_1;

  data["beats"] = (int)data["beats"] + 1;
  if ((int)data["beats"] >= every)
  {
    data["beats"] = 0;
    living->adjust_gp(1);
  }

  return living->query_gp() >= living->query_max_gp();
}

/**
 * Whoever is moved leaves the trance.
 */
void trait_moved(object living, mapping data, object from, object dest)
{
  living->remove_trait(TRAIT_TRANCE, TRAIT_END_INTERRUPTED);
}

/**
 * A second trance keeps the first.
 */
mapping trait_merge(object living, mapping old, mapping incoming)
{
  return old;
}
