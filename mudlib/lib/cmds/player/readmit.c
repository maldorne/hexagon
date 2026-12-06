// readmit -- bringing back somebody your group cast out

#include <mud/cmd.h>
#include <living/race-groups.h>
#include <language.h>

inherit CMD_BASE;

void setup()
{
  set_aliases(_LANG_CMD_READMIT_ALIAS);
  set_usage(_LANG_CMD_READMIT_SYNTAX);
  set_help(_LANG_CMD_READMIT_HELP);
}

static int cmd(string str, object me, string verb)
{
  string err;

  if (!str || !strlen(str))
  {
    notify_fail(_LANG_CMD_READMIT_SYNTAX_ERROR);
    return 0;
  }

  err = handler(RACE_GROUPS_HANDLER, me)->readmit(me, str);

  if (strlen(err))
    tell_object(me, err);
  else
    tell_object(me, sprintf(_LANG_CMD_READMIT_DONE, capitalize(str)));

  return 1;
}
