# Treasuries

A treasury is a book of coins kept for an association (a temple, a house, a
guild): how much it holds, who may take it out, who may name those, and the
last movements of the money.

## The book: the treasuries handler

`/lib/handlers/treasuries.c` keeps one book per treasury id, as
`books[id] = ([ "coppers": base coins, "treasurers": ([ name: guild ]),
"admins": ([ name: guild ]), "log": ({ line, ... }) ])`. Its calls:
`query_coppers`, `adjust_coppers` (negative takes out), `query_treasurer`,
`query_admin`, `query_treasurers`, `query_admins`, `toggle_treasurer`,
`toggle_admin`, `add_log` (the last 200 lines), `query_log`, `clear_log`, `remove_treasury` (drops the whole book).

Every game has its own handler, `/games/<game>/handlers/treasuries.c`, which
inherits the shared one and answers its own `query_save_file()`, so the books
of a world are saved beside the rest of its state. Reach it with
`handler("treasuries", <object of the game>)`, never by path. The commands ask
it through `query_treasury_place()`: the room itself, or the location a
component belongs to.

## The commands: treasury-actions.c

`/lib/ventures/treasury-actions.c` holds the commands, shared by the three ways
of making a treasury. The id of the book is `query_treasury_id()`
(`set_treasury_id(id)` stores it); the verbs are the table of
`query_treasury_verbs()` (function -> verbs, in the `.lang` files of this
folder), which a room adds with `add_treasury_actions()` and a fixture declares
with `add_fixture_action`.

| verb | who | what |
|---|---|---|
| `deposit` | anybody | puts coins in: `<amount> <type> coins` |
| `withdraw` | treasurers, administrators | takes coins out |
| `balance`, `funds` | treasurers, administrators | how much there is (a coder's `balance` command shadows the first) |
| `treasurers` | anybody | lists treasurers and administrators |
| `transactions` | administrators, coders | the movements |
| `appoint` | administrators | names a treasurer, or removes the one named (connected players only) |
| `administrator` | coders | names an administrator, or removes the one named |
| `clear` | administrators | empties the movements |
| `plunder` | nobody | a treasury cannot be plundered |

## The sign

Every treasury puts up a sign listing its verbs (`create_treasury_sign(where)`,
replacing any earlier one). Its first line is `query_treasury_title()`, set with
`set_treasury_title("Tesorería de <association>")`, or the plain title of the
`.lang` file. The treasury room puts it up in `create()`, after `setup()`; the
component puts it up on every load and takes it down with `take_down()`; a room
that inherits `treasury-actions.c` under another base calls
`create_treasury_sign()` at the end of its `setup()`. A treasury room never adds
a sign of its own: converting it skips sign capture and carries the title to the
component (`treasury_title`).

## Making a treasury

- A fixture of a game: inherit `/lib/obj/fixtures/fixture.c` and
  `treasury-actions.c`, answer `query_treasury_id()` and declare the verbs of
  `query_treasury_verbs()` in `setup()` (the treasury of Arach-Tinilith in the
  Thalrazhind items does). Another house inherits that item and answers its
  own id.
- A room: inherit `/lib/ventures/treasury.c` and call `set_treasury_id(id)` in
  `setup()`.
- A location: the `treasury` component (`LOCATION_COMPONENT_TREASURY`,
  `/lib/location/components/treasury.c`) saves the `treasury_id` attribute;
  converting a treasury room gives it to its location.

Two treasuries with the same id are the same book.

## Guild halls feeding a treasury

A guild hall (`/lib/room/guilds/guild-room-actions.c`) charges money for every
`avanzar` (`query_advance_cost(player)` of its guild). With `set_guild_treasury(id)`
in its `setup()` (saved by the guild room component as `guild_treasury`), the
hall pays that money into the book of `id` with `adjust_coppers` and writes who
advanced, to which level and for how much with `add_log`. Halls of one guild
that give the same id share a treasury; one id per hall keeps them apart. A
hall without an id takes the money out of the game.
