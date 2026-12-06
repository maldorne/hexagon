// sponsor -- vouching for a friend who is about to choose a group
//
// A member allowed to sponsor names a character that has no group yet, so
// that character may take the member's group whatever the policy of their
// race says. A member has one sponsorship at a time.

#include <mud/cmd.h>
#include <living/race-groups.h>
#include <language.h>

inherit CMD_BASE;

void setup()
{
  set_aliases(_LANG_CMD_SPONSOR_ALIAS);
  set_usage(_LANG_CMD_SPONSOR_SYNTAX);
  set_help(_LANG_CMD_SPONSOR_HELP);
}

static int cmd(string str, object me, string verb)
{
  object handler_ob;
  mixed * live;
  string err, target;

  handler_ob = handler(RACE_GROUPS_HANDLER, me);

  if (!str || !strlen(str))
  {
    live = handler_ob->query_sponsorship_of(lower_case(me->query_name()));

    if (!live)
      tell_object(me, _LANG_CMD_SPONSOR_NONE);
    else
      tell_object(me, sprintf(_LANG_CMD_SPONSOR_CURRENT, capitalize(live[0]),
                              handler_ob->query_group(live[1][SPONSOR_GROUP])->query_short(),
                              ctime(live[1][SPONSOR_WHEN] + SPONSOR_LASTS, 4)));

    return 1;
  }

  if (sscanf(str, "%s %s", err, target) == 2 &&
      member_array(err, _LANG_CMD_SPONSOR_CANCEL) != -1)
  {
    err = handler_ob->revoke_sponsor(me, target);

    if (strlen(err))
      tell_object(me, err);
    else
      tell_object(me, sprintf(_LANG_CMD_SPONSOR_CANCELLED, capitalize(target)));

    return 1;
  }

  err = handler_ob->sponsor(me, str);

  if (strlen(err))
    tell_object(me, err);

  return 1;
}
