// Desert component. Attach to sand and dunes, dry wastes and the oasis camps in
// them. Contributes to the sector-level "desert" tally so the world map draws
// the sector with a yellow tilde.
//
// Quicksand and mud are options, both off by default. A location switches it on with a
// quicksand chance (the percent chance, for the weakest, that a step out of it
// is lost); the stronger and quicker the living (strength plus dexterity), the
// less it is held. A race whose object answers query_desert_walker() with 1,
// an NPC whose template says desert_walker (query_desert_walker() of the living
// itself) and a ghost are never held. A rider is judged by its mount: the mount walks
// the sand freely when its race does or when its spec says so
// (RIDE_DESERT_WALKER), and otherwise its own strength and dexterity decide.
// The location asks it through query_exit_refusal, so a living moved by
// force_exit is not held either.
//
// Mud is the gentler option, for wet ground: a mud chance is the percent chance
// that a step out of it is lost, the same for everybody (strength does not
// help) and with its own message. The same living are exempt as from quicksand.

#include <room/location.h>
#include <language.h>
#include <living/riding.h>

inherit component "/lib/location/component.c";

// the percent chance of being held back; 0 means no quicksand here
private int quicksand;
// the percent chance of losing a step in mud; 0 means no mud here
private int mud;

void create()
{
  component::create();
  set_type(LOCATION_COMPONENT_DESERT);
}

void init() {}
void dest_me() {}

void initialize(object loc)
{
  component::initialize(loc);
}

int query_quicksand() { return quicksand; }
int query_mud() { return mud; }

/**
 * Switches the mud on or off.
 *
 * @param chance  percent chance of losing a step (0 to 100); 0 switches it off
 */
void set_mud(int chance)
{
  mud = chance < 0 ? 0 : (chance > 100 ? 100 : chance);
}

/**
 * Switches the quicksand on or off.
 *
 * @param chance  percent chance of being held back (0 to 100); 0 switches it off
 */
void set_quicksand(int chance)
{
  quicksand = chance < 0 ? 0 : (chance > 100 ? 100 : chance);
}

/**
 * Percent chance of being held back by the quicksand here, from the chance set
 * and the strength plus dexterity of the living.
 *
 * @param  who  the living trying to leave
 * @return a percentage, 0 when there is no quicksand
 */
int query_stuck_chance(object who)
{
  if (!quicksand)
    return 0;

  // the strong and quick pull out more often
  if (who->query_str() + who->query_dex() > 50)
    return quicksand / 2;

  return quicksand;
}

/**
 * Whether a living walks the quicksand freely: it does itself (an NPC whose
 * template says desert_walker), its race does, or the mount it rides (by its
 * own nature, its race or its spec).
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

  if (who->query_desert_walker())
    return 1;

  race = who->query_race_ob();
  if (!stringp(race) || !strlen(race))
    return 0;

  return race->query_desert_walker() ? 1 : 0;
}

/**
 * The location asks this before every typed exit; a message means the living
 * is stuck in the sand and stays where it is.
 *
 * @param  dir  the exit tried
 * @param  who  the living trying it
 * @return the message, or nil if it goes through
 */
string query_exit_refusal(string dir, object who)
{
  int chance;

  if ((!quicksand && !mud) || !who || who->query_dead() || query_walks_sand(who))
    return nil;

  // a rider is held by the mount's strength, not its own
  chance = query_stuck_chance(who->query_mount() ? who->query_mount() : who);
  if (chance && random(100) < chance)
    return _LANG_DESERT_STUCK;

  if (mud && random(100) < mud)
    return _LANG_DESERT_MUD;

  return nil;
}

mapping query_auto_load_attributes()
{
  return component::query_auto_load_attributes() +
         ([ "quicksand": quicksand, "mud": mud, ]);
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);
  if (!undefinedp(args["quicksand"]))
    quicksand = args["quicksand"];
  if (!undefinedp(args["mud"]))
    mud = args["mud"];
}

mixed * stats()
{
  return component::stats() + ({ ({ "Quicksand", quicksand, }), ({ "Mud", mud, }), });
}
