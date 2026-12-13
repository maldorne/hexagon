// Reads a location or area save as data: restore_object puts the saved
// variables here, so no location is ever loaded or materialized (loading one
// clones its NPCs). The fields the map needs are declared; the rest of
// the save is ignored by the restore.

// location save
string file_name;
int * coordinates;
mapping _exit_map;
mapping component_info;
string _specific_short;
string _original_short;
string * room_zones;

// arrays and mappings a location save holds before or between the fields
// above: a shared value is saved as a reference (#n) that counts every array
// restored so far, so they are restored too, never read
mixed map_prop, timed_prop, hidden_objects, _original_add_clones;
mixed _original_items, _inferred_props, _fixtures, _senses;
mixed _map_indexed_coord, _base_light;

// area save
string exploration_name;
string map_name;
string parent_area;

/**
 * The map fields of a save, nil when the file cannot be read.
 */
mapping read(string path)
{
  int result;

  result = -1;

  // a field missing from this save must not keep the previous save's value
  file_name = nil;
  coordinates = nil;
  _exit_map = nil;
  component_info = nil;
  _specific_short = nil;
  _original_short = nil;
  room_zones = nil;
  exploration_name = nil;
  map_name = nil;
  parent_area = nil;
  map_prop = timed_prop = hidden_objects = _original_add_clones = nil;
  _original_items = _inferred_props = _fixtures = _senses = nil;
  _map_indexed_coord = _base_light = nil;

  if (catch(result = restore_object(path)) || result < 0)
    return nil;

  return ([
    "file_name": file_name,
    "coordinates": coordinates,
    "exits": _exit_map,
    "components": component_info,
    "specific_short": _specific_short,
    "original_short": _original_short,
    "zones": room_zones,
    "exploration_name": exploration_name,
    "map_name": map_name,
    "parent_area": parent_area,
  ]);
}
