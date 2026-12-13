// Trap component. A hidden trap in a location: a living that walks in may set
// it off, a moment later. The component keeps what is common to every trap
// (how likely it is to spring, how long it takes, how hard it is to find) and
// leaves what it does to its kind, an object under /lib/location/traps/ named
// after the kind (see <room/trap.h>).
//
// Saved: kind, difficulty, chance, delay and direction (the exit the trap
// concerns, for the kinds that have one). Not saved, so lost when the location
// unloads: who detected the trap and whether it was disarmed.
//
// A player who detected the trap, a ghost and an NPC never set it off.

#include <room/location.h>
#include <room/trap.h>
#include <living/skills.h>
#include <language.h>
#include <translations/exits.h>

inherit component "/lib/location/component.c";

// what the trap is, saved
private string kind;
private string direction;
// 0 to 10, how hard it is to detect and disarm
private int difficulty;
// percent chance of springing when a living enters
private int chance;
// seconds between entering and springing
private int delay;
// what the victim reads when it springs; empty uses the kind's own
private string message;

// not saved
static string * detected;
static int disarmed;
// the rope a disarmed kind may offer, which is never saved with the location
static object rope;

void create()
{
  component::create();
  set_type(LOCATION_COMPONENT_TRAP);
  kind = TRAP_DEFAULT_KIND;
  direction = DIR_DOWN;
  difficulty = 0;
  chance = 100;
  delay = 0;
  message = "";
  detected = ({ });
  disarmed = 0;
}

string query_kind() { return kind; }
string query_direction() { return direction; }
int query_difficulty() { return difficulty; }
int query_chance() { return chance; }
int query_delay() { return delay; }
int query_disarmed() { return disarmed; }
string query_message() { return message; }

/**
 * @param text  what the victim reads when the trap springs; empty or nil
 *              leaves the kind's own
 */
void set_message(string text) { message = text ? text : ""; }

/**
 * @param dir  the exit the trap concerns
 */
void set_direction(string dir) { direction = dir ? dir : DIR_DOWN; }

/**
 * @param level  0 to TRAP_MAX_DIFFICULTY, outside values are cut to it
 */
void set_difficulty(int level)
{
  difficulty = level < 0 ? 0 : (level > TRAP_MAX_DIFFICULTY ? TRAP_MAX_DIFFICULTY : level);
}

/**
 * @param percent  chance of springing when a living enters, 0 to 100
 */
void set_chance(int percent)
{
  chance = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
}

/**
 * @param seconds  time between entering and springing
 */
void set_delay(int seconds) { delay = seconds < 0 ? 0 : seconds; }

/**
 * The object of the kind of this trap, nil when its file does not exist.
 */
object query_kind_object()
{
  string file;

  file = TRAP_KINDS_DIR + kind + ".c";
  if (file_size(file) <= 0)
    return nil;

  return load_object(file);
}

/**
 * The value a detect or disarm roll has to reach for this trap.
 */
int query_difficulty_value()
{
  mapping values;

  values = TRAP_DIFFICULTY_VALUES;
  return values[difficulty];
}

/**
 * The roll of the detect and disarm skills against this trap: the ability of
 * the living in the skill, half its level and a bit of dexterity. It beats the
 * trap when it reaches query_difficulty_value.
 *
 * @param who    the living that rolls
 * @param skill  the skill id
 */
int query_skill_roll(object who, string skill)
{
  int dex;

  dex = who->query_dex();
  return who->query_skill_ability(skill) + who->query_level() / 2 +
         (dex > 0 ? random(dex) : 0);
}

/**
 * What a living that detected the trap learns about it.
 */
string query_description()
{
  object ob;

  ob = query_kind_object();
  return ob ? ob->query_description(this_object()) : "";
}

string query_info()
{
  return kind + " difficulty " + difficulty + ", " + chance + "%, " + delay + "s" +
         (disarmed ? " (disarmed)" : "");
}

// ************************************************************
//  Detected and disarmed
// ************************************************************

/**
 * Whether the living detected this trap since the location loaded.
 */
int query_detected(object who)
{
  return who && member_array(who->query_name(), detected) != -1;
}

/**
 * Records that the living detected the trap.
 */
void add_detected(object who)
{
  if (who && !query_detected(who))
    detected += ({ who->query_name() });
}

/**
 * Disarms the trap until the location unloads; the kind may then offer
 * something (a pit lets a rope be tied).
 */
