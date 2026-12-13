// Desert component. Attach to sand and dunes, dry wastes and the oasis camps in
// them. Contributes to the sector-level "desert" tally so the world map draws
// the sector with a yellow tilde.
//
// Sand and mud are options, both off by default. A location switches the sand
// on with a sand chance (the percent chance, for the weakest, that a step out of
// it is lost); the stronger and quicker the living (strength plus dexterity),
// the less it is held. A race whose object answers query_desert_walker() with 1
// and a ghost are never held. A rider is judged by its mount: the mount walks
// the sand freely when its race does or when its spec says so
// (RIDE_DESERT_WALKER), and otherwise its own strength and dexterity decide.
// The location asks it through query_exit_refusal, so a living moved by
// force_exit is not held either.
//
// Mud is the gentler option, for wet ground: a mud chance is the percent chance
// that a step out of it is lost, the same for everybody (strength does not
// help) and with its own message. The same living are exempt as from the sand.

#include <room/location.h>
#include <language.h>

inherit component "/lib/location/component.c";
inherit walker "/lib/location/sand-walker.c";

// the percent chance of being held back; 0 means no sand here
private int sand;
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

int query_sand() { return sand; }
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
 * Switches the sand on or off.
 *
 * @param chance  percent chance of being held back (0 to 100); 0 switches it off
 */
void set_sand(int chance)
{
  sand = chance < 0 ? 0 : (chance > 100 ? 100 : chance);
}

/**
 * Percent chance of being held back by the sand here, from the chance set
 * and the strength plus dexterity of the living.
 *
 * @param  who  the living trying to leave
 * @return a percentage, 0 when there is no sand
 */
int query_stuck_chance(object who)
{
  if (!sand)
    return 0;

  // the strong and quick pull out more often
  if (who->query_str() + who->query_dex() > 50)
    return sand / 2;

  return sand;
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

  if ((!sand && !mud) || !who || who->query_dead() || query_walks_sand(who))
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
         ([ "sand": sand, "mud": mud, ]);
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);
  if (!undefinedp(args["sand"]))
    sand = args["sand"];
  if (!undefinedp(args["mud"]))
    mud = args["mud"];
}

mixed * stats()
{
  return component::stats() + ({ ({ "Sand", sand, }), ({ "Mud", mud, }), });
}
