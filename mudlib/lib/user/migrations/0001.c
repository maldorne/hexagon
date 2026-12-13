/* ******************************************************
 *
 *  Test migration, you can take this as an example
 *     neverbot 10/2016
 *
 *  Name your new migration files as consecutive numbers
 *   with four digits (0001.c, 0002.c, 0003.c and so on).
 *  The highest number is the current sheet version: a
 *   player whose last_migration is lower gets every newer
 *   migration applied, in order, on login.
 *
 *  A migration meant for one game only checks it inside
 *   update_player: game_name(player) == "<game>".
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
  tell_object(player, "Welcome to " + mud_name() + "\n");

  return 1; // <-- important
}
