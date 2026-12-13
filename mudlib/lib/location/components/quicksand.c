// Quicksand component. Attach to a location whose ground swallows whoever falls
// in it: the exits are open, but every try to leave may fail, and while a
// player stays it sinks and loses hp.
//
// Each try to leave costs gp, whether it works or not; a living without the gp
// cannot try. A living has its own hold, the percent chance that its next try
// fails: it starts at `hold` when the living enters and falls by `step` with
// every failed try, so after enough tries it reaches 0 and the living is out.
//
// Every `interval` seconds each player inside loses `damage` hp, which may kill
// it. The timer is a call_out that runs only while a player that the sand
// holds is inside.
//
// A ghost, an NPC and the races and mounts that walk sand freely are never
// held nor hurt. The location asks query_exit_refusal before every typed exit,
// so a living moved by force_exit is not held either.
//
// Saved: hold, step, gp_cost, damage and interval. Not saved: the current hold
// of each living inside.

#include <room/location.h>
#include <language.h>

inherit component "/lib/location/component.c";
inherit walker "/lib/location/sand-walker.c";

// percent chance, at the start, that a try to leave fails
private int hold;
// how much the hold of a living falls with each of its failed tries
private int step;
// gp spent on every try
private int gp_cost;
// hp lost by each player on every tick
private int damage;
// seconds between two ticks
private int interval;

// the current hold of each living inside
static mapping holds;
// whether the chain of ticks is running
static int ticking;

void create()
{
  component::create();
  set_type(LOCATION_COMPONENT_QUICKSAND);
  hold = 90;
  step = 20;
  gp_cost = 2;
  damage = 2;
  interval = 7;
  holds = ([ ]);
  ticking = 0;
}

void init() {}

void dest_me()
{
  ticking = 0;
  component::dest_me();
}

int query_hold() { return hold; }
int query_step() { return step; }
int query_gp_cost() { return gp_cost; }
int query_damage() { return damage; }
int query_interval() { return interval; }

/**
 * @param percent  chance that the first try of a living fails, 0 to 100
 */
void set_hold(int percent)
{
  hold = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
}

/**
 * @param amount  what the hold of a living falls with each failed try; at
 *                least 1, so every living gets out sooner or later
 */
void set_step(int amount) { step = amount < 1 ? 1 : amount; }

/**
 * @param amount  gp spent on every try to leave
 */
void set_gp_cost(int amount) { gp_cost = amount < 0 ? 0 : amount; }

/**
 * @param amount  hp lost by each player on every tick
 */
void set_damage(int amount) { damage = amount < 0 ? 0 : amount; }

/**
 * @param seconds  time between two ticks, at least 1
 */
void set_interval(int seconds) { interval = seconds < 1 ? 1 : seconds; }

/**
 * Whether the quicksand holds this living: a player, alive, that does not walk
 * sand freely.
 */
private int holds_living(object who)
{
  return who && living(who) && who->query_player() && !who->query_dead() &&
         !query_walks_sand(who);
}

/**
 * The players in the location that the quicksand holds.
 */
private object * victims()
{
  object place;
  object * inv, * found;
  int i;

  place = query_entity();
  if (!place)
    return ({ });

  inv = all_inventory(place);
  found = ({ });
  for (i = 0; i < sizeof(inv); i++)
    if (holds_living(inv[i]))
      found += ({ inv[i] });

  return found;
}

/**
 * The location asks this before every typed exit. A try costs gp: without it
 * the living is told and does not try. Otherwise the try fails with the hold
 * the living has (the message is returned and it stays), and each failure
 * lowers that hold by `step`.
 *
 * @param  dir  the exit tried
 * @param  who  the living trying it
 * @return the message, or nil if it goes through
 */
string query_exit_refusal(string dir, object who)
{
  int current;

  if (!holds_living(who))
    return nil;

  if (who->query_gp() < gp_cost)
    return _LANG_QUICKSAND_TIRED;

  who->adjust_gp(-gp_cost);

  current = undefinedp(holds[who]) ? hold : holds[who];
  if (random(100) >= current)
    return nil;

  holds[who] = current > step ? current - step : 0;
  return _LANG_QUICKSAND_HELD;
}

/**
 * A player falls in: its hold starts and the sinking begins if it was not
 * going.
 */
void event_enter(object ob, varargs string msg, object from, mixed avoid)
{
  if (!holds_living(ob))
    return;

  holds[ob] = hold;
  if (!ticking)
  {
    ticking = 1;
    call_out("sink", interval);
  }
}

/**
 * Whoever leaves keeps nothing of its hold.
 */
void event_exit(object ob, varargs string msg, object dest, mixed avoid)
{
  holds[ob] = nil;
}

/**
 * The sand takes every player inside a bit further down and the chain goes on
 * while any is left. Public so that call_out reaches it.
 */
void sink()
{
  object * inside;
  int i;

  ticking = 0;
  inside = victims();
  if (!sizeof(inside))
  {
    holds = ([ ]);
    return;
  }

  ticking = 1;
  call_out("sink", interval);

  for (i = 0; i < sizeof(inside); i++)
  {
    // the damage may kill, so it comes last
    tell_object(inside[i], _LANG_QUICKSAND_SINK);
    inside[i]->adjust_hp(-damage);
  }
}

string query_info()
{
  return "hold " + hold + "%, step " + step + ", " + gp_cost + " gp a try, " +
         damage + " hp every " + interval + "s";
}

mapping query_auto_load_attributes()
{
  return component::query_auto_load_attributes() +
         ([ "hold": hold, "step": step, "gp_cost": gp_cost,
            "damage": damage, "interval": interval ]);
}

/**
 * Restores the saved settings, or reads the ones a caller gives (the same
 * names). A missing one keeps its default.
 */
void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);
  if (!args)
    return;

  if (!undefinedp(args["hold"]))
    set_hold(args["hold"]);
  if (!undefinedp(args["step"]))
    set_step(args["step"]);
  if (!undefinedp(args["gp_cost"]))
    set_gp_cost(args["gp_cost"]);
  if (!undefinedp(args["damage"]))
    set_damage(args["damage"]);
  if (!undefinedp(args["interval"]))
    set_interval(args["interval"]);
}

mixed * stats()
{
  return component::stats() + ({
      ({ "Hold", hold, }), ({ "Step", step, }), ({ "Gp cost", gp_cost, }),
      ({ "Damage", damage, }), ({ "Interval", interval, }),
    });
}
