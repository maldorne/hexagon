// Coast component. Attach to any location at a land–water boundary:
// a sandy beach, a rocky sea cliff, a fishing dock, a bustling
// harbour, a river bank, a swamp meeting the sea, the shore of a lake. Contributes to the sector-level "coast" tally
// so the world map can render the sector as shoreline.
//
// Classifier `kind` names the shape of the interface. No implicit
// ordering — pick whichever fits, or none for a plain coast:
//   beach | cliff | port | harbor | bank | marsh | lake
//
// The edge of water also works as one: the rules are in
// /lib/room/coast.c (its way into the water is a swum exit), and a room
// built on /lib/coast.c becomes this component when it is converted.

#include <room/location.h>

inherit component "/lib/location/component.c";
inherit coast     "/lib/room/coast.c";

void create()
{
  component::create();
  set_type(LOCATION_COMPONENT_COAST);
}

void init() {}
void dest_me() {}

void initialize(object loc)
{
  component::initialize(loc);
}

object query_coast_place() { return query_entity(); }

string query_kind() { return query_coast_kind(); }
void set_kind(string s) { set_coast_kind(s); }

mapping query_hooks()
{
  return ([
    "extra_look":    HOOK_PRIORITY_STRUCTURE,
    "glance_string": HOOK_PRIORITY_STRUCTURE,
  ]);
}

string hook_extra_look(mixed * args)
{
  return query_coast_look(this_player());
}

string hook_glance_string(mixed * args)
{
  return query_coast_glance(this_player());
}

void event_enter(object ob, varargs string msg, object from, mixed avoid)
{
  coast_event_enter(ob);
}

string query_info() { return query_coast_kind(); }

mapping query_auto_load_attributes()
{
  return component::query_auto_load_attributes() +
         ([ "kind": query_coast_kind(), ]);
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);
  if (!undefinedp(args["kind"]))
    set_coast_kind(args["kind"]);
}

mixed * stats()
{
  return component::stats() + coast_stats();
}
