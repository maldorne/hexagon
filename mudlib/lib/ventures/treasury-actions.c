/*
 * Treasury: the coins an association gathers in a place, kept in a book of the treasuries
 * handler. Shared by the treasury room (/lib/ventures/treasury.c), the treasury location
 * component (/lib/location/components/treasury.c) and the fixtures of a game that stand as
 * a treasury in a room; the guild halls that feed one only write in its book.
 *
 * 12/2026 - Ported to Hexagon, neverbot, from ancient-kingdoms (std/treasury.c): anybody may
 *           put coins in; the treasurers and the administrators know the balance and take
 *           coins out; the administrators name the treasurers and read and clear the
 *           movements; a coder names the administrators.
 *
 * Whoever inherits this answers query_treasury_id() with the id of its book, and declares the
 * verbs with the table of query_treasury_verbs().
 */

#include <language.h>

// the id of the book in the treasuries handler, empty when this is no treasury
private string treasury_id;
// the first line of the sign, naming whose treasury it is; empty for the plain one
private string treasury_title;
// the sign this treasury last put up, so putting it up again replaces it
static object treasury_sign;

/** The id of the book of this treasury in the treasuries handler. */
string query_treasury_id() { return treasury_id ? treasury_id : ""; }

/** Sets the id of the book of this treasury. */
void set_treasury_id(string id) { treasury_id = id ? id : ""; }

/**
 * The verbs of the treasury: function name -> verbs it answers to. A room adds them as
 * actions, a fixture declares them one by one.
 */
mapping query_treasury_verbs()
{
  return ([ "do_deposit"         : _LANG_TREASURY_VERBS_DEPOSIT,
            "do_withdraw"        : _LANG_TREASURY_VERBS_WITHDRAW,
            "do_balance"         : _LANG_TREASURY_VERBS_BALANCE,
            "do_treasurers"      : _LANG_TREASURY_VERBS_TREASURERS,
            "do_movements"       : _LANG_TREASURY_VERBS_MOVEMENTS,
            "do_add_treasurer"   : _LANG_TREASURY_VERBS_ADD_TREASURER,
            "do_add_admin"       : _LANG_TREASURY_VERBS_ADD_ADMIN,
            "do_clear_movements" : _LANG_TREASURY_VERBS_CLEAR,
            "do_plunder"         : _LANG_TREASURY_VERBS_PLUNDER ]);
}

/** The first line of the sign: whose treasury this is. Empty for the plain title. */
string query_treasury_title() { return treasury_title ? treasury_title : ""; }

/** Sets the first line of the sign, as in "Tesorería de <association>". */
void set_treasury_title(string title) { treasury_title = title ? title : ""; }

/**
 * Puts up the sign that lists the verbs of the treasury, replacing any earlier one, so a
 * place never has two.
 */
object create_treasury_sign(varargs object where)
{
  if (!where)
    where = this_object();

  if (treasury_sign)
    treasury_sign->dest_me();

  treasury_sign = where->add_sign(_LANG_TREASURY_SIGN_LONG,
    (strlen(query_treasury_title()) ? query_treasury_title() : _LANG_TREASURY_SIGN_TITLE) +
    "\n\n" + _LANG_TREASURY_SIGN_TEXT);
  // a room may describe it as a plaque rather than a sign
  treasury_sign->add_alias(_LANG_TREASURY_SIGN_ALIASES);
  return treasury_sign;
}

/** Takes the sign down again, when the treasury leaves its place. */
void take_down_treasury_sign()
{
  if (treasury_sign)
    treasury_sign->dest_me();
  treasury_sign = nil;
}

/** Adds every verb of the treasury as an action of this object. */
void add_treasury_actions()
{
  mapping verbs;
  string * names;
  int i;

  verbs = query_treasury_verbs();
  names = map_indices(verbs);
  for (i = 0; i < sizeof(names); i++)
    add_action(names[i], verbs[names[i]]);
}

// The book of this treasury.
/**
 * The object standing in the world that the treasury belongs to: the room, or
 * the location a component is attached to. Its game picks the treasuries handler.
 */
object query_treasury_place() { return this_object(); }

private object treasury_book()
{
  return handler("treasuries", query_treasury_place());
}

// The coins of a player as the book writes them.
private string coins_text(int value)
{
  return handler("money", query_treasury_place())->money_value_string(value);
}

