/* ******************************************************
 *
 *  Resistances keyed by damage type id
 *
 *  Resistances keyed by the translated name of a damage
 *   type are renamed to its id.
 *
 * ****************************************************** */

#include <user/migration.h>

inherit BASE_MIGRATION;

void create()
{
  ::create();
}

int update_player(object player)
{
  mapping resistances, renamed;
  string * keys;
  int i;

  resistances = player->query_resistances();
  if (!mappingp(resistances))
    return 1;

  renamed = table("damage-types")->migrate_legacy_keys(resistances);

  // query_resistances answers the living's own mapping: rewrite it in place
  keys = map_indices(resistances);
  for (i = 0; i < sizeof(keys); i++)
    map_delete(resistances, keys[i]);

  keys = map_indices(renamed);
  for (i = 0; i < sizeof(keys); i++)
    resistances[keys[i]] = renamed[keys[i]];

  return 1;
}
