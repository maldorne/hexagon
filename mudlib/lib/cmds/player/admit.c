// admit -- taking in somebody cast out of another group of the family
//
// For the groups that take exiles (a rank with that right). An administrator
// names the group as a second word.

#include <mud/cmd.h>
#include <living/race-groups.h>
#include <language.h>

inherit CMD_BASE;

void setup()
{
  set_aliases(_LANG_CMD_ADMIT_ALIAS);
  set_usage(_LANG_CMD_ADMIT_SYNTAX);
  set_help(_LANG_CMD_ADMIT_HELP);
}

static int cmd(string str, object me, string verb)
{
  object handler_ob;
  string name, group, err;

  if (!str || !strlen(str))
  {
    notify_fail(_LANG_CMD_ADMIT_SYNTAX_ERROR);
    return 0;
  }

  handler_ob = handler(RACE_GROUPS_HANDLER, me);

  if (sscanf(str, "%s %s", name, group) != 2)
  {
    name = str;
    group = handler_ob->query_member_group(lower_case(me->query_name()));
  }

  err = handler_ob->admit(me, name, group);

  if (strlen(err))
    tell_object(me, err);
  else
    tell_object(me, sprintf(_LANG_CMD_ADMIT_DONE, capitalize(name)));

  return 1;
}
