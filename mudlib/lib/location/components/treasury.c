// Treasury component: the location is a treasury, with the same behaviour as the treasury
// room (/lib/ventures/treasury.c), both from treasury-actions.c. The id of its book in the
// treasuries handler is saved with the location. On every load it puts up the sign that
// lists the verbs.

#include <room/location.h>

inherit component "/lib/location/component.c";
inherit actions   "/lib/ventures/treasury-actions.c";

void create()
{
  component::create();
  set_type(LOCATION_COMPONENT_TREASURY);
}

object query_treasury_place() { return query_entity(); }

void init()
{
  actions::add_treasury_actions();
}

void initialize(object location)
{
  component::initialize(location);

  if (!location)
    return;

  create_treasury_sign(location);
}

// Take the sign out of the location. The location destructs a component it drops
// without calling it, so whoever removes this one calls this first.
void take_down()
{
  take_down_treasury_sign();
}

string query_info()
{
  return strlen(query_treasury_id()) ? query_treasury_id() : "no treasury";
}

mapping query_auto_load_attributes()
{
  return component::query_auto_load_attributes() +
         ([ "treasury_id"    : query_treasury_id(),
            "treasury_title" : query_treasury_title() ]);
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);

  if (args && stringp(args["treasury_id"]))
    set_treasury_id(args["treasury_id"]);

  if (args && stringp(args["treasury_title"]))
  {
    set_treasury_title(args["treasury_title"]);

    // a new title on a treasury already in place shows at once
    if (query_entity())
      create_treasury_sign(query_entity());
  }
}

mixed * stats()
{
  return component::stats();
}