// Whether the player keeps the money: a treasurer or an administrator.
private int keeper(object who)
{
  return treasury_book()->query_treasurer(query_treasury_id(), who->query_name()) ||
         treasury_book()->query_admin(query_treasury_id(), who->query_name());
}

// Writes a line of the movements, with the date.
private void note(string text)
{
  treasury_book()->add_log(query_treasury_id(), text + _LANG_TREASURY_LOG_AT + ctime(time()) + ".");
}

// Reads the amount and the coin of the player's text; the coin is nil when it is not one of the
// game, and the whole result nil when the text is not an amount of coins.
private mixed * parse_coins(string str)
{
  mixed * values;
  string type;
  string * formats;
  int amount, i, found;

  if (!str)
    return nil;

  formats = _LANG_TREASURY_COIN_FORMATS;
  found = 0;
  for (i = 0; i < sizeof(formats) && !found; i++)
    found = (sscanf(str, formats[i], amount, type) == 2);

  if (!found)
    return nil;

  type = lower_case(type);
  values = handler("money", this_object())->query_values();
  for (i = 0; i < sizeof(values); i += 2)
    if (values[i] == type)
      return ({ amount, type, amount * values[i + 1] });

  return ({ amount, nil, 0 });
}

/**
 * The deposit verbs: coins of the player go into the treasury.
 */
int do_deposit(string str)
{
  object who;
  mixed * coins;

  who = this_player();
  coins = parse_coins(str);
  if (!coins || coins[0] <= 0)
  {
    notify_fail(_LANG_TREASURY_SYNTAX_COINS);
    return 0;
  }

  if (!coins[1])
  {
    notify_fail(_LANG_TREASURY_NOT_LEGAL_TENDER);
    return 0;
  }

  if (who->query_money(coins[1]) < coins[0])
  {
    notify_fail(_LANG_TREASURY_NOT_ENOUGH_COINS);
    return 0;
  }

  who->pay_money(({ coins[1], coins[0] }));
  treasury_book()->adjust_coppers(query_treasury_id(), coins[2]);
  note(_LANG_TREASURY_LOG_DEPOSIT);
  tell_object(who, _LANG_TREASURY_DEPOSITED);
  tell_room(environment(who), _LANG_TREASURY_DEPOSITED_OTHERS, ({ who }));
  return 1;
}

/**
 * The withdraw verbs: a treasurer or an administrator takes coins out of the treasury.
 */
int do_withdraw(string str)
{
  object who;
  mixed * coins;

  who = this_player();
  if (!keeper(who))
  {
    notify_fail(_LANG_TREASURY_WITHDRAW_NOT_KEEPER);
    return 0;
  }

  coins = parse_coins(str);
  if (!coins || coins[0] < 0)
  {
    notify_fail(_LANG_TREASURY_SYNTAX_COINS);
    return 0;
  }

  if (coins[0] == 0)
  {
    notify_fail(_LANG_TREASURY_WITHDRAW_ZERO);
    return 0;
  }

  if (!coins[1])
  {
    notify_fail(_LANG_TREASURY_NOT_LEGAL_TENDER);
    return 0;
  }

  if (coins[2] > treasury_book()->query_coppers(query_treasury_id()))
  {
    write(_LANG_TREASURY_NOT_ENOUGH_MONEY);
    return 1;
  }

  who->adjust_money(coins[0], coins[1]);
  treasury_book()->adjust_coppers(query_treasury_id(), -coins[2]);
  note(_LANG_TREASURY_LOG_WITHDRAW);
  tell_object(who, _LANG_TREASURY_WITHDRAWN);
  tell_room(environment(who), _LANG_TREASURY_WITHDRAWN_OTHERS, ({ who }));
  return 1;
}

/**
 * The balance verb: the treasurers and the administrators learn how much there is.
 */
int do_balance(string str)
{
  int coppers;

  if (!keeper(this_player()))
  {
    notify_fail(_LANG_TREASURY_BALANCE_NOT_KEEPER);
    return 0;
  }

  coppers = treasury_book()->query_coppers(query_treasury_id());
  if (!coppers)
  {
    write(_LANG_TREASURY_EMPTY);
    return 1;
  }

  write(_LANG_TREASURY_BALANCE);
  return 1;
}

