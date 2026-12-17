// A room that is a treasury: the coins of an association are kept here, in the book of the
// treasuries handler named by its id. What it does lives in treasury-actions.c; this file only
// makes it a room. The room gives its id in setup() with set_treasury_id(<id>), and converting
// it to a location carries it to the treasury component.

inherit room    "/lib/room.c";
inherit actions "/lib/ventures/treasury-actions.c";

int query_treasury() { return 1; }

void create()
{
  room::create();
  create_treasury_sign();
}

void init()
{
  room::init();
  actions::add_treasury_actions();
}
