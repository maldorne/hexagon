// Sting trap kind: a bite, a sting or a dart from the walls hits whoever sets it
// off, unless a roll of dexterity dodges it. The damage grows with the
// difficulty of the trap. The trap's own message, if it has one, is what the
// victim reads when hit.
//
// A kind answers to the trap component (/lib/location/components/trap.c):
//
//   string query_description(object trap)  -- what a living that detected the
//                                             trap reads
//   void trigger(object who, object trap)  -- the trap springs on who
//
// `trap` is the component; the location is trap->query_entity().

#include <language.h>
#include <living/damage-types.h>

// sides of the die rolled against the dexterity of the victim
#define STING_DODGE_SIDES 20

/**
 * What a living that detected the sting reads.
 */
string query_description(object trap)
{
  return _LANG_TRAP_STING_DESC;
}

/**
 * The damage a sting does at the difficulty of the trap: 1 to 3 * difficulty + 2.
 */
int query_damage(object trap)
{
  return 1 + random(3 * trap->query_difficulty() + 2);
}

/**
 * The trap springs: whoever rolls under their dexterity dodges it, the rest are
 * hurt and the others in the place see it.
 */
void trigger(object who, object trap)
{
  object place;

  place = trap->query_entity();
  if (!who || !place || environment(who) != place)
    return;

  if (random(STING_DODGE_SIDES) < who->query_dex())
  {
    tell_object(who, _LANG_TRAP_STING_DODGE);
    return;
  }

  tell_object(who, strlen(trap->query_message()) ? trap->query_message() + "\n" :
                  _LANG_TRAP_STING_HIT_ME);
  tell_room(place, replace_string(_LANG_TRAP_STING_HIT_OTHERS, "$N", who->query_cap_name()), who);
  who->spell_damage(query_damage(trap), DAMAGE_PIERCING);
}
