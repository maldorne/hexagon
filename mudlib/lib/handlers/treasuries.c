/*
 * Treasuries handler.
 *
 * The books of the treasuries of a game: the coins an association has gathered in a
 * treasury (a fixture, a room or a location with the treasury component, or the hall of a
 * guild that feeds one), who may take them out, who may name those, and the last movements
 * of the money. Each treasury is a book named by an id of its own; the coins are kept in
 * base coins.
 *
 * 12/2026 - Created for Hexagon, neverbot, from the treasuries of ancient-kingdoms
 *           (std/treasury.c), whose room saved the same book beside its own file.
 *
 * Every game has its own handler: /games/<game>/handlers/treasuries.c inherits this one and
 * points query_save_file at its own file. Reach it with handler("treasuries", ob), with ob an
 * object of the game, never by path.
 */

inherit "/lib/core/object.c";

// the most movements a book remembers
#define MAX_LOG 200

// treasury id -> ([ "coppers": base coins, "treasurers": ([ name: guild ]),
//                   "admins": ([ name: guild ]), "log": ({ line, ... }) ])
mapping books;

string query_save_file();

void create()
{
  books = ([ ]);
  ::create();

  restore_object(query_save_file(), 1);
  if (!mappingp(books))
    books = ([ ]);
}

/** Where the books are kept: the game's handler answers its own file. */
string query_save_file()
{
  return "/save/treasuries.o";
}

void setup()
{
  string name;
  int cnum;

  // Anticloning: only the master instance loaded through handler() may exist.
  if (sscanf(file_name(this_object()), "%s#%d", name, cnum) == 2)
    dest_me();
}

void save_handler()
{
  save_object(query_save_file(), 1);
}

void dest_me()
{
  save_handler();
  ::dest_me();
}

// The book of a treasury, made empty the first time it is asked for.
private mapping book(string id)
{
  if (!mappingp(books[id]))
    books[id] = ([ "coppers": 0, "treasurers": ([ ]), "admins": ([ ]), "log": ({ }) ]);

  return books[id];
}

/** The base coins in the treasury. */
int query_coppers(string id)
{
  return book(id)["coppers"];
}

/**
 * Puts coins into the treasury, or takes them out with a negative amount.
 *
 * @return the base coins it holds afterwards
 */
int adjust_coppers(string id, int amount)
{
  mapping data;

  data = book(id);
  data["coppers"] += amount;
  save_handler();
  return data["coppers"];
}

/** Whether the player is one of the treasurers. */
int query_treasurer(string id, string name)
{
  return !undefinedp(book(id)["treasurers"][name]);
}

/** Whether the player is one of the administrators. */
int query_admin(string id, string name)
{
  return !undefinedp(book(id)["admins"][name]);
}

/** The treasurers, name -> guild. */
mapping query_treasurers(string id)
{
  return ([ ]) + book(id)["treasurers"];
}

/** The administrators, name -> guild. */
mapping query_admins(string id)
{
  return ([ ]) + book(id)["admins"];
}

/**
 * Names a treasurer, or removes the one named.
 *
 * @param  guild  the guild the player has, as it is shown in the list
 * @return        1 when the player is a treasurer now, 0 when they were removed
 */
int toggle_treasurer(string id, string name, string guild)
{
  mapping list;

  list = book(id)["treasurers"];
  if (!undefinedp(list[name]))
  {
    map_delete(list, name);
    save_handler();
    return 0;
  }

  list[name] = guild;
  save_handler();
  return 1;
}

/**
 * Names an administrator, or removes the one named.
 *
 * @param  guild  the guild the player has, as it is shown in the list
 * @return        1 when the player is an administrator now, 0 when they were removed
 */
int toggle_admin(string id, string name, string guild)
{
  mapping list;

  list = book(id)["admins"];
  if (!undefinedp(list[name]))
  {
    map_delete(list, name);
    save_handler();
    return 0;
  }

  list[name] = guild;
  save_handler();
  return 1;
}

/** Writes a movement of the money in the book. */
void add_log(string id, string line)
{
  string * lines;

  lines = book(id)["log"];
  lines += ({ line });
  if (sizeof(lines) > MAX_LOG)
    lines = lines[sizeof(lines) - MAX_LOG ..];

  book(id)["log"] = lines;
  save_handler();
}

/** The movements of the money, the oldest first. */
string * query_log(string id)
{
  return ({ }) + book(id)["log"];
}

/** Empties the list of movements. */
void clear_log(string id)
{
  book(id)["log"] = ({ });
  save_handler();
}

/** Drops a treasury and everything in its book. */
void remove_treasury(string id)
{
  books[id] = nil;
  save_handler();
}
