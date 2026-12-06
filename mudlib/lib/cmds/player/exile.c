// exile -- casting a member of your group out of it
//
// The member goes to the exiled group of the race, with the reason written
// down. Only a rank with the right does it, and only to a lower rank.

#include <mud/cmd.h>
#include <living/race-groups.h>
#include <language.h>

inherit CMD_BASE;

void setup()
{
  set_aliases(_LANG_CMD_EXILE_ALIAS);
  set_usage(_LANG_CMD_EXILE_SYNTAX);
  set_help(_LANG_CMD_EXILE_HELP);
}

static int cmd(string str, object me, string verb)
{
  string name, reason, err;

  if (!str || sscanf(str, "%s %s", name, reason) != 2)
  {
    notify_fail(_LANG_CMD_EXILE_SYNTAX_ERROR);
    return 0;
  }

  err = handler(RACE_GROUPS_HANDLER, me)->exile(me, name, reason);

  if (strlen(err))
    tell_object(me, err);
  else
    tell_object(me, sprintf(_LANG_CMD_EXILE_DONE, capitalize(name)));

  return 1;
}
