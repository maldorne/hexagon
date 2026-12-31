
#include "output/fix_string.c"
#include "output/bars.c"
#include "output/write.c"
#include "output/say.c"
#include "output/message.c"

static nomask void shout(string str, varargs object avoid)
{
  object * ob, * skip;
  int i;

  ob = users();

  // users() holds user objects: the one shouting and the one to leave out
  // are compared as users, a player given as avoid stands for its user
  skip = ({ this_user() });
  if (avoid)
    skip += ({ avoid->query_player() ? avoid->user() : avoid });

  for (i = 0; i < sizeof(ob); i++)
    if (!ob[i]->query_earmuffs())
      ob[i]->event_say(this_object(), str, skip);
}

static nomask void tell_room(object ob, string str, varargs mixed avoid)
{
  if (!ob || !objectp(ob))
    return;

  event(ob, "say", str, avoid);
}

static nomask void tell_object(object ob, string str)
{
  if (undefinedp(ob))
    return;

  // what a player is told goes to its connection; a body nobody holds hears
  // nothing
  if (ob->query_player() && !(ob = ob->user()))
    return;

  ob->catch_tell(str);
}

static nomask void tell_player(object player, string text)
{
  tell_object(player, "\n\t%^BOLD%^" + text + "%^RESET%^\n");
}

