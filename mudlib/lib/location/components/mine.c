// Mine component. Attach to any location that is part of a mining working: a
// quarry, an open pit, a mine camp or a mine mouth on the surface; the
// galleries and shafts below ground. Contributes to the sector-level "mine"
// tally so the world map draws the sector with the pick and hammer glyph.
//
// A gallery below ground carries this component and `underground` both.
//
// Classifier `kind` names the part of the working. No implicit ordering --
// pick whichever fits:
//   quarry | pit | camp | mouth | gallery | shaft

#include <room/location.h>

inherit component "/lib/location/component.c";

// quarry | pit | camp | mouth | gallery | shaft
private string kind;

void create()
{
  component::create();
  set_type(LOCATION_COMPONENT_MINE);
  kind = "gallery";
}

void init() {}
void dest_me() {}

void initialize(object loc)
{
  component::initialize(loc);
}

string query_kind() { return kind; }
void set_kind(string s) { kind = s; }

mapping query_auto_load_attributes()
{
  return component::query_auto_load_attributes() +
         ([ "kind": kind, ]);
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);
  if (!undefinedp(args["kind"]))
    kind = args["kind"];
}

mixed * stats()
{
  return component::stats() +
         ({ ({ "Kind", kind, }), });
}
