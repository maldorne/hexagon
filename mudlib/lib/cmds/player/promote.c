// promote -- giving a member of your group a rank

#include <mud/cmd.h>
#include <living/race-groups.h>
#include <language.h>

inherit CMD_BASE;

void setup()
{
  set_aliases(_LANG_CMD_PROMOTE_ALIAS);
  set_usage(_LANG_CMD_PROMOTE_SYNTAX);
  set_help(_LANG_CMD_PROMOTE_HELP);
}

static int cmd(string str, object me, string verb)
{
  string name, rank, err;

  if (!str || sscanf(str, "%s %s", name, rank) != 2)
  {
    notify_fail(_LANG_CMD_PROMOTE_SYNTAX_ERROR);
    return 0;
  }

  err = handler(RACE_GROUPS_HANDLER, me)->promote(me, name, lower_case(rank));

  if (strlen(err))
    tell_object(me, err);
  else
    tell_object(me, sprintf(_LANG_CMD_PROMOTE_DONE, capitalize(name), lower_case(rank)));

  return 1;
}
