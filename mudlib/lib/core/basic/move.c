
#include <basic/move.h>

private int move_flag;

// added Mar 3 '93 by Dank to support goback command
private object previous;

void create()
{
  previous = nil;
}

object query_prev() { return previous; }

// default to being gettable and dropable...
// modify as you will...
void reset_get() { move_flag |= GET; }   // can't be gotten
void set_get() { move_flag &= ~GET; }    // can be gotten
void reset_drop() { move_flag |= DROP; } // can't be dropped
void set_drop() { move_flag &= ~DROP; }  // can be dropped

// these should have been called "query...", but they're not
int drop() { return move_flag & DROP; }
int get() { return move_flag & GET; }

int gettable() { return !get(); }
int droppable() { return !drop(); }

void set_move_flag(int i) { move_flag = i; }

/**
 * Who is told of what happens in a place: the place and everything in it.
 * A vault only stores goods that do not listen, so only the vault is told,
 * and filling or emptying it costs the same whatever it holds.
 *
 * @param where the place
 * @return the place, or a list with only the vault
 */
private mixed listeners(object where)
{
  return where->query_vault_object() ? ({ where }) : where;
}

int move(mixed dest, varargs mixed messin, mixed messout)
{
  mixed amount;

  previous = environment();

  if (stringp(dest))
    dest = load_object(dest);

  if (!objectp(dest))
    return MOVE_EMPTY_DEST;  

  // previous environment can let go
  if (previous && !previous->test_remove(this_object(), move_flag & DROP))
    return MOVE_NO_DROP;

  // destination can accept the object
  if (!dest->test_add(this_object(), move_flag & GET))
    return MOVE_NO_GET;

  // event_exit
  if (previous)
    event(listeners(previous), "exit", messout, dest, this_object());

  // efun that simulates the mudos inventory and
  // environment handling
  ::move(dest);

  // the light goes with the object before anybody hears of its arrival, so
  // whoever is at the destination already sees by it
  amount = this_object()->query_light();
  if (intp(amount) && amount)
  {
    if (previous)
      previous->adjust_light(-amount);
    dest->adjust_light(amount);
  }

  // event_enter
  event(listeners(dest), "enter", messin, previous, this_object());

  // told to the object itself, not through event(): event() would tell its
  // whole inventory too, and leaves out the one who moves
  this_object()->event_moved(this_object(), previous, dest);

  return MOVE_OK;
}

void dest_me()
{
  int i;
  object* obs;
  object ob;

  if (environment())
    event(listeners(environment()), "dest_me");

  // Destruct shadows of this object, Wonderflug 96
  obs = ({ });
  ob = shadow(this_object(), 0);

  while (ob)
  {
    obs += ({ ob });
    ob = shadow(ob, 0);
  }

  for (i = 0; i < sizeof(obs); i++)
    if (obs[i])
      destruct(obs[i]);

  // if this object is a user, do not destruct it right now,
  // just flag it and it will be destroyed after processing everything
  if (this_object()->query_user() && 
      query_ip_number(this_object()))
  {
    call_out("dwep", 0);
  }
  else
    destruct(this_object());
}

/* Do not I repeat do not mask this function.
 * is used when all else fails to dest the object...
 * If we find you masking this function... We will cut you up
 * into little bits... slowly
 */
nomask mixed dwep()
{
  destruct(this_object());
  // ::destruct(this_object());
  return "Destruct With Extreme Prejuce";
}

mixed * stats()
{
  return ({
    ({"Move Flag (nosave)", move_flag, }),
    ({"Previous (nosave)", previous, }),
     });
}
