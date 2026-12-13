// Treasury component: the location is a treasury, with the same behaviour as the treasury
// room (/lib/ventures/treasury.c), both from treasury-actions.c. The id of its book in the
// treasuries handler is saved with the location.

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

string query_info()
{
  return strlen(query_treasury_id()) ? query_treasury_id() : "no treasury";
}

mapping query_auto_load_attributes()
{
  return component::query_auto_load_attributes() +
         ([ "treasury_id" : query_treasury_id() ]);
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);

  if (args && stringp(args["treasury_id"]))
    set_treasury_id(args["treasury_id"]);
}

mixed * stats()
{
  return component::stats();
}
