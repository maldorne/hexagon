/* ******************************************************
 *
 *  Empty migration: changes nothing in the sheet.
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
  return 1;
}