// Names and guilds of a list, one by line.
private string people_text(mapping list)
{
  string * names;
  string text;
  int i;

  text = "";
  names = map_indices(list);
  for (i = 0; i < sizeof(names); i++)
    text += capitalize(names[i]) + ", " + capitalize("" + list[names[i]]) + "\n";

  return text;
}

/**
 * The treasurers verbs: who keeps the treasury.
 */
int do_treasurers(string str)
{
  write(_LANG_TREASURY_TREASURERS_HEADER +
        people_text(treasury_book()->query_treasurers(query_treasury_id())) +
        _LANG_TREASURY_ADMINS_HEADER +
        people_text(treasury_book()->query_admins(query_treasury_id())));
  return 1;
}

/**
 * The movements verbs: the administrators and the coders read the last movements.
 */
int do_movements(string str)
{
  string * lines;

  if (!treasury_book()->query_admin(query_treasury_id(), this_player()->query_name()) &&
      !this_player()->query_coder())
  {
    notify_fail(_LANG_TREASURY_MOVEMENTS_NOT_ALLOWED);
    return 0;
  }

  lines = treasury_book()->query_log(query_treasury_id());
  if (!sizeof(lines))
  {
    write(_LANG_TREASURY_MOVEMENTS_NONE);
    return 1;
  }

  write(implode(lines, "\n") + "\n");
  return 1;
}

/**
 * The appoint verbs: an administrator names a treasurer, or removes the one named.
 */
int do_add_treasurer(string str)
{
  object who, target;
  string name;

  who = this_player();
  if (!treasury_book()->query_admin(query_treasury_id(), who->query_name()))
  {
    notify_fail(_LANG_TREASURY_TREASURER_SYNTAX);
    return 0;
  }

  name = str ? lower_case(str) : "";
  if (!strlen(name))
  {
    notify_fail(_LANG_TREASURY_TREASURER_SYNTAX);
    return 0;
  }

  target = find_player(name);
  if (!target)
  {
    notify_fail(_LANG_TREASURY_NOT_ONLINE);
    return 0;
  }

  if (treasury_book()->toggle_treasurer(query_treasury_id(), target->query_name(),
                                        target->query_guild_name()))
  {
    note(_LANG_TREASURY_LOG_TREASURER_ADDED);
    tell_object(who, _LANG_TREASURY_TREASURER_ADDED);
    return 1;
  }

  note(_LANG_TREASURY_LOG_TREASURER_REMOVED);
  tell_object(who, _LANG_TREASURY_TREASURER_REMOVED);
  return 1;
}

/**
 * The administrator verbs: a coder names an administrator, or removes the one named.
 */
int do_add_admin(string str)
{
  object who, target;
  string name;

  who = this_player();
  if (!who->query_coder())
  {
    notify_fail(_LANG_TREASURY_ADMIN_NOT_CODER);
    return 0;
  }

  name = str ? lower_case(str) : "";
  target = strlen(name) ? find_player(name) : nil;
  if (!target)
  {
    notify_fail(_LANG_TREASURY_ADMIN_NOT_ONLINE);
    return 0;
  }

  if (treasury_book()->toggle_admin(query_treasury_id(), target->query_name(),
                                    target->query_guild_name()))
  {
    note(_LANG_TREASURY_LOG_ADMIN_ADDED);
    tell_object(who, _LANG_TREASURY_ADMIN_ADDED);
    tell_object(target, _LANG_TREASURY_ADMIN_ADDED_TARGET);
    return 1;
  }

  note(_LANG_TREASURY_LOG_ADMIN_REMOVED);
  tell_object(who, _LANG_TREASURY_ADMIN_REMOVED);
  return 1;
}

/**
 * The clear verb: an administrator clears the list of movements.
 */
int do_clear_movements(string str)
{
  if (!treasury_book()->query_admin(query_treasury_id(), this_player()->query_name()))
  {
    notify_fail(_LANG_TREASURY_CLEAR_NOT_ADMIN);
    return 0;
  }

  write(_LANG_TREASURY_CLEARING);
  treasury_book()->clear_log(query_treasury_id());
  return 1;
}

/**
 * The plunder verb: a treasury cannot be plundered.
 */
int do_plunder(string str)
{
  notify_fail(_LANG_TREASURY_NO_PLUNDER);
  return 0;
}
