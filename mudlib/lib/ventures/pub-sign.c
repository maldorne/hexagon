/*
 * Changes for Hexagon, neverbot 01/2025
 * 
 * - pub functions refactored in several files, to be inherited both
 *   from the pub room (/lib/ventures/pub.c) and the pub component
 *   for locations (/lib/location/components/pub.c). More info about
 *   previous changes in the header comments of the original pub file.
 *
 */

#include <language.h>
#include <room/ventures.h>
#include <item/board.h>

// The menu sign this pub last created. Tracked so create_sign is idempotent:
// initialize() runs it on every load, and reconversion can run it again on a
// still-live pub, which would otherwise stack a second "Menú" item in the
// room. Destruct the previous one before making a new one.
static object menu_sign;

// The chat globe this pub put up, tracked for the same reason.
static object globe;

// The information board this pub put up, tracked for the same reason.
private static object information_board;

object query_pub_board() { return information_board; }

object create_sign(varargs object where)
{
  object menu;

  if (!where)
    where = this_object();

  if (menu_sign)
    menu_sign->dest_me();

  menu = where->add_sign(_LANG_PUB_SIGN_DESC,
                         this_object()->query_menu_text(),
                         _LANG_PUB_SIGN_NAME);

  menu->add_alias(_LANG_PUB_SIGN_ALIASES);
  menu_sign = menu;
  return menu;
}

// Every pub has a chat globe, linked to the globes of every other pub.
object place_globe(varargs object where)
{
  if (!where)
    where = this_object();

  if (globe && environment(globe) == where)
    return globe;

  if (globe)
    globe->dest_me();

  globe = clone_object(GLOBE_OB);
  globe->move(where);
  return globe;
}

/**
 * Puts up the read-only information board of the pub's game
 * (`<game>-information`, or the shared `information` outside a game).
 *
 * @param where  the room or location holding the pub; this object by default
 * @return the board placed
 */
object place_board(varargs object where)
{
  string game;

  if (!where)
    where = this_object();

  if (information_board && environment(information_board) == where)
    return information_board;

  if (information_board)
    information_board->dest_me();

  game = game_name(where);

  information_board = clone_object(BOARD_OB);
  information_board->set_datafile(strlen(game) ? game + "-" + INFORMATION_BOARD : INFORMATION_BOARD);
  information_board->move(where);
  return information_board;
}