void disarm()
{
  object ob;

  if (disarmed)
    return;

  disarmed = 1;
  ob = query_kind_object();
  if (ob && function_exists("disarmed", ob))
    ob->disarmed(this_object());
}

/**
 * Attaches a rope component for an exit of the location that is not saved with
 * it: it works while the location is loaded and is gone with it.
 *
 * @param dir  the sealed exit the rope opens
 */
void attach_rope(string dir)
{
  object place;

  place = query_entity();
  if (!place || rope)
    return;

  rope = clone_object("/lib/location/components/rope.c");
  rope->set_type(LOCATION_COMPONENT_ROPE);
  rope->set_direction(dir);
  rope->initialize(place);
  rope->init();
}

void dest_me()
{
  if (rope)
    rope->dest_me();
  component::dest_me();
}

mapping query_hooks()
{
  return ([
    "extra_look":    HOOK_PRIORITY_STRUCTURE,
    "glance_string": HOOK_PRIORITY_STRUCTURE,
  ]);
}

/**
 * The rope of a disarmed trap is outside the location's components, so the
 * trap passes on its look line.
 */
string hook_extra_look(mixed * args)
{
  return rope ? rope->hook_extra_look(args) : "";
}

/** As hook_extra_look, for the glance. */
string hook_glance_string(mixed * args)
{
  return rope ? rope->hook_glance_string(args) : "";
}

// ************************************************************
//  Springing
// ************************************************************

/**
 * Sets the trap off on a living at once, whatever it detected: the kind does
 * what it does.
 */
void fire(object who)
{
  object ob;

  ob = query_kind_object();
  if (who && ob)
    ob->trigger(who, this_object());
}

/**
 * Whether the trap may spring on the living: a player that is alive, did not
 * detect it, and the trap is not disarmed.
 */
private int springs_on(object who)
{
  return !disarmed && who && living(who) && who->query_player() &&
         !who->query_dead() && !query_detected(who);
}

/**
 * Called after the delay: the trap springs if the living is still there and
 * still a victim.
 */
void delayed_fire(object who)
{
  if (!who || environment(who) != query_entity() || !springs_on(who))
    return;

  fire(who);
}

/**
 * A player who knows how to detect traps looks for one on entering, at no
 * cost: a success records the trap as detected before it can spring.
 */
private void notice(object who)
{
  if (!springs_on(who) || !who->query_known_skill(SKILL_DETECT_TRAPS))
    return;

  if (query_skill_roll(who, SKILL_DETECT_TRAPS) < query_difficulty_value())
    return;

  add_detected(who);
  tell_object(who, _LANG_TRAP_NOTICED + query_description() + ".\n");
}

void event_enter(object ob, varargs string msg, object from, mixed avoid)
{
  notice(ob);

  if (!springs_on(ob) || random(100) >= chance)
    return;

  if (delay > 0)
    call_out("delayed_fire", delay, ob);
  else
    delayed_fire(ob);
}

// ************************************************************
//  Persistence
// ************************************************************

mapping query_auto_load_attributes()
{
  return component::query_auto_load_attributes() +
         ([ "trap_kind": kind, "trap_direction": direction,
            "trap_difficulty": difficulty, "trap_chance": chance,
            "trap_delay": delay, "trap_message": message ]);
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);

  if (stringp(args["trap_kind"]))
    kind = args["trap_kind"];
  if (stringp(args["trap_direction"]))
    direction = args["trap_direction"];
  if (stringp(args["trap_message"]))
    message = args["trap_message"];
  // a seed given by code or by the components command names them without
  // the prefix
  if (stringp(args["kind"]))
    kind = args["kind"];
  if (stringp(args["direction"]))
    direction = args["direction"];
  if (stringp(args["message"]))
    message = args["message"];
  if (!undefinedp(args["difficulty"]))
    set_difficulty(args["difficulty"]);
  if (!undefinedp(args["chance"]))
    set_chance(args["chance"]);
  if (!undefinedp(args["delay"]))
    set_delay(args["delay"]);
  if (!undefinedp(args["trap_difficulty"]))
    set_difficulty(args["trap_difficulty"]);
  if (!undefinedp(args["trap_chance"]))
    set_chance(args["trap_chance"]);
  if (!undefinedp(args["trap_delay"]))
    set_delay(args["trap_delay"]);
}

mixed * stats()
{
  return component::stats() + ({ ({ "Kind", kind, }), ({ "Direction", direction, }),
    ({ "Difficulty", difficulty, }), ({ "Chance", chance, }),
    ({ "Delay", delay, }), ({ "Message", message, }), });
}
