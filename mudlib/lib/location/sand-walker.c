// Shared by the components whose ground holds back whoever walks on it (desert,
// quicksand): which livings cross it freely. Inherited, never cloned.

#include <living/riding.h>

/**
 * Whether a living walks sand freely: its race does, or the mount it rides
 * (by its race or its spec).
 *
 * @param  who  the living trying to leave
 * @return 1 if the sand never holds it
 */
int query_walks_sand(object who)
{
  mapping spec;
  object mount;
  string race;

  mount = who->query_mount();
  if (mount)
  {
    spec = handler("riding", who)->query_spec(mount);
    if (spec && spec[RIDE_DESERT_WALKER])
      return 1;
    who = mount;
  }

  race = who->query_race_ob();
  if (!stringp(race) || !strlen(race))
    return 0;

  return race->query_desert_walker() ? 1 : 0;
}
