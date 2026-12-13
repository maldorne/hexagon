// Pit trap kind: the floor gives way and whoever stands on it falls through the
// exit the trap names (down by default), which its room declares sealed. A
// disarmed pit lets a rope be tied for that exit.
//
// A kind answers to the trap component (/lib/location/components/trap.c):
//
//   string query_description(object trap)  -- what a living that detected the
//                                             trap reads
//   void trigger(object who, object trap)  -- the trap springs on who
//   void disarmed(object trap)             -- optional, the trap was disarmed
//
// `trap` is the component; the location is trap->query_entity().

#include <language.h>

/**
 * What a living that detected the pit reads: where it opens.
 */
string query_description(object trap)
{
  return _LANG_TRAP_PIT_DESC + trap->query_direction();
}

/**
 * The floor gives way: who falls through the exit of the trap, if the location
 * has it. A fall is not refused by exit refusals.
 */
void trigger(object who, object trap)
{
  object place;

  place = trap->query_entity();
  if (!who || !place || environment(who) != place ||
      !place->query_exit(trap->query_direction()))
    return;

  tell_object(who, strlen(trap->query_message()) ? trap->query_message() + "\n" :
                  _LANG_TRAP_PIT_FALL_ME);
  place->force_exit(trap->query_direction(), who, _LANG_TRAP_PIT_FALL_LEAVE,
                    _LANG_TRAP_PIT_FALL_ARRIVE);
}

/**
 * The pit is no danger now: its exit can be used with a rope tied to it.
 */
void disarmed(object trap)
{
  trap->attach_rope(trap->query_direction());
}
