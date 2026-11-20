// follower.c -- an NPC that walks after somebody, as an NPC component.
//
// The NPC watches who leaves the place it stands in. When its target goes out
// through an exit, a moment later it walks through the same exit with the
// command it would type itself (queue_action), so doors, blocks and the
// messages are the world's own. It never uses the follow skill and keeps no
// heart_beat: it is told of the departure by the exit event (event_exit,
// forwarded by /lib/npc.c).
//
// It stays when the target leaves by something that is not an exit of the
// place (teleport, quit), when the way is blocked, when the target did not
// reach the place the exit leads to, and while the NPC is dead or fighting.
//
// The target is either an object (set_target, never saved) or a leader named
// by the template (set_leader, saved): a player's name, or the file of an NPC
// source (ends in ".c"; matched against query_npc_source). A leader is
// recognised when it leaves, so a pack follows its leader once both are in the
// same place.
//
// Attributes:
//   "leader" - a player's name or the NPC source path of whoever to follow

#include <ecs/ecs.h>
#include <npc/npc.h>
#include <room/room.h>

inherit component "/lib/npc/component.c";

// seconds between the target leaving and the NPC following
#define FOLLOWER_DELAY 1

private string leader;     // who to follow, by name or NPC source path
static object target;      // who to follow, as an object
static int pending;        // call_out handle of the walk being waited for

void create()
{
  component::create();
  set_type("follower");
  leader = nil;
  target = nil;
  pending = 0;
}

/**
 * Follows this living from now on. Not saved: only a leader named with
 * set_leader survives a save.
 *
 * @param who the living to follow, nil to stop
 */
void set_target(object who)
{
  target = who;
}

/**
 * Follows whoever matches this name, wherever they are met. Saved.
 *
 * @param who a player's name, or the path with `.c` of an NPC source
 */
void set_leader(string who)
{
  leader = (who && strlen(who)) ? who : nil;
}

/**
 * Whoever is being followed: the object set with set_target, else the last
 * leader seen leaving, else nil.
 */
object query_target()
{
  return target;
}

/**
 * The name or source set with set_leader, nil when there is none.
 */
string query_leader()
{
  return leader;
}

/**
 * Stops following anybody and forgets the leader.
 */
void clear_target()
{
  target = nil;
  leader = nil;
  if (pending)
    remove_call_out(pending);
  pending = 0;
}

/**
 * Whether `who` is the one to follow: the target object, or somebody that
 * matches the named leader (which then becomes the target).
 */
private int is_followed(object who)
{
  mixed source, name;

  if (target)
    return who == target;

  if (!leader || !living(who))
    return 0;

  // a living with an NPC source is matched by it, any other by its name
  source = who->query_npc_source();
  if (stringp(source))
    return source == leader;

  name = who->query_name();
  return stringp(name) && lower_case(name) == lower_case(leader);
}

/**
 * The exit of `here` that leads to `dest`, as the command to type, or nil when
 * `dest` is not next door.
 */
private string exit_to(object here, object dest)
{
  mixed * exits;
  int i;

  exits = (mixed *)here->query_dest_dir();
  for (i = 0; i < sizeof(exits); i += 2)
    if ((object)here->query_dest_object(exits[i]) == dest)
      return (string)ROOM_HAND->localize_dir(exits[i]);

  return nil;
}

/**
 * The target is leaving by an exit of the place the NPC stands in: the NPC
 * will take the same exit shortly.
 */
void event_exit(object ob, varargs string msg, object dest, mixed avoid)
{
  object me, here;
  string dir;

  me = query_entity();
  if (!me || ob == me || !dest || !is_followed(ob))
    return;

  here = environment(me);
  if (!here || environment(ob) != here)
    return;

  dir = exit_to(here, dest);
  if (!dir)
    return;

  if (pending)
    remove_call_out(pending);
  pending = call_out("follow_out", FOLLOWER_DELAY, dir, ob, dest, here);
}

/**
 * Takes the exit the target took, if the NPC is still where it was, free to
 * walk, and the target did get to the other side. Public because it runs from
 * a call_out.
 */
void follow_out(string dir, object who, object dest, object from)
{
  object me;

  pending = 0;
  me = query_entity();
  if (!me || !who || me->query_dead() || environment(me) != from ||
      environment(who) != dest || sizeof(me->query_attacker_list()))
    return;

  // from now on it is this one who is followed
  if (!target)
    target = who;

  me->queue_action(dir);
}

string query_info()
{
  return target ? "after " + (string)target->query_name() :
         (leader ? "after " + leader : "idle");
}

mapping query_auto_load_attributes()
{
  mapping attrs;

  attrs = component::query_auto_load_attributes();
  if (leader)
    attrs["leader"] = leader;

  return attrs;
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);
  if (args && stringp(args["leader"]))
    set_leader(args["leader"]);
}

mixed * stats()
{
  return component::stats() + ({ ({ "Leader", leader }) });
}
