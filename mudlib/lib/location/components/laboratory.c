// Laboratory component. Marks a location as an alchemist's laboratory: it has
// an alembic, a burner and a mortar, and it is where potions can be prepared.
//
// Unlike a forge, the burner is always lit: it does not depend on anybody
// working here.
//
// The alembic, the burner and the mortar are props of the location, added by
// this component when missing.

#include <room/location.h>
#include <room/prop.h>

#define LABORATORY_PROP_TYPES  ({ "alembic", "burner", "mortar" })

inherit component "/lib/location/component.c";

void create()
{
  component::create();
  set_type(LOCATION_COMPONENT_LABORATORY);
}

void init() {}
void dest_me() {}

void add_laboratory_props();

// Once every component of the location exists, the props one can be reached.
void components_ready()
{
  add_laboratory_props();
}

string query_info()
{
  return "laboratory";
}

// Gives the laboratory the props every laboratory has, attaching the props
// component if the location has none yet. The rest of the furnishing belongs
// to each location.
void add_laboratory_props()
{
  object loc, props;
  int i, added;

  loc = query_entity();
  if (!loc)
    return;

  props = loc->query_component_by_type(LOCATION_COMPONENT_PROPS);
  if (!props)
  {
    loc->add_component(LOCATION_COMPONENT_PROPS, ([ "props_instances": ({ }) ]));
    props = loc->query_component_by_type(LOCATION_COMPONENT_PROPS);
    if (!props)
      return;
  }

  for (i = 0; i < sizeof(LABORATORY_PROP_TYPES); i++)
  {
    if (sizeof(props->query_instances_by_type(LABORATORY_PROP_TYPES[i])))
      continue;
    props->add_prop_instance(LABORATORY_PROP_TYPES[i],
                             LABORATORY_PROP_TYPES[i] + "_1", ([ ]));
    added = 1;
  }

  // saved once the location has finished loading
  if (added)
  {
    props->refresh_actions();
    call_out("save_location", 0);
  }
}

void save_location()
{
  if (query_entity())
    query_entity()->save_me();
}
